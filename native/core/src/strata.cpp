// The vertical dimension (GAME_SPEC §6, Stage 47): a vessel's column of layers. Its top is the vessel's own rigid
// cell (its wall, its gas, its uppermost liquid); under it are layer cells, each a homogeneous layer of liquid with
// what is dissolved in it and its solids, empty while the column is mixed. Each step:
//   - gas in a layer rises to the layer over it (it is a bubble);
//   - the layers in use are kept together under the top: a layer with nothing over it rises into its place;
//   - solids sink to the lowest layer of liquid;
//   - two layers merge where the lower is the lighter (it overturns) or where they are alike (one is enough), and
//     the whole column is one cell while its top is stirred;
//   - two layers that stay exchange what is dissolved in them (Fick's law across the distance between their
//     middles) and heat (by conduction, the edge's conductance set at the step's start);
//   - where neighbours differ steeply and a layer is spare, the thicker splits in two halves, which then evolve
//     apart: a gradient is resolved by thin homogeneous layers, never by a cell that is not one;
//   - the top is the size its layers leave it.
// Every move is a transfer along the column's own edges: conserved, and checked as any other.
#include "chem/sim.hpp"

#include "chem/error.hpp"
#include "chem/math.hpp"

#include "chem/thermo.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cmath>
#include <vector>

namespace chem {

namespace {

// how much two layers differ, in units of what is worth a layer of its own: a kelvin, or a thousandth of the
// solution's mass in what is dissolved, summed over its species (GAME_SPEC §6: design values)
constexpr double SPLIT_ABOVE = 1.0, MERGE_BELOW = 0.1;
constexpr double KELVIN_UNIT = 1.0, FRACTION_UNIT = 1e-3;
constexpr double OVERTURN_BELOW = 1e-9; // the lower lighter by more than this share overturns
constexpr double TRACE_SHARE = 1e-3; // (Stage 63) an ion carrying less of a layer's conductance than this is a trace
constexpr double THINNEST = 2.5e-4; // m: no layer is split below twice this (a diffusion zone is sub-millimetre for minutes)
// (Stage 112, GAME_SPEC §6, Side by side) a vessel splits into at most this many columns across, none narrower than
// this (m): a gradient across a few millimetres wide resolved as one down is (the user's choice, 2026-11-29)
constexpr size_t MOST_COLUMNS = 16;
constexpr double LEAST_WIDTH = 1.5e-3;
constexpr double PI = 3.14159265358979323846;
// Stirred (Stage 49): of the work a stirrer's turning dissipates, this share raises the column's potential energy
// (Linden 1979: the mixing efficiency of stirred stratified fluids, at most 0.2 +- 0.05; Osborn 1980's 0.2;
// docs/DATA_SOURCES.md)
constexpr double MIXING_EFFICIENCY = 0.2;
constexpr double GRAVITY = 9.80665; // m/s^2, standard
// A pour's stream (Stage 51; docs/DATA_SOURCES.md): a round turbulent jet's volume flux grows as 0.32 Q0 x / d0
// (Ricou and Spalding 1961), so by 0.32 sqrt(pi / 4) sqrt(M) a metre of its path, M = Q0 u0 its momentum flux; one
// driven into a denser liquid rises no further than 2.46 M^(3/4) B^(-1/2) (Turner 1966's forced fountain), B its
// buoyancy flux
constexpr double JET_ENTRAINMENT = 0.32, FOUNTAIN_HEIGHT = 2.46;

bool holds(const SpeciesTable &table, const CellState &c, Phase phase) {
	for (size_t s = 0; s < c.amount.size(); ++s) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (c.amount[s] > 0 && !d.wall && d.phase == phase) {
			return true;
		}
	}
	return false;
}

bool empty(const CellState &c) {
	for (const int64_t a : c.amount) {
		if (a != 0) {
			return false;
		}
	}
	return true;
}

// the volume of its liquid with what is dissolved in it at its temperature, m^3 (the table's molar volumes, grown
// with the solvent: Stage 67)
double solution_m3(const SpeciesTable &table, const CellState &c, double kelvin) {
	double v = 0.0;
	for (size_t s = 0; s < c.amount.size(); ++s) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (c.amount[s] > 0 && !d.wall && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
			v += static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM * d.molar_volume;
		}
	}
	return v != 0.0 ? v * expansion(table, kelvin) : 0.0;
}

// a cell's temperature for its volume: its own, or 25 C where it has none (an empty layer)
// each dissolved species' share of its solution's mass
std::vector<double> fractions(const SpeciesTable &table, const CellState &c) {
	std::vector<double> w(c.amount.size(), 0.0);
	double total = 0.0;
	for (size_t s = 0; s < c.amount.size(); ++s) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (c.amount[s] > 0 && !d.wall && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
			const double g = static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) }));
			total += g;
			if (d.phase == Phase::Aqueous) {
				w[s] = g;
			}
		}
	}
	for (double &x : w) {
		x = total > 0.0 ? x / total : 0.0;
	}
	return w;
}

double contrast(const SpeciesTable &table, const CellState &a, double ta, const CellState &b, double tb) {
	double out = std::fabs(ta - tb) / KELVIN_UNIT;
	// what is dissolved: the sum of the differences of its species' shares (Stage 63: a salt is its ions, and the sum
	// is the salt's own difference whichever way it is split)
	const std::vector<double> wa = fractions(table, a), wb = fractions(table, b);
	double dissolved = 0.0;
	for (size_t s = 0; s < wa.size(); ++s) {
		dissolved += std::fabs(wa[s] - wb[s]);
	}
	return std::max(out, dissolved / FRACTION_UNIT);
}

// A column's heights (Stage 51): the height over its floor under which its inside holds a volume, and its
// cross-section at a height. By its shape (the inside's volume at heights a rise apart) where it has one; past its
// last point, as its last segment; a cylinder of its area where it has none.
double height_of(const CellMeta &m, double volume) {
	const std::vector<double> &v = m.column_shape;
	if (v.size() < 2 || !(m.column_rise > 0.0)) {
		return m.column_area > 0.0 ? volume / m.column_area : 0.0;
	}
	if (!(volume > v.front())) {
		return 0.0;
	}
	const size_t k = std::min<size_t>(static_cast<size_t>(std::upper_bound(v.begin(), v.end(), volume) - v.begin()), v.size() - 1) - 1;
	const double span = v[k + 1] - v[k];
	return (static_cast<double>(k) + (span > 0.0 ? (volume - v[k]) / span : 0.0)) * m.column_rise;
}

double area_at(const CellMeta &m, double height) {
	const std::vector<double> &v = m.column_shape;
	if (v.size() < 2 || !(m.column_rise > 0.0)) {
		return m.column_area;
	}
	const auto k = static_cast<size_t>(std::clamp(height / m.column_rise, 0.0, static_cast<double>(v.size() - 2)));
	const double a = (v[k + 1] - v[k]) / m.column_rise;
	return a > 0.0 ? a : m.column_area;
}

// Each cell of a column, from the top (0) down: the heights over the floor of its liquid's bottom, middle (by
// volume) and top, stacked from the bottom up; and the cross-section across the interface under it
struct Levels {
	std::vector<double> bottom, middle, top, across;
	double thick(size_t i) const { return top[i] - bottom[i]; }
};

// (Stage 72) each cell's temperature from the simulation's kept thermal state, `kelvin(cell)`: T0 where it has none
template <typename Kelvin>
// (Stage 112) a column beside another holds `share` of the cross-section at every height: its heights are the whole's
// at its volume over its share, its cross-section its share of the whole's
Levels levels_of(const SpeciesTable &table, const World &world, CellId top_cell, const std::vector<CellId> &cells, Kelvin kelvin, double share = 1.0) {
	const CellMeta &m = world.meta(top_cell);
	const size_t n = cells.size();
	Levels out{ std::vector<double>(n), std::vector<double>(n), std::vector<double>(n), std::vector<double>(n) };
	double below = 0.0;
	for (size_t k = n; k-- > 0;) {
		double v = solution_m3(table, world.snapshot_cell(cells[k]), kelvin(cells[k]));
		if (k == 0 && share < 1.0) {
			v *= share; // (a split vessel's top: its surface film, over both sides)
		}
		out.bottom[k] = height_of(m, below / share);
		out.middle[k] = height_of(m, (below + 0.5 * v) / share);
		out.top[k] = height_of(m, (below + v) / share);
		out.across[k] = area_at(m, out.bottom[k]) * share;
		below += v;
	}
	return out;
}

} // namespace

double Simulation::column_kelvin(CellId cell) {
	const Thermal &t = in_step_ ? thermal(cell) : kept_thermal(cell);
	return t.defined && t.temperature > 0.0 ? t.temperature : T0;
}

double jet_entrains(double flux, double speed) {
	return flux > 0.0 && speed > 0.0 ? JET_ENTRAINMENT * 0.8862269254527580 * std::sqrt(flux * speed) : 0.0; // 0.32 Q0 / d0 = 0.32 sqrt(pi / 4) sqrt(M)
}

double fountain_reach(double momentum, double buoyancy) {
	return momentum > 0.0 && buoyancy > 0.0 ? FOUNTAIN_HEIGHT * chem::pow(momentum, 0.75) / std::sqrt(buoyancy) : 0.0;
}

void Simulation::find_columns() {
	if (columns_version_ == world_.topology_version()) {
		return;
	}
	columns_version_ = world_.topology_version();
	columns_.clear();
	sides_.clear();
	const std::span<const Edge> edges = world_.edges();
	const auto cells = static_cast<size_t>(world_.cell_count());
	// each cell's lowers along the open column edges, in the edges' order (a layer has one; a split vessel's top one a
	// side: Stage 112)
	std::vector<std::vector<int32_t>> lowers(cells), lower_edges(cells);
	std::vector<uint8_t> is_lower(cells, 0);
	for (size_t i = 0; i < edges.size(); ++i) {
		const Edge &e = edges[i];
		if (e.open && e.column) {
			lowers[static_cast<size_t>(e.b.index)].push_back(e.a.index);
			lower_edges[static_cast<size_t>(e.b.index)].push_back(static_cast<int32_t>(i));
			is_lower[static_cast<size_t>(e.a.index)] = 1;
		}
	}
	for (size_t c = 0; c < cells; ++c) {
		// the head of a column: its top, over a layer or not yet (a vessel's column has none until it is layered)
		if (is_lower[c] || !(world_.meta(CellId{ static_cast<int32_t>(c) }).column_volume > 0.0) || world_.meta(CellId{ static_cast<int32_t>(c) }).frozen) {
			continue;
		}
		const size_t first = columns_.size();
		const size_t chains = std::max<size_t>(lowers[c].size(), 1);
		for (size_t k = 0; k < chains; ++k) {
			Column column;
			column.top = CellId{ static_cast<int32_t>(c) };
			column.cells.push_back(column.top);
			if (k < lowers[c].size()) {
				column.up.push_back(EdgeId{ lower_edges[c][k] });
				size_t at = static_cast<size_t>(lowers[c][k]);
				column.cells.push_back(CellId{ static_cast<int32_t>(at) });
				const CellMeta &head = world_.meta(CellId{ static_cast<int32_t>(at) });
				column.share = head.share > 0.0 ? head.share : 1.0;
				column.side = head.share > 0.0 ? head.side : 0;
				while (!lowers[at].empty() && column.cells.size() <= cells) {
					column.up.push_back(EdgeId{ lower_edges[at][0] });
					at = static_cast<size_t>(lowers[at][0]);
					column.cells.push_back(CellId{ static_cast<int32_t>(at) });
				}
			}
			columns_.push_back(std::move(column));
		}
		// (Stage 112) a split vessel's columns from the left, and between each two neighbours the side edge between each
		// two of their layers
		if (columns_.size() - first >= 2 && columns_[first].share < 1.0) {
			std::stable_sort(columns_.begin() + static_cast<std::ptrdiff_t>(first), columns_.end(), [](const Column &x, const Column &y) { return x.side < y.side; });
			Sides sides;
			sides.top = CellId{ static_cast<int32_t>(c) };
			for (size_t k = first; k < columns_.size(); ++k) {
				sides.at.push_back(k);
			}
			std::vector<int32_t> column_of(cells, -1), place(cells, -1);
			for (size_t k = 0; k < sides.at.size(); ++k) {
				const Column &col = columns_[sides.at[k]];
				for (size_t i = 1; i < col.cells.size(); ++i) {
					column_of[static_cast<size_t>(col.cells[i].index)] = static_cast<int32_t>(k);
					place[static_cast<size_t>(col.cells[i].index)] = static_cast<int32_t>(i);
				}
			}
			sides.edge.resize(sides.at.size() - 1);
			for (size_t k = 0; k + 1 < sides.at.size(); ++k) {
				sides.edge[k].assign(columns_[sides.at[k]].cells.size() * columns_[sides.at[k + 1]].cells.size(), -1);
			}
			for (size_t i = 0; i < edges.size(); ++i) {
				const Edge &e = edges[i];
				if (!e.open || !e.side) {
					continue;
				}
				int32_t ka = column_of[static_cast<size_t>(e.a.index)], kb = column_of[static_cast<size_t>(e.b.index)];
				int32_t ia = place[static_cast<size_t>(e.a.index)], ib = place[static_cast<size_t>(e.b.index)];
				if (ka > kb) {
					std::swap(ka, kb);
					std::swap(ia, ib);
				}
				if (ka >= 0 && kb == ka + 1) {
					const size_t nb = columns_[sides.at[static_cast<size_t>(kb)]].cells.size();
					sides.edge[static_cast<size_t>(ka)][static_cast<size_t>(ia) * nb + static_cast<size_t>(ib)] = static_cast<int32_t>(i);
				}
			}
			sides_.push_back(std::move(sides));
		}
	}
}

// At the step's start (Stage 47): a column with no spare layer, whose steep step wants one, grows by a block of
// COLUMN_BLOCK empty layers under its bottom. From the state alone, so a saved lab grows as an unsaved one does.
void Simulation::grow_columns() {
	find_columns();
	const SpeciesTable &table = world_.species();
	// (Stage 112) a split vessel's columns across: two neighbours alike by height and no steep step beside them merge
	// (unless their boundary is held or divided); every one of a sealed vessel's (a vessel at one pressure stands as
	// one column: Stage 88). Else, as a steep step between two layers splits the thicker beside it, the steepest step
	// between two neighbours splits the wider of them in halves, while it is twice the least width and the vessel has
	// fewer than the most columns: one a step.
	std::vector<std::pair<CellId, size_t>> splits;
	for (const Sides &sd : sides_) {
		const size_t n = sd.at.size();
		const bool sealed = world_.meta(sd.top).sealed;
		std::vector<double> steep(n - 1);
		for (size_t k = 0; k + 1 < n; ++k) {
			steep[k] = boundary_contrast(sd, k);
		}
		bool merges = false;
		for (size_t k = 0; k + 1 < n; ++k) {
			const CellMeta &head = world_.meta(columns_[sd.at[k]].cells[1]);
			const bool barred = head.held || head.divider.thickness > 0.0;
			const bool calm = (k == 0 || !(steep[k - 1] > SPLIT_ABOVE)) && (k + 2 >= n || !(steep[k + 1] > SPLIT_ABOVE));
			if (sealed || (!barred && calm && alike_pair(sd, k))) {
				merging_.emplace_back(sd.top, k);
				merges = true;
			}
		}
		if (merges || n >= MOST_COLUMNS) {
			continue;
		}
		const Across x = across_of(sd);
		const double depth = height_of(world_.meta(sd.top), world_.meta(sd.top).column_volume - world_.meta(sd.top).volume);
		const double radius = std::sqrt(std::max(area_at(world_.meta(sd.top), 0.5 * depth), 0.0) / PI);
		const auto width = [&](size_t k) { return (x.u[k + 1] - x.u[k]) * radius; };
		size_t best = n;
		double steepest = SPLIT_ABOVE;
		for (size_t k = 0; k + 1 < n; ++k) {
			const size_t wider = width(k) > width(k + 1) ? k : k + 1;
			if (steep[k] > steepest && width(wider) >= 2.0 * LEAST_WIDTH) {
				steepest = steep[k];
				best = wider;
			}
		}
		if (best < n) {
			splits.emplace_back(sd.top, best);
		}
	}
	for (const auto &[top, k] : splits) {
		split_column(top, k);
	}
	find_columns();
	std::vector<CellId> grow, link;
	for (const Sides &sd : sides_) {
		for (size_t k = 0; k < sd.edge.size(); ++k) {
			const size_t nb = columns_[sd.at[k + 1]].cells.size();
			for (size_t at = 0; at < sd.edge[k].size(); ++at) {
				if (sd.edge[k][at] < 0 && at / nb > 0 && at % nb > 0) {
					link.push_back(sd.top); // (a side edge missing: one built without them)
					break;
				}
			}
		}
	}
	for (const Column &col : columns_) {
		const size_t n = col.cells.size();
		if (n > 1 && empty(world_.snapshot_cell(col.cells[n - 1]))) {
			continue; // a spare one there
		}
		if (col.share < 1.0) {
			grow.push_back(col.cells[n - 1]); // (Stage 112: a side always keeps one, for what runs under it)
			link.push_back(col.top);
			continue;
		}
		const double area = world_.meta(col.top).column_area;
		const Levels at = levels_of(table, world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, col.share);
		for (size_t i = 0; i + 1 < n && area > 0.0; ++i) {
			const CellState &u = world_.snapshot_cell(col.cells[i]), &l = world_.snapshot_cell(col.cells[i + 1]);
			const Thermal tu = thermal_state(table, u, &world_.meta(col.cells[i])), tl = thermal_state(table, l);
			if (tu.defined && tl.defined && holds(table, u, Phase::Liquid) && holds(table, l, Phase::Liquid) &&
					contrast(table, u, tu.temperature, l, tl.temperature) > SPLIT_ABOVE &&
					std::max(at.thick(i), at.thick(i + 1)) > 2.0 * THINNEST) {
				grow.push_back(col.cells[n - 1]);
				break;
			}
		}
	}
	for (CellId bottom : grow) {
		for (int k = 0; k < COLUMN_BLOCK; ++k) {
			bottom = world_.add_layer_under(bottom);
		}
	}
	for (const CellId top : link) {
		link_sides(top); // (the new layers on their side, beside every layer of the other)
	}
}

// At the step's start, before anything moves: two layers of liquid conduct heat to each other across the distance
// between their middles, k A / dz (the solvent's conductivity, data/solutions.json); a layer with none, nothing.
void Simulation::configure_columns() {
	find_columns();
	const SpeciesTable &table = world_.species();
	for (const Column &col : columns_) {
		const double area = world_.meta(col.top).column_area;
		const Levels at = levels_of(table, world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, col.share);
		for (size_t i = 0; i + 1 < col.cells.size(); ++i) {
			const CellState &upper = world_.snapshot_cell(col.cells[i]), &lower = world_.snapshot_cell(col.cells[i + 1]);
			double g = 0.0;
			const Thermal &tu = thermal(col.cells[i]), &tl = thermal(col.cells[i + 1]);
			if (area > 0.0 && tu.defined && tl.defined && holds(table, upper, Phase::Liquid) && holds(table, lower, Phase::Liquid)) {
				const double dz = at.middle[i] - at.middle[i + 1]; // (Stage 51: by the column's shape)
				const double k = solvent_at(table, 0.5 * (tu.temperature + tl.temperature)).k;
				g = dz > 0.0 ? k * at.across[i] / dz : 0.0;
			}
			if (world_.edges()[static_cast<size_t>(col.up[i].index)].conductance != g) {
				world_.set_conductance(col.up[i], g);
			}
		}
	}
	// (Stage 112) two layers side by side conduct across the overlap of their heights through the partition's length
	// there, over the distance between their columns' middles (a divider's slab in series)
	for (const Sides &sd : sides_) {
		const CellMeta &top = world_.meta(sd.top);
		const auto kelvin_of = [this](CellId c) { return column_kelvin(c); };
		const Across x = across_of(sd);
		for (size_t k = 0; k + 1 < sd.at.size(); ++k) {
			const Column &l = columns_[sd.at[k]], &r = columns_[sd.at[k + 1]];
			const Levels la = levels_of(table, world_, sd.top, l.cells, kelvin_of, l.share), lb = levels_of(table, world_, sd.top, r.cells, kelvin_of, r.share);
			const size_t nr = r.cells.size();
			const CellMeta::Divider &divider = world_.meta(l.cells[1]).divider;
			for (size_t i = 1; i < l.cells.size(); ++i) {
				for (size_t j = 1; j < nr; ++j) {
					const EdgeId e{ sd.edge[k][i * nr + j] };
					if (e.index < 0) {
						continue;
					}
					double g = 0.0;
					const Thermal &ta = thermal(l.cells[i]), &tb = thermal(r.cells[j]);
					const double lo = std::max(la.bottom[i], lb.bottom[j]), hi = std::min(la.top[i], lb.top[j]);
					if (hi > lo && ta.defined && tb.defined && holds(table, world_.snapshot_cell(l.cells[i]), Phase::Liquid) && holds(table, world_.snapshot_cell(r.cells[j]), Phase::Liquid)) {
						const double whole = area_at(top, 0.5 * (lo + hi)), chord = split_chord(whole, x.cumulative[k + 1]);
						const double dx = (x.middle[k + 1] - x.middle[k]) * std::sqrt(whole / PI);
						const double kw = solvent_at(table, 0.5 * (ta.temperature + tb.temperature)).k;
						const double through = dx / kw + (divider.thickness > 0.0 && divider.conductivity > 0.0 ? divider.thickness / divider.conductivity : 0.0);
						g = chord > 0.0 && through > 0.0 ? (hi - lo) * chord / through : 0.0;
					}
					if (world_.edges()[static_cast<size_t>(e.index)].conductance != g) {
						world_.set_conductance(e, g);
					}
				}
			}
		}
	}
}

void Simulation::stratify() {
	find_columns();
	for (const Sides &sd : sides_) {
		// (Stage 112) what came into a split vessel's top into its columns; neighbours merging: the right one into the
		// left one, from the right (a run of them into its leftmost)
		share_out(sd);
		std::vector<size_t> merges;
		for (const auto &[top, k] : merging_) {
			if (top == sd.top) {
				merges.push_back(k);
			}
		}
		std::sort(merges.rbegin(), merges.rend());
		for (const size_t k : merges) {
			merge_pair(sd, k);
		}
	}
	for (const Column &col : columns_) {
		stratify(col);
	}
	if (!sides_.empty()) {
		sideways();
	}
}

namespace {

// What is dissolved moves down its gradient between two layers (Fick's law across the distance dz between their
// middles, through `across`; Nernst and Planck's at no current): the neutral matter that goes down (from `upper` to
// `lower`) and up in a step of dt. (Stage 112: a column's layers, and two layers side by side, `upper` the one, `lower`
// the other.) flux, scaled and d_of are the caller's scratch, a species each.
void diffusion_moves(const SpeciesTable &table, const CellState &upper, const CellState &lower, double vu, double vl, double dz, double across, double t, double dt,
		std::vector<double> &flux, std::vector<char> &scaled, std::vector<double> &d_of, std::vector<SpeciesAmount> &down_moves, std::vector<SpeciesAmount> &up_moves) {
	const size_t species_n = static_cast<size_t>(table.species_count());
	const auto conc = [&](const CellState &c, size_t s, double v) { return static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM / v; };
	double field_num = 0.0, field_den = 0.0;
	// (Stage 75) a species neither layer holds adds nothing (its terms are signed zeros, its move none): it is passed
	// over, and what diffuses has its diffusion worked out once
	for (size_t s = 0; s < species_n; ++s) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table.species(id);
		flux[s] = 0.0;
		scaled[s] = 0;
		d_of[s] = 0.0;
		if (def.phase != Phase::Aqueous || (upper.amount[s] == 0 && lower.amount[s] == 0)) {
			continue;
		}
		d_of[s] = diffusion(table, id, t);
		if (def.charge == 0) {
			continue;
		}
		const double d = d_of[s];
		if (!(d > 0.0)) {
			continue;
		}
		const double cu = conc(upper, s, vu), cl = conc(lower, s, vl), z = def.charge;
		field_num += z * d * (cu - cl);
		field_den += z * z * d * 0.5 * (cu + cl);
	}
	const double phi = field_den > 0.0 ? field_num / field_den : 0.0;
	double ions_scale = 1.0;
	for (size_t s = 0; s < species_n; ++s) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table.species(id);
		if (def.phase != Phase::Aqueous || (upper.amount[s] == 0 && lower.amount[s] == 0)) {
			continue;
		}
		const double d = d_of[s];
		if (!(d > 0.0)) {
			continue;
		}
		const double cu = conc(upper, s, vu), cl = conc(lower, s, vl), z = def.charge;
		const double drive = (cu - cl) - z * 0.5 * (cu + cl) * phi;
		const double mol = d * across * drive / dz * dt; // downward
		const double most = std::fabs(cu - cl) / (1.0 / vu + 1.0 / vl) * 0.5; // half the way to equal
		// an ion that carries a share of the current under TRACE_SHARE (a trace: H+ and OH- in a salt) is held to its
		// own bound, as a neutral species is; the rest by the one factor, so no current runs
		const bool trace = !(z * z * d * 0.5 * (cu + cl) >= TRACE_SHARE * field_den);
		if (def.charge == 0 || trace) {
			const double bound = mol * (cu - cl) >= 0.0 ? most : static_cast<double>((mol > 0.0 ? upper : lower).amount[s]) * MOL_PER_QUANTUM * 0.5;
			flux[s] = mol > 0.0 ? std::min(mol, bound) : -std::min(-mol, bound);
		} else {
			flux[s] = mol;
			scaled[s] = 1;
			// down its own gradient: no further than half the way; against it (pulled by the field): what it holds
			const double cap = mol * (cu - cl) > 0.0 ? most : static_cast<double>((mol > 0.0 ? upper : lower).amount[s]) * MOL_PER_QUANTUM * 0.5;
			if (std::fabs(mol) > cap) {
				ions_scale = std::min(ions_scale, cap / std::fabs(mol));
			}
		}
	}
	down_moves.clear();
	up_moves.clear();
	for (size_t s = 0; s < species_n; ++s) {
		const double mol = scaled[s] ? flux[s] * ions_scale : flux[s];
		const auto q = static_cast<int64_t>(std::fabs(mol) / MOL_PER_QUANTUM);
		if (q > 0) {
			(mol > 0.0 ? down_moves : up_moves).push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
		}
	}
	// each direction made neutral by a carrier that moves both ways: the charged species of the sign each lacks that
	// both layers hold the most of
	const auto carry = [&](std::vector<SpeciesAmount> &moves, const CellState &from) {
		int64_t q = 0;
		for (const SpeciesAmount &m : moves) {
			q += table.species(m.species).charge * m.amount.quanta;
		}
		if (q == 0) {
			return;
		}
		size_t best = species_n;
		int64_t most = 0;
		for (size_t s = 0; s < species_n; ++s) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (def.phase != Phase::Aqueous || def.charge * q >= 0 || (q % def.charge) != 0) {
				continue;
			}
			int64_t held = std::min(upper.amount[s], lower.amount[s]);
			for (const SpeciesAmount &m : moves) {
				if (static_cast<size_t>(m.species.index) == s) {
					held = std::min(held, from.amount[s] - m.amount.quanta);
				}
			}
			if (held > most) {
				most = held;
				best = s;
			}
		}
		if (best == species_n) {
			return; // what is left is trimmed as it moves
		}
		const int64_t k = std::min(q / -static_cast<int64_t>(table.species(SpeciesId{ static_cast<int32_t>(best) }).charge), most);
		for (SpeciesAmount &m : moves) {
			if (static_cast<size_t>(m.species.index) == best) {
				m.amount.quanta += k;
				return;
			}
		}
		moves.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(best) }, Amount{ k } });
	};
	carry(down_moves, upper);
	carry(up_moves, lower);
	// (Stage 88) what moves is what is neutral of them (a transfer moves ions only as neutral matter): trimmed here,
	// so that the energy carried is what moves' own. Trimmed as it moved, the energy of all of it went with the
	// part of it, and where nothing of it was neutral, alone: heat between two layers, whichever was the warmer (T1)
	for (std::vector<SpeciesAmount> *moves : { &down_moves, &up_moves }) {
		neutral_part(table, *moves);
		std::erase_if(*moves, [](const SpeciesAmount &m) { return m.amount.quanta == 0; });
	}
}

} // namespace

void Simulation::stratify(const Column &col) {
	const SpeciesTable &table = world_.species();
	const size_t n = col.cells.size();
	if (n < 2) {
		return;
	}
	const auto state = [&](size_t i) -> const CellState & { return world_.snapshot_cell(col.cells[i]); };
	const auto kelvin = [&](size_t i) { return thermal(col.cells[i]).temperature; };
	// what its volumes are read at (Stage 67): its temperature, or 25 C where it has none (an empty layer)
	const auto volume_kelvin = [&](size_t i) {
		const Thermal &t = thermal(col.cells[i]);
		return t.defined && t.temperature > 0.0 ? t.temperature : T0;
	};
	// (Stage 71) a layer's liquid's density at its temperature, kg/m^3 (0 with none), and a solid's own
	const auto density_of = [&](size_t i) {
		double rho = 0.0;
		return liquid_density(table, state(i), volume_kelvin(i), rho) ? rho : 0.0;
	};
	const auto solid_density = [&](SpeciesId s) {
		const SpeciesDef &d = table.species(s);
		return d.molar_volume > 0.0 ? static_cast<double>(table.molar_mass_ug(s)) * 1e-9 / d.molar_volume : 0.0;
	};
	// (Stage 88) in a sealed vessel what moves between two of its cells takes its volume with it: the giver's taken
	// volume less by what the amounts take at its state, the taker's more; and with its volume it carries its energy
	// E = U + P_atm V there: its enthalpy at the giver's state (the table's and what the pressure adds) less the
	// pressure's (over the room's) times that volume. (Its enthalpy alone is what crosses between two vessels, whose
	// volumes stand.)
	const bool pressed = world_.meta(col.top).sealed;
	double moved_m3 = 0.0; // what the last amounts asked of carried_from take, at their giver's state
	// (at the temperature given: read where it was read before this stage, so an open vessel's is the same to the bit)
	const auto carried_from = [&](size_t from, std::span<const SpeciesAmount> amounts, double at_kelvin) {
		Energy energy = enthalpy_carried(table, amounts, at_kelvin);
		moved_m3 = 0.0;
		if (pressed) {
			const double pressure = thermal(col.cells[from]).pressure, over = pressure - P_ATMOSPHERE; // (its top's own; a layer's where it stands)
			moved_m3 = volume_at(table, amounts, at_kelvin, pressure);
			energy.quanta += std::llround((enthalpy_over(table, amounts, at_kelvin, over) - over * moved_m3) / JOULE_PER_QUANTUM);
		}
		return energy;
	};
	const auto moved_with = [&](size_t from, size_t to, double m3) {
		if (!pressed || !(m3 > 0.0) || from == to) {
			return;
		}
		const auto takes = [&](size_t i, double dv) {
			const CellMeta &m = world_.meta(col.cells[i]);
			const Refusal moved = i == 0 ? world_.resize_column_top(col.top, std::clamp(m.volume + dv, 1e-9 * m.column_volume, m.column_volume))
										 : world_.press_layer(col.cells[i], m.over, std::max(m.volume + dv, 0.0), m.cushion);
			CHEM_ASSERT(moved == Refusal::None, refusal_text(moved));
			thermal_valid_[static_cast<size_t>(col.cells[i].index)] = 0;
		};
		takes(from, -m3);
		takes(to, m3);
	};
	enum class Solids { All, Sinking, Floating };
	// what of a cell is of these phases (never its wall), with its enthalpy at its temperature; of its solids (Stage
	// 71) those that sink into the layer `to`'s liquid (any out of a layer with none), or those that float on it
	const auto move = [&](size_t from, size_t to, PhaseMask phases, double share, Solids which = Solids::All) {
		const CellState &c = state(from);
		const double rho_to = which == Solids::All ? 0.0 : density_of(to);
		const bool held_up = holds(table, c, Phase::Liquid);
		std::vector<SpeciesAmount> amounts;
		for (size_t s = 0; s < c.amount.size(); ++s) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (d.phase == Phase::Solid && which != Solids::All) {
				const bool lighter = solid_density(SpeciesId{ static_cast<int32_t>(s) }) < rho_to;
				if (which == Solids::Sinking ? held_up && lighter : !lighter) {
					continue;
				}
			}
			if (c.amount[s] > 0 && !d.wall && (phases & phase_bit(d.phase)) != 0) {
				const auto q = share >= 1.0 ? c.amount[s] : static_cast<int64_t>(static_cast<double>(c.amount[s]) * share);
				if (q > 0) {
					amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
				}
			}
		}
		if (amounts.empty()) {
			return;
		}
		const EdgeId edge = col.up[std::min(from, to)];
		// all of a layer goes with all its energy, so it is left empty and holding none
		size_t there = 0;
		for (const int64_t a : c.amount) {
			there += a != 0 ? 1 : 0;
		}
		bool every = there == amounts.size();
		for (const SpeciesAmount &m : amounts) {
			every = every && m.amount.quanta == c.amount[static_cast<size_t>(m.species.index)];
		}
		const bool all = from > 0 && every;
		const Energy energy = all ? Energy{ c.energy } : carried_from(from, amounts, kelvin(from));
		const double part_m3 = all ? 0.0 : moved_m3;
		const Refusal refused = transfer(edge, col.cells[from], amounts, energy);
		CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		if (refused == Refusal::None) {
			moved_with(from, to, part_m3);
		}
		// (Stage 88) all of a sealed vessel's layer goes with what it had taken of the vessel, too: its energy is its
		// own in that volume
		const double taken = world_.meta(col.cells[from]).volume;
		if (all && pressed && refused == Refusal::None && taken != 0.0) {
			const CellMeta &into = world_.meta(col.cells[to]);
			const CellMeta &out_of = world_.meta(col.cells[from]);
			Refusal moved = world_.press_layer(col.cells[from], out_of.over, 0.0, out_of.cushion);
			if (moved == Refusal::None) {
				moved = to == 0 ? world_.resize_column_top(col.top, std::min(into.volume + taken, into.column_volume))
								: world_.press_layer(col.cells[to], into.over, into.volume + taken, into.cushion);
			}
			CHEM_ASSERT(moved == Refusal::None, refusal_text(moved));
			thermal_valid_[static_cast<size_t>(col.cells[from].index)] = 0;
			thermal_valid_[static_cast<size_t>(col.cells[to].index)] = 0;
		}
	};
	const auto liquid = [&](size_t i) { return holds(table, state(i), Phase::Liquid); };
	const PhaseMask solids = phase_bit(Phase::Solid), gas = phase_bit(Phase::Gas);
	// gas rises, from the bottom up
	for (size_t i = n - 1; i >= 1; --i) {
		if (holds(table, state(i), Phase::Gas)) {
			move(i, i - 1, gas, 1.0);
		}
	}
	// the layers in use stay together under the top: one with no liquid over it rises into that place. (Stage 112) A
	// split vessel's top holds none: its sides' layers stay under it, and what comes into it is shared out (`sideways`)
	const bool split = col.share < 1.0;
	for (bool again = true; again;) {
		again = false;
		for (size_t i = split ? 2 : 1; i < n; ++i) {
			if (!empty(state(i)) && !liquid(i - 1) && (i == 1 || empty(state(i - 1)))) {
				move(i, i - 1, PHASES_ALL & ~gas, 1.0);
				again = true;
			}
		}
	}
	// solids sink to the lowest liquid; (Stage 71) one lighter than the liquid floats up to the topmost (ice on water)
	for (size_t i = 0; i + 1 < n; ++i) {
		if (holds(table, state(i), Phase::Solid) && liquid(i + 1)) {
			move(i, i + 1, solids, 1.0, Solids::Sinking);
		}
	}
	for (size_t i = n - 1; i >= 1; --i) {
		if (holds(table, state(i), Phase::Solid) && liquid(i) && liquid(i - 1)) {
			move(i, i - 1, solids, 1.0, Solids::Floating);
		}
	}
	// layers merge where the lower is the lighter, or where two are alike and no steep step is beside them
	const auto steep = [&](size_t i) { // between i and i + 1
		return i + 1 < n && liquid(i) && liquid(i + 1) && contrast(table, state(i), kelvin(i), state(i + 1), kelvin(i + 1)) > SPLIT_ABOVE;
	};
	const size_t first = split ? 1 : 0; // (Stage 112: a split vessel's film merges with neither side's layer)
	for (int round = 0; round < static_cast<int>(n) * 2; ++round) {
		bool merged = false;
		for (size_t i = first; i + 1 < n && !merged; ++i) {
			if (!liquid(i) || !liquid(i + 1)) {
				continue;
			}
			double up = 0.0, down = 0.0;
			if (!liquid_density(table, state(i), kelvin(i), up) || !liquid_density(table, state(i + 1), kelvin(i + 1), down)) {
				continue;
			}
			// (a part in a billion: what rounding leaves between two halves of one layer is no instability)
			const bool overturns = down < up * (1.0 - OVERTURN_BELOW);
			const bool alike = contrast(table, state(i), kelvin(i), state(i + 1), kelvin(i + 1)) < MERGE_BELOW && !(i > 0 && steep(i - 1)) && !steep(i + 1);
			if (overturns || alike) {
				move(i + 1, i, PHASES_ALL, 1.0);
				// the layers under it rise a place
				for (size_t k = i + 2; k < n; ++k) {
					if (!empty(state(k))) {
						move(k, k - 1, PHASES_ALL, 1.0);
					}
				}
				merged = true;
			}
		}
		if (!merged) {
			break;
		}
	}
	// Mixed by work (Stage 49, Stage 51): of the work a stirrer's turning or a pour's stream dissipates in the column,
	// MIXING_EFFICIENCY raises its potential energy. Two layers that exchange a volume v (each mixed as it lands) raise
	// it by g (rho_lower - rho_upper) v d, d the distance between their middles; at V_u V_l / (V_u + V_l) they are one,
	// and merge. The work is spent at one interface after another, from the bottom up (a stirrer stands on the floor)
	// or from the top down (a stream lands on the surface): where it pays for less, the two exchange what it pays for,
	// and the work is spent.
	const double area_m2 = world_.meta(col.top).column_area;
	const auto mix = [&](double budget, bool from_top) {
		for (size_t guard = 0; budget > 0.0 && area_m2 > 0.0 && guard < 2 * n; ++guard) {
			size_t i = n; // the interface: between i and i + 1, both liquid
			for (size_t k = 0; k + 1 < n; ++k) {
				const size_t at = from_top ? k : n - 2 - k;
				if (at >= first && liquid(at) && liquid(at + 1)) {
					i = at;
					break;
				}
			}
			if (i == n) {
				break;
			}
			double up = 0.0, down = 0.0;
			const double vu = solution_m3(table, state(i), volume_kelvin(i)), vl = solution_m3(table, state(i + 1), volume_kelvin(i + 1));
			if (!liquid_density(table, state(i), kelvin(i), up) || !liquid_density(table, state(i + 1), kelvin(i + 1), down) || !(vu > 0.0) || !(vl > 0.0)) {
				break;
			}
			const double whole = vu * vl / (vu + vl); // the volume exchanged that makes them one
			const Levels at = levels_of(table, world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, col.share);
			const double per_m3 = GRAVITY * (down > up ? down - up : 0.0) * (at.middle[i] - at.middle[i + 1]); // J a m^3 exchanged
			const double pays = per_m3 > 0.0 ? budget / per_m3 : whole;
			if (pays >= whole) {
				// one: the lower up into the upper, the layers under it up a place
				budget -= per_m3 * whole;
				move(i + 1, i, PHASES_ALL & ~gas, 1.0);
				for (size_t k = i + 2; k < n; ++k) {
					if (!empty(state(k))) {
						move(k, k - 1, PHASES_ALL, 1.0);
					}
				}
				continue;
			}
			// an exchange: v of each into the other, of its liquid and what is dissolved in it
			const PhaseMask wet = phase_bit(Phase::Liquid) | phase_bit(Phase::Aqueous);
			const double tu = kelvin(i), tl = kelvin(i + 1);
			const auto share_of = [&](size_t from, double share) {
				std::vector<SpeciesAmount> amounts;
				const CellState &c = state(from);
				for (size_t s = 0; s < c.amount.size(); ++s) {
					const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
					const auto q = static_cast<int64_t>(static_cast<double>(c.amount[s]) * share);
					if (c.amount[s] > 0 && !d.wall && (wet & phase_bit(d.phase)) != 0 && q > 0) {
						amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
					}
				}
				return amounts;
			};
			const std::vector<SpeciesAmount> sinks = share_of(i, pays / vu), rises = share_of(i + 1, pays / vl);
			if (!sinks.empty()) {
				const Energy energy = carried_from(i, sinks, tu);
				const double m3 = moved_m3;
				const Refusal refused = transfer(col.up[i], col.cells[i], sinks, energy);
				CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
				moved_with(i, i + 1, m3);
			}
			if (!rises.empty()) {
				const Energy energy = carried_from(i + 1, rises, tl);
				const double m3 = moved_m3;
				const Refusal refused = transfer(col.up[i], col.cells[i + 1], rises, energy);
				CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
				moved_with(i + 1, i, m3);
			}
			budget = 0.0;
		}
	};
	// stirred (Stage 49): what the turning dissipates, from the bottom up
	mix(MIXING_EFFICIENCY * world_.meta(col.top).stirring * step_seconds_ * col.share, false); // (Stage 112: a side's share of it)
	// A pour's stream (Stage 51): what drained into the top this step landed at meta(top).landing: its kinetic energy,
	// half its mass times that speed squared, is the work it does on the column. A jet of volume flux q and momentum
	// flux M = q u, it passes the top (where it lands; it entrains the top's own liquid, its volume flux growing), then
	// each layer under it: one no denser than the jet's mixture it passes whole, a denser one it plunges into no further
	// than a forced fountain rises (Turner), its buoyancy flux g' q against the first denser layer's. Along its path it
	// entrains at Ricou and Spalding's rate and carries what it entrains up into the top, paying for the lift from the
	// work; what is left of the work mixes the layers from the top down.
	{
		const size_t top_at = static_cast<size_t>(col.top.index);
		const double speed = world_.meta(col.top).landing;
		const double q = top_at < landed_m3_.size() ? landed_m3_[top_at] / step_seconds_ : 0.0;
		if (q > 0.0 && speed > 0.0 && area_m2 > 0.0 && liquid(0) && !split) { // (Stage 112: none in a split vessel, yet)
			double budget = MIXING_EFFICIENCY * 0.5 * landed_kg_[top_at] * speed * speed; // J
			const double momentum = q * speed, per_metre = jet_entrains(q, speed); // m^2/s
			const double jet_density = landed_kg_[top_at] / landed_m3_[top_at];
			double top_density = 0.0;
			const bool top_known = liquid_density(table, state(0), kelvin(0), top_density);
			const Levels at = levels_of(table, world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, col.share);
			double flux = q + per_metre * (top_known ? at.thick(0) : 0.0);
			const double mixture = (q * jet_density + (flux - q) * top_density) / flux;
			double reach = -1.0; // how far it plunges, once it meets a denser layer (m)
			// the layers between the top and the one it entrains: their height and their density times it (a cubic
			// metre lifted from layer k into the top raises the column by g [sum over them of (rho_k - rho_j) h_j +
			// (rho_k - rho_top) h_top / 2]: the layers between sink as layer k thins)
			const double top_h = 2.0 * (at.middle[0] - at.bottom[0]); // (twice its middle's height over its bottom)
			double between_h = 0.0, between_mass = 0.0;
			for (size_t k = 1; k < n && liquid(k) && top_known && budget > 0.0; ++k) {
				double d = 0.0;
				const double v = solution_m3(table, state(k), volume_kelvin(k));
				if (!liquid_density(table, state(k), kelvin(k), d) || !(v > 0.0)) {
					break;
				}
				const double h = at.thick(k);
				if (d > mixture && reach < 0.0) {
					const double buoyancy = GRAVITY * (d - mixture) / d * flux;
					reach = fountain_reach(momentum, buoyancy);
				}
				const double length = reach < 0.0 ? h : std::min(h, reach);
				// what it entrains of this layer, as far as the work pays to lift it to the top's middle
				const double per_m3 = std::max(GRAVITY * (d * between_h - between_mass + (d - top_density) * 0.5 * top_h), 0.0);
				double lift = std::min(per_metre * length * step_seconds_, v);
				if (per_m3 > 0.0) {
					lift = std::min(lift, budget / per_m3);
				}
				budget -= per_m3 * lift;
				// up the column edge by edge into the top, its enthalpy with it
				std::vector<SpeciesAmount> lifted;
				const CellState &c = state(k);
				for (size_t s = 0; s < c.amount.size(); ++s) {
					const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
					const auto amount = static_cast<int64_t>(static_cast<double>(c.amount[s]) * (lift / v));
					if (c.amount[s] > 0 && !def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous) && amount > 0) {
						lifted.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ amount } });
					}
				}
				if (!lifted.empty()) {
					const Energy carried = carried_from(k, lifted, kelvin(k));
					const double m3 = moved_m3;
					for (size_t j2 = k; j2 >= 1; --j2) {
						const Refusal refused = transfer(col.up[j2 - 1], col.cells[j2], lifted, carried);
						CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
					}
					moved_with(k, 0, m3);
				}
				flux += per_metre * length;
				between_h += h;
				between_mass += d * h;
				if (reach >= 0.0) {
					reach -= length;
					if (!(reach > 0.0)) {
						break;
					}
				}
			}
			mix(budget, true);
		}
	}
	// what is dissolved moves down its gradient between two layers that stay (Fick's law across the distance between
	// their middles); an ion with its field (Stage 63: Nernst and Planck's at no current, J_i = D_i (g_i - z_i c_i phi),
	// g_i its difference of concentration, c_i their mean, phi what carries no net charge), so a fast ion drags its
	// slow counter-ion and none runs ahead of it. A species moves no further than half the way to equal concentrations
	// (the ions together, by one factor); each direction's ions made whole by a carrier of the opposite charge that
	// moves both ways (what moves is neutral matter, `neutral_part`)
	const double area = world_.meta(col.top).column_area;
	const double dt = step_seconds_;
	const size_t species_n = static_cast<size_t>(table.species_count());
	std::vector<double> flux(species_n);
	std::vector<char> scaled(species_n);
	std::vector<double> d_of(species_n); // (Stage 75) each species' diffusion at the interface's temperature, once
	for (size_t i = 0; i + 1 < n && area > 0.0; ++i) {
		if (!liquid(i) || !liquid(i + 1)) {
			continue;
		}
		const double vu = solution_m3(table, state(i), volume_kelvin(i)), vl = solution_m3(table, state(i + 1), volume_kelvin(i + 1));
		if (!(vu > 0.0) || !(vl > 0.0)) {
			continue;
		}
		const Levels at = levels_of(table, world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, col.share);
		const double dz = at.middle[i] - at.middle[i + 1], across = at.across[i], t = 0.5 * (kelvin(i) + kelvin(i + 1));
		if (!(dz > 0.0)) {
			continue;
		}
		std::vector<SpeciesAmount> down_moves, up_moves;
		diffusion_moves(table, state(i), state(i + 1), vu, vl, dz, across, t, dt, flux, scaled, d_of, down_moves, up_moves);
		if (!down_moves.empty()) {
			const Energy energy = carried_from(i, down_moves, kelvin(i));
			const double m3 = moved_m3;
			const Refusal refused = transfer(col.up[i], col.cells[i], down_moves, energy);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			moved_with(i, i + 1, m3);
		}
		if (!up_moves.empty()) {
			const Energy energy = carried_from(i + 1, up_moves, kelvin(i + 1));
			const double m3 = moved_m3;
			const Refusal refused = transfer(col.up[i], col.cells[i + 1], up_moves, energy);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			moved_with(i + 1, i, m3);
		}
	}
	// a steep step and a spare layer: the thicker neighbour splits in two halves (one split a step); the steepest
	// step whose thicker neighbour can still be halved (Stage 63: a step resolved to the thinnest layers beside it
	// leaves the next steepest its turn)
	if (empty(state(n - 1)) && area > 0.0) {
		size_t at = n, thick = n;
		double steepest = SPLIT_ABOVE;
		const Levels levels = levels_of(table, world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, col.share);
		for (size_t i = first; i + 1 < n; ++i) {
			if (liquid(i) && liquid(i + 1)) {
				const double c = contrast(table, state(i), kelvin(i), state(i + 1), kelvin(i + 1));
				const size_t thicker = solution_m3(table, state(i), volume_kelvin(i)) >= solution_m3(table, state(i + 1), volume_kelvin(i + 1)) ? i : i + 1;
				if (c > steepest && levels.thick(thicker) > 2.0 * THINNEST) {
					steepest = c;
					at = i;
					thick = thicker;
				}
			}
		}
		if (at < n) {
			// every layer under it down a place, then half of it into the place it leaves
			for (size_t k = n - 1; k > thick + 1; --k) {
				if (!empty(state(k - 1))) {
					move(k - 1, k, PHASES_ALL, 1.0);
				}
			}
			move(thick, thick + 1, PHASES_ALL & ~gas, 0.5);
		}
	}
	// (Stage 88) a sealed vessel is sized: its layers at its pressure, its top what they leave there
	if (pressed) {
		size_vessel(col);
		return;
	}
	// the top is the size its layers leave it (Stage 112: a split vessel's, both sides', in `sideways`)
	if (split) {
		return;
	}
	const CellMeta &top = world_.meta(col.top);
	double below = 0.0;
	for (size_t i = 1; i < n; ++i) {
		const Fill f = fill_of(table, state(i), volume_kelvin(i));
		below += f.defined ? f.condensed : 0.0;
	}
	const double size = top.column_volume - below;
	if (size != top.volume && size > 0.0) {
		const Refusal refused = world_.resize_column_top(col.top, size);
		CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
	}
}

// (Stage 88) Work between two cells of a sealed vessel (World::work), in the step's flows as a transfer's energy is.
Refusal Simulation::work(EdgeId edge, CellId from, Energy energy) {
	const Edge &e = world_.edges()[static_cast<size_t>(edge.index)];
	thermal_valid_[static_cast<size_t>(e.a.index)] = 0;
	thermal_valid_[static_cast<size_t>(e.b.index)] = 0;
	const Refusal refused = world_.work(edge, from, energy);
	if (refused == Refusal::None) {
		const size_t at = static_cast<size_t>(edge.index) * PROCESSES + static_cast<size_t>(process_);
		if (flows_.energy.size() <= at) {
			flows_.energy.resize(world_.edges().size() * PROCESSES, 0);
			flows_.grams.resize(world_.edges().size() * PROCESSES, 0.0);
		}
		flows_.energy[at] += (from == e.a ? 1 : -1) * energy.quanta;
	}
	return refused;
}

void Simulation::lift_volume(CellId layer, CellId top, double m3) {
	const CellMeta &l = world_.meta(layer), &t = world_.meta(top);
	if (!l.pressed || !(m3 > 0.0) || !(t.column_volume > 0.0)) {
		return;
	}
	Refusal moved = world_.press_layer(layer, l.over, std::max(l.volume - m3, 0.0), l.cushion);
	if (moved == Refusal::None) {
		moved = world_.resize_column_top(top, std::min(t.volume + m3, t.column_volume));
	}
	CHEM_ASSERT(moved == Refusal::None, refusal_text(moved));
	thermal_valid_[static_cast<size_t>(layer.index)] = 0;
	thermal_valid_[static_cast<size_t>(top.index)] = 0;
}

void Simulation::size_vessels() {
	find_columns();
	for (const Column &col : columns_) {
		size_vessel(col);
	}
}

// (Stage 88, GAME_SPEC §6, Liquids that give) A sealed vessel sized. Its layers stand at its pressure, each taking the
// volume it needs there; its top holds what they leave. Since it was last sized each layer has grown or shrunk at the
// pressure it stood at, p: that work, -p (V_now - V_taken), is booked between it and the top first. Then the one
// pressure P at which the whole is full: each cell, holding its energy in its volume now, takes at P the volume V'
// with the work -(P - P_atm) (V' - V_now) in it (thermo's at_pressure: its enthalpy at P what stands), and P is the
// root of sum V'(P) = the whole (falling with P: bracketed, then regula falsi). With no gas in it and more room than
// its liquids take at any pressure it is at next to none (LEAST: a void, in its top). The work between its cells is
// work along its column's edges (World::work), what one gives the other takes: nothing is made.
bool Simulation::size_vessel(const Column &col) {
	const SpeciesTable &table = world_.species();
	const size_t n = col.cells.size();
	const CellMeta &top = world_.meta(col.top);
	if (!top.sealed || top.frozen || n < 2 || !(top.column_volume > 0.0)) {
		return false;
	}
	const auto index = static_cast<size_t>(&col - columns_.data());
	if (sized_.size() != columns_.size()) {
		sized_.assign(columns_.size(), {});
	}
	std::vector<uint64_t> &kept = sized_[index];
	bool same = kept.size() == n;
	for (size_t i = 0; same && i < n; ++i) {
		same = kept[i] == world_.revision(col.cells[i]);
	}
	if (same) {
		return false;
	}
	constexpr double LEAST = 1.0; // Pa
	const double whole = top.column_volume;
	struct Part {
		bool holds = false;
		double energy = 0.0, volume = 0.0, pending = 0.0; // J (E = U + P_atm V, in its volume now), m^3, J
		double sized = 0.0, gas = 0.0; // m^3, at the pressure found: its volume, and its gas's share of it
	};
	std::vector<Part> parts(n);
	double below = 0.0, pending = 0.0;
	for (size_t i = 1; i < n; ++i) {
		const CellId c = col.cells[i];
		const CellMeta &m = world_.meta(c);
		const CellState &x = world_.snapshot_cell(c);
		if (!m.pressed) {
			return false;
		}
		Part &part = parts[i];
		part.holds = !empty(x);
		if (!part.holds) {
			continue; // (an empty layer takes none: it gave what it had taken with what it held)
		}
		// where it stands against its cushion: the volume it takes now, and the work it has done on its vessel getting
		// there since it was last sized
		const LayerNow now = layer_now(table, x, m);
		if (!now.defined) {
			return false;
		}
		part.volume = now.volume;
		part.pending = -now.work;
		part.energy = static_cast<double>(x.energy) * JOULE_PER_QUANTUM + part.pending;
		below += part.volume;
		pending += part.pending;
	}
	{
		const CellState &x = world_.snapshot_cell(col.top);
		Part &part = parts[0];
		part.holds = !empty(x);
		part.volume = whole - below; // what its layers leave it now
		part.pending = -pending; // (the layers' work on it, as they grew)
		part.energy = static_cast<double>(x.energy) * JOULE_PER_QUANTUM + part.pending;
	}
	// what its cells take together at a pressure (none: -1)
	const auto takes = [&](double pressure) {
		double sum = 0.0;
		for (size_t i = 0; i < n; ++i) {
			Part &part = parts[i];
			part.sized = 0.0;
			if (!part.holds) {
				continue;
			}
			const AtPressure at = at_pressure(table, world_.snapshot_cell(col.cells[i]), part.energy, part.volume, pressure);
			if (!at.defined) {
				return -1.0;
			}
			part.sized = at.volume;
			part.gas = at.gas;
			sum += at.volume;
		}
		return sum;
	};
	const Thermal &now = thermal(col.top);
	double lo = now.defined && now.pressure > LEAST ? now.pressure : P_ATMOSPHERE, hi = lo;
	double at_lo = takes(lo), at_hi = at_lo;
	if (at_lo < 0.0) {
		return false;
	}
	if (at_lo > whole) { // it needs more room than it has here: a higher pressure
		while (at_hi > whole && hi < 1e13) {
			lo = hi;
			at_lo = at_hi;
			hi *= 2.0;
			at_hi = takes(hi);
			if (at_hi < 0.0) {
				return false;
			}
		}
	} else {
		while (at_lo < whole && lo > LEAST) {
			hi = lo;
			at_hi = at_lo;
			lo = std::max(0.5 * lo, LEAST);
			at_lo = takes(lo);
			if (at_lo < 0.0) {
				return false;
			}
		}
	}
	double pressure = at_lo <= whole ? lo : hi; // (a void at the least pressure; or where it fits)
	if (at_lo > whole && at_hi < whole) {
		// regula falsi between them (Illinois'), the volume falling with the pressure
		double f_lo = at_lo - whole, f_hi = at_hi - whole;
		int side = 0;
		for (int i = 0; i < 100 && hi - lo > 1e-13 * hi; ++i) {
			double middle = (lo * f_hi - hi * f_lo) / (f_hi - f_lo);
			if (!(middle > lo && middle < hi)) {
				middle = 0.5 * (lo + hi);
			}
			const double at = takes(middle);
			if (at < 0.0) {
				return false;
			}
			const double f = at - whole;
			if (f == 0.0) {
				lo = hi = middle;
				break;
			}
			if (f > 0.0) {
				lo = middle;
				f_lo = f;
				f_hi *= side == 1 ? 0.5 : 1.0;
				side = 1;
			} else {
				hi = middle;
				f_hi = f;
				f_lo *= side == -1 ? 0.5 : 1.0;
				side = -1;
			}
		}
		pressure = hi; // (where it fits, from the side that does)
	}
	if (takes(pressure) < 0.0) {
		return false;
	}
	// each layer's energy moved by the work it gave as it grew and takes coming to the pressure; the top's the rest
	const double over = pressure - P_ATMOSPHERE;
	std::vector<int64_t> moves(n, 0);
	double layers = 0.0;
	for (size_t i = 1; i < n; ++i) {
		const Part &part = parts[i];
		if (part.holds) {
			moves[i] = std::llround((part.pending - over * (part.sized - part.volume)) / JOULE_PER_QUANTUM);
			layers += part.sized;
		}
	}
	bool moved = false;
	int64_t running = 0; // what the cells from i down take together: from the cell over them
	for (size_t i = n - 1; i >= 1; --i) {
		running += moves[i];
		if (running != 0) {
			const Refusal refused = work(col.up[i - 1], col.cells[i - 1], Energy{ running });
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			if (refused != Refusal::None) {
				return moved;
			}
			moved = true;
		}
	}
	// each layer's cushion: its share of the vessel's free volume, its top's gas's or a void's; never less than a
	// billionth of its own volume (a vessel full of liquid: a layer of it next to rigid)
	const double left_now = whole - layers;
	const double free = std::max(left_now - (parts[0].holds ? parts[0].sized - parts[0].gas : 0.0), 0.0);
	size_t holding = 0;
	for (size_t i = 1; i < n; ++i) {
		holding += parts[i].holds ? 1 : 0;
	}
	for (size_t i = 1; i < n; ++i) {
		const CellMeta &m = world_.meta(col.cells[i]);
		const double taken = parts[i].holds ? parts[i].sized : 0.0;
		const double cushion = parts[i].holds ? std::max(free / static_cast<double>(holding), 1e-9 * taken) : 0.0;
		if (m.over != over || m.volume != taken || m.cushion != cushion) {
			const Refusal refused = world_.press_layer(col.cells[i], over, taken, cushion);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			thermal_valid_[static_cast<size_t>(col.cells[i].index)] = 0;
			moved = true;
		}
	}
	const double left = whole - layers;
	if (left > 0.0 && left != top.volume) {
		const Refusal refused = world_.resize_column_top(col.top, left);
		CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		thermal_valid_[static_cast<size_t>(col.top.index)] = 0;
		moved = true;
	}
	kept.resize(n);
	for (size_t i = 0; i < n; ++i) {
		kept[i] = world_.revision(col.cells[i]);
	}
	return moved;
}

// ---------------------------------------------------------------- side by side (Stage 112, GAME_SPEC §6)
// A vessel's liquid may stand as two columns side by side under its one top, a left and a right, each with its share of
// the cross-section at every height. What is beside each other exchanges as what is over each other does, along the
// side edges between every two of their layers: what is dissolved by Fick's and Nernst and Planck's laws and heat by
// conduction across their overlap; the heavier side's liquid runs under the lighter's at a lock exchange's rate and the
// lighter's over it, so a difference across relaxes into one over and under, as it does; a stirred vessel's turbulence
// exchanges them; the two surfaces stand at one level. The top keeps a thin film of the surface over both sides
// (where it meets the air: evaporation, a gas dissolving); what comes into it past that is shared out by share.

namespace {

// (Stage 112) a lock exchange (Rotunno, Klemp, Bryan and Muraki 2011, J. Fluid Mech. 675, 1-26, section 3: the
// Boussinesq two-layer shallow-water solution with Benjamin's front conditions, which their Navier-Stokes runs bear
// out) holds at the lock a zone of constant state, each layer half the depth, the lower moving at 0.4746 sqrt(g' H):
// the volume exchanged 0.4746 sqrt(g' H) H / 2 a metre of the partition a second (docs/DATA_SOURCES.md)
constexpr double LOCK_FRONT = 0.4746;
// the exchange across is read over this many slices of the depth (and at every interface of either side)
constexpr int EXCHANGE_SLICES = 32;
// two sides' densities at a height alike within this, at the least (kg/m^3: a merge's contrast, a ten-thousandth of
// the solution's mass in what is dissolved, is about a tenth of a kg/m^3)
constexpr double ALIKE_KG_M3 = 0.1;
// the two surfaces at one level within this (m), and the surface film the top keeps over both sides, this thick at
// most and never more than this share of the liquid (design values)
constexpr double LEVEL_WITHIN = 1e-6, FILM = THINNEST, FILM_SHARE = 0.1;
// no move across takes more than this share of a layer (a layer beside another is never emptied by it)
constexpr double ACROSS_AT_MOST = 0.5;

// the share of a unit disc left of the chord at u from its centre, (2 / pi) int_-1^u sqrt(1 - t^2) dt: for u <= 0 by
// t = s^2 - 1, smooth at the rim, Simpson's rule; the rest by symmetry
double disc_left(double u) {
	if (u > 0.0) {
		return 1.0 - disc_left(-u);
	}
	constexpr int N = 512;
	const double top = std::sqrt(std::max(1.0 + u, 0.0)), h = top / N;
	double sum = 0.0;
	for (int k = 0; k <= N; ++k) {
		const double s = k * h;
		const double f = 2.0 * s * s * std::sqrt(std::max(2.0 - s * s, 0.0));
		sum += (k == 0 || k == N ? 1.0 : (k % 2 != 0 ? 4.0 : 2.0)) * f;
	}
	return sum * h / 3.0 * 2.0 / PI;
}

} // namespace

double split_offset(double share) {
	// (asked again and again for a vessel's few boundaries: the last ones kept)
	static thread_local std::array<std::pair<double, double>, 64> kept{};
	static thread_local size_t next = 0;
	for (const auto &[s, u] : kept) {
		if (s == share && s != 0.0) {
			return u;
		}
	}
	double lo = -1.0, hi = 1.0;
	for (int i = 0; i < 60; ++i) {
		const double middle = 0.5 * (lo + hi);
		(disc_left(middle) < share ? lo : hi) = middle;
	}
	const double u = 0.5 * (lo + hi);
	kept[next] = { share, u };
	next = (next + 1) % kept.size();
	return u;
}

double split_chord(double area, double share) {
	const double u = split_offset(share);
	return area > 0.0 ? 2.0 * std::sqrt(std::max(1.0 - u * u, 0.0)) * std::sqrt(area / PI) : 0.0;
}

namespace {

// the middle (centroid) across of a unit disc's strip between the chords at offsets a and b, its share of the disc
// `share`: (2/3) ((1 - a^2)^(3/2) - (1 - b^2)^(3/2)) / (pi share)
double strip_middle(double a, double b, double share) {
	const auto cube = [](double u) {
		const double w = std::max(1.0 - u * u, 0.0);
		return w * std::sqrt(w);
	};
	return share > 0.0 ? (2.0 / 3.0) * (cube(a) - cube(b)) / (PI * share) : 0.5 * (a + b);
}

} // namespace

Simulation::Across Simulation::across_of(const Sides &sd) const {
	Across out;
	const size_t n = sd.at.size();
	out.cumulative.assign(n + 1, 0.0);
	for (size_t k = 0; k < n; ++k) {
		out.cumulative[k + 1] = out.cumulative[k] + columns_[sd.at[k]].share;
	}
	out.u.assign(n + 1, 0.0);
	out.u[0] = -1.0;
	out.u[n] = 1.0;
	for (size_t k = 1; k < n; ++k) {
		out.u[k] = split_offset(out.cumulative[k]);
	}
	out.middle.assign(n, 0.0);
	for (size_t k = 0; k < n; ++k) {
		out.middle[k] = strip_middle(out.u[k], out.u[k + 1], columns_[sd.at[k]].share);
	}
	return out;
}

bool Simulation::is_split(CellId top) {
	find_columns();
	return std::any_of(sides_.begin(), sides_.end(), [&](const Sides &s) { return s.top == top; });
}

std::vector<SpeciesAmount> Simulation::part_of(CellId cell, double part, PhaseMask phases) const {
	const SpeciesTable &table = world_.species();
	const CellState &c = world_.snapshot_cell(cell);
	std::vector<SpeciesAmount> out;
	for (size_t s = 0; s < c.amount.size(); ++s) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (c.amount[s] <= 0 || d.wall || (phases & phase_bit(d.phase)) == 0) {
			continue;
		}
		const auto q = part >= 1.0 ? c.amount[s] : static_cast<int64_t>(static_cast<double>(c.amount[s]) * part);
		if (q > 0) {
			out.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
		}
	}
	return out;
}

void Simulation::pass(EdgeId edge, CellId from, std::vector<SpeciesAmount> &amounts) {
	if (edge.index < 0 || amounts.empty()) {
		return;
	}
	const SpeciesTable &table = world_.species();
	const CellState &c = world_.snapshot_cell(from);
	// all it holds goes with all its energy, so that it is left empty and holding none
	size_t there = 0;
	for (const int64_t a : c.amount) {
		there += a != 0 ? 1 : 0;
	}
	bool every = there == amounts.size();
	for (const SpeciesAmount &m : amounts) {
		every = every && m.amount.quanta == c.amount[static_cast<size_t>(m.species.index)];
	}
	if (!every) {
		neutral_part(table, amounts);
		std::erase_if(amounts, [](const SpeciesAmount &m) { return m.amount.quanta == 0; });
		if (amounts.empty()) {
			return;
		}
	}
	const Energy energy = every ? Energy{ c.energy } : enthalpy_carried(table, amounts, column_kelvin(from));
	const Refusal refused = in_step_ ? transfer(edge, from, amounts, energy) : world_.transfer(edge, from, amounts, energy);
	CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
}

void Simulation::whole_move(const Column &col, size_t from, size_t to) {
	std::vector<SpeciesAmount> all = part_of(col.cells[from], 1.0, PHASES_ALL);
	pass(col.up[std::min(from, to)], col.cells[from], all);
}

bool Simulation::make_room(const Column &col, size_t at) {
	const size_t n = col.cells.size();
	if (at < 1 || at >= n || !empty(world_.snapshot_cell(col.cells[n - 1]))) {
		return false;
	}
	for (size_t k = n - 1; k > at; --k) {
		if (!empty(world_.snapshot_cell(col.cells[k - 1]))) {
			whole_move(col, k - 1, k);
		}
	}
	return true;
}

void Simulation::share_out(const Sides &sd) {
	const SpeciesTable &table = world_.species();
	for (const size_t at : sd.at) {
		if (columns_[at].cells.size() < 2) {
			return;
		}
	}
	const CellMeta &top = world_.meta(sd.top);
	const CellState &x = world_.snapshot_cell(sd.top);
	const double kelvin = column_kelvin(sd.top);
	// its liquid past the film it keeps, and all its solids (they sink into each column's liquid as they would)
	double layers = 0.0;
	for (const size_t at : sd.at) {
		const Column &c = columns_[at];
		for (size_t i = 1; i < c.cells.size(); ++i) {
			layers += solution_m3(table, world_.snapshot_cell(c.cells[i]), column_kelvin(c.cells[i]));
		}
	}
	const double own = solution_m3(table, x, kelvin);
	const double level = height_of(top, layers + own);
	const double film = std::min(FILM * area_at(top, level), FILM_SHARE * (layers + own));
	const double part = own > film ? (own - film) / own : 0.0;
	std::vector<int64_t> left(x.amount.size(), 0);
	bool any = false;
	for (size_t s = 0; s < x.amount.size(); ++s) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (x.amount[s] > 0 && !d.wall && d.phase != Phase::Gas) {
			left[s] = d.phase == Phase::Solid ? x.amount[s] : static_cast<int64_t>(static_cast<double>(x.amount[s]) * part);
			any = any || left[s] > 0;
		}
	}
	if (!any) {
		return;
	}
	// each column its share of it, made neutral; the last what is left of the whole, so that every quantum goes one way
	const std::vector<int64_t> whole = left;
	for (size_t k = 0; k < sd.at.size(); ++k) {
		const Column &c = columns_[sd.at[k]];
		std::vector<SpeciesAmount> amounts;
		for (size_t s = 0; s < left.size(); ++s) {
			const int64_t q = k + 1 == sd.at.size() ? left[s] : std::min(left[s], static_cast<int64_t>(static_cast<double>(whole[s]) * c.share));
			if (q > 0) {
				amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
			}
		}
		if (k + 1 < sd.at.size()) {
			neutral_part(table, amounts);
			std::erase_if(amounts, [](const SpeciesAmount &m) { return m.amount.quanta == 0; });
		}
		for (const SpeciesAmount &m : amounts) {
			left[static_cast<size_t>(m.species.index)] -= m.amount.quanta;
		}
		pass(c.up[0], sd.top, amounts);
	}
}

std::vector<double> Simulation::column_bottoms(const Column &col) {
	return levels_of(world_.species(), world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, col.share).bottom;
}

// (Stage 112) how two neighbours differ by height: the heights at which their densities differ by more than a
// twentieth of the vessel's range of density (or ALIKE_KG_M3), and their contrast at each height over the depth. They
// may be one where the first is no more than two of the thinnest layers and the second under a steep step's (a gradient
// resolved into thin layers on each lines up as a whole, not layer by layer; two solutions of one density and other
// colours never)
Simulation::Difference Simulation::difference(const Sides &sd, size_t k) {
	const SpeciesTable &table = world_.species();
	const Column *side[2] = { &columns_[sd.at[k]], &columns_[sd.at[k + 1]] };
	const auto kelvin_of = [this](CellId c) { return column_kelvin(c); };
	struct Piece {
		double bottom, top, rho;
		CellId cell;
	};
	std::vector<Piece> pieces[2];
	double least = 1e30, most = 0.0;
	for (int s = 0; s < 2; ++s) {
		const Column &col = *side[s];
		const Levels lv = levels_of(table, world_, sd.top, col.cells, kelvin_of, col.share);
		for (size_t i = 1; i < col.cells.size(); ++i) {
			const CellState &x = world_.snapshot_cell(col.cells[i]);
			double rho = 0.0;
			if (!holds(table, x, Phase::Liquid) || !liquid_density(table, x, column_kelvin(col.cells[i]), rho) || !(lv.top[i] > lv.bottom[i])) {
				continue;
			}
			pieces[s].push_back(Piece{ lv.bottom[i], lv.top[i], rho, col.cells[i] });
			least = std::min(least, rho);
			most = std::max(most, rho);
		}
	}
	if (pieces[0].empty() || pieces[1].empty()) {
		return Difference{}; // (one with no liquid: nothing to hold apart)
	}
	std::vector<double> cuts;
	for (const auto &ps : pieces) {
		for (const Piece &p : ps) {
			cuts.push_back(p.bottom);
			cuts.push_back(p.top);
		}
	}
	std::sort(cuts.begin(), cuts.end());
	const auto piece_at = [&](int s, double z) -> const Piece * {
		for (const Piece &p : pieces[s]) {
			if (z >= p.bottom && z < p.top) {
				return &p;
			}
		}
		return nullptr;
	};
	const double apart = std::max(0.05 * (most - least), ALIKE_KG_M3);
	double unlike = 0.0, differ = 0.0, depth = 0.0;
	for (size_t c = 0; c + 1 < cuts.size(); ++c) {
		const double z = 0.5 * (cuts[c] + cuts[c + 1]), h = cuts[c + 1] - cuts[c];
		const Piece *a = piece_at(0, z), *b = piece_at(1, z);
		if (a == nullptr || b == nullptr || !(h > 0.0)) {
			continue;
		}
		unlike += std::fabs(a->rho - b->rho) > apart ? h : 0.0;
		differ += contrast(table, world_.snapshot_cell(a->cell), column_kelvin(a->cell), world_.snapshot_cell(b->cell), column_kelvin(b->cell)) * h;
		depth += h;
	}
	return Difference{ unlike, depth > 0.0 ? differ / depth : 0.0 };
}

bool Simulation::alike_pair(const Sides &sd, size_t k) {
	const Difference d = difference(sd, k);
	return d.unlike < 2.0 * THINNEST && d.mean < SPLIT_ABOVE;
}

// (Stage 112) a steep step between two neighbours: what stands at each height differs, over the depth, by more than a
// steep step between two layers does (two columns of layers that line up are no steep step, however their layers'
// boundaries are offset)
double Simulation::boundary_contrast(const Sides &sd, size_t k) {
	return difference(sd, k).mean;
}

void Simulation::link_sides(CellId top) {
	find_columns();
	const auto sd = std::find_if(sides_.begin(), sides_.end(), [&](const Sides &s) { return s.top == top; });
	if (sd == sides_.end()) {
		return;
	}
	std::vector<std::vector<CellId>> cols;
	for (const size_t at : sd->at) {
		cols.push_back(columns_[at].cells);
	}
	const std::vector<std::vector<int32_t>> edge = sd->edge;
	// each layer its column's share, place, hold and divider (one grown under it since: its head's; its place its
	// column's from the left)
	for (size_t k = 0; k < cols.size(); ++k) {
		const CellMeta head = world_.meta(cols[k][1]);
		for (size_t i = 1; i < cols[k].size(); ++i) {
			const CellMeta &m = world_.meta(cols[k][i]);
			if (m.share != head.share || m.side != k || m.held != head.held) {
				world_.set_side(cols[k][i], head.share, static_cast<uint8_t>(k), head.held);
			}
			if (!(world_.meta(cols[k][i]).divider == head.divider)) {
				world_.set_divider(cols[k][i], head.divider);
			}
		}
	}
	for (size_t k = 0; k + 1 < cols.size(); ++k) {
		const size_t nb = cols[k + 1].size();
		for (size_t i = 1; i < cols[k].size(); ++i) {
			for (size_t j = 1; j < nb; ++j) {
				if (edge[k][i * nb + j] < 0) {
					const Refusal made = world_.connect_side(cols[k][i], cols[k + 1][j]);
					CHEM_ASSERT(made == Refusal::None, refusal_text(made));
				}
			}
		}
	}
	find_columns();
}

Refusal Simulation::split_vessel(CellId top, double share, bool held) {
	if (top.index < 0 || top.index >= world_.cell_count()) {
		return Refusal::UnknownCell;
	}
	const CellMeta &m = world_.meta(top);
	if (in_step_ || !(share > 0.0 && share < 1.0) || !(m.column_volume > 0.0) || m.sealed || m.frozen || m.layer) {
		return in_step_ ? Refusal::MidStep : Refusal::BadValue;
	}
	find_columns();
	const auto own = std::find_if(columns_.begin(), columns_.end(), [&](const Column &c) { return c.top == top; });
	if (own == columns_.end() || is_split(top)) {
		return Refusal::BadValue;
	}
	// the left: the vessel's own layers and a block of spare ones under them; the right as many beside them
	CellId bottom = own->cells.back();
	for (int k = 0; k < COLUMN_BLOCK; ++k) {
		bottom = world_.add_layer_under(bottom);
	}
	find_columns();
	const std::vector<CellId> left = std::find_if(columns_.begin(), columns_.end(), [&](const Column &c) { return c.top == top; })->cells;
	CellId under = top;
	for (size_t i = 1; i < left.size(); ++i) {
		under = world_.add_layer_under(under);
		world_.set_side(under, 1.0 - share, 1);
	}
	for (size_t i = 1; i < left.size(); ++i) {
		world_.set_side(left[i], share, 0, held);
	}
	link_sides(top);
	const auto sd = std::find_if(sides_.begin(), sides_.end(), [&](const Sides &s) { return s.top == top; });
	CHEM_ASSERT(sd != sides_.end(), "a split vessel has two columns");
	const Column &l = columns_[sd->at[0]], &r = columns_[sd->at[1]];
	const size_t nr = r.cells.size();
	// each layer gives the one beside it the right's share of all it holds
	for (size_t i = 1; i < l.cells.size() && i < nr; ++i) {
		std::vector<SpeciesAmount> amounts = part_of(l.cells[i], 1.0 - share, PHASES_LIQUID | phase_bit(Phase::Solid)); // (its bubbles rise on its side)
		pass(EdgeId{ sd->edge[0][i * nr + i] }, l.cells[i], amounts);
	}
	// the top's liquid (the vessel's uppermost layer) into a place at the top of each side, past the film it keeps
	if (!empty(world_.snapshot_cell(l.cells[1])) || !empty(world_.snapshot_cell(r.cells[1]))) {
		make_room(l, 1);
		make_room(r, 1);
	}
	share_out(*sd);
	return Refusal::None;
}

bool Simulation::split_column(CellId top, size_t k) {
	find_columns();
	auto sd = std::find_if(sides_.begin(), sides_.end(), [&](const Sides &s) { return s.top == top; });
	if (sd == sides_.end() || k >= sd->at.size()) {
		return false;
	}
	const std::vector<CellId> cells = columns_[sd->at[k]].cells;
	const double share = columns_[sd->at[k]].share;
	const CellMeta head = world_.meta(cells[1]);
	std::vector<std::vector<CellId>> later;
	for (size_t p = k + 1; p < sd->at.size(); ++p) {
		later.push_back(columns_[sd->at[p]].cells);
	}
	// its right half: as many layers, under the top
	std::vector<CellId> made{ top };
	CellId under = top;
	for (size_t i = 1; i < cells.size(); ++i) {
		under = world_.add_layer_under(under);
		made.push_back(under);
	}
	// those right of it a place on; the halves each half its share, the right one its boundary's hold and divider
	for (size_t p = later.size(); p-- > 0;) {
		for (size_t i = 1; i < later[p].size(); ++i) {
			const CellMeta &m = world_.meta(later[p][i]);
			world_.set_side(later[p][i], m.share, static_cast<uint8_t>(k + 2 + p), m.held);
		}
	}
	for (size_t i = 1; i < made.size(); ++i) {
		world_.set_side(made[i], 0.5 * share, static_cast<uint8_t>(k + 1), head.held);
		world_.set_divider(made[i], head.divider);
	}
	for (size_t i = 1; i < cells.size(); ++i) {
		world_.set_divider(cells[i], CellMeta::Divider{});
		world_.set_side(cells[i], 0.5 * share, static_cast<uint8_t>(k), false);
	}
	if (!later.empty()) {
		world_.close_sides(cells[1], later.front()[1]); // (beside each other no more)
	}
	link_sides(top);
	sd = std::find_if(sides_.begin(), sides_.end(), [&](const Sides &s) { return s.top == top; });
	CHEM_ASSERT(sd != sides_.end(), "a split vessel");
	const size_t nb = made.size();
	// each layer gives its new half half of all it holds (its bubbles rise on its side)
	for (size_t i = 1; i < cells.size(); ++i) {
		std::vector<SpeciesAmount> amounts = part_of(cells[i], 0.5, PHASES_LIQUID | phase_bit(Phase::Solid));
		pass(EdgeId{ sd->edge[k][i * nb + i] }, cells[i], amounts);
	}
	return true;
}

Refusal Simulation::hold_sides(CellId top, bool held) {
	find_columns();
	const auto sd = std::find_if(sides_.begin(), sides_.end(), [&](const Sides &s) { return s.top == top; });
	if (sd == sides_.end()) {
		return Refusal::BadValue;
	}
	const std::vector<size_t> at = sd->at;
	for (size_t k = 0; k + 1 < at.size(); ++k) {
		world_.set_side(columns_[at[k]].cells[1], columns_[at[k]].share, static_cast<uint8_t>(k), held);
	}
	link_sides(top); // (every layer as its head)
	return Refusal::None;
}

Refusal Simulation::set_divider(CellId top, const CellMeta::Divider &divider) {
	if (in_step_) {
		return Refusal::MidStep;
	}
	find_columns();
	const auto sd = std::find_if(sides_.begin(), sides_.end(), [&](const Sides &s) { return s.top == top; });
	if (sd == sides_.end()) {
		return Refusal::BadValue;
	}
	const std::vector<size_t> at = sd->at;
	const Across x = across_of(*sd);
	// set down at the boundary nearest the middle, held while it stands; lifted, every divider and every hold
	size_t middle = 0;
	for (size_t k = 1; k + 1 < at.size(); ++k) {
		middle = std::fabs(x.cumulative[k + 1] - 0.5) < std::fabs(x.cumulative[middle + 1] - 0.5) ? k : middle;
	}
	for (size_t k = 0; k + 1 < at.size(); ++k) {
		const CellId head = columns_[at[k]].cells[1];
		const bool here = divider.thickness > 0.0 && k == middle;
		const Refusal set = world_.set_divider(head, here ? divider : CellMeta::Divider{});
		if (set != Refusal::None) {
			return set;
		}
		if (here || divider.thickness == 0.0) {
			world_.set_side(head, columns_[at[k]].share, static_cast<uint8_t>(k), here);
		}
	}
	link_sides(top); // (every layer as its head)
	return Refusal::None;
}

Refusal Simulation::join_vessel(CellId top) {
	find_columns();
	const auto sd = std::find_if(sides_.begin(), sides_.end(), [&](const Sides &s) { return s.top == top; });
	if (sd == sides_.end()) {
		return Refusal::BadValue;
	}
	for (size_t k = 0; k + 1 < sd->at.size(); ++k) {
		if (std::find(merging_.begin(), merging_.end(), std::pair<CellId, size_t>{ top, k }) == merging_.end()) {
			merging_.emplace_back(top, k);
		}
	}
	return Refusal::None;
}

void Simulation::merge_pair(const Sides &sd, size_t k) {
	const SpeciesTable &table = world_.species();
	const Column &l = columns_[sd.at[k]], &r = columns_[sd.at[k + 1]];
	const size_t nr = r.cells.size();
	const auto kelvin_of = [this](CellId c) { return column_kelvin(c); };
	const Levels la = levels_of(table, world_, sd.top, l.cells, kelvin_of, l.share), lb = levels_of(table, world_, sd.top, r.cells, kelvin_of, r.share);
	size_t highest = 0, lowest = 0; // the left one's layers that hold anything
	for (size_t i = 1; i < l.cells.size(); ++i) {
		if (!empty(world_.snapshot_cell(l.cells[i]))) {
			highest = highest == 0 ? i : highest;
			lowest = i;
		}
	}
	// each of the right one's layers into the left one's at its middle's height (over the left's: its topmost; under: its
	// lowest)
	for (size_t j = 1; j < nr; ++j) {
		if (empty(world_.snapshot_cell(r.cells[j]))) {
			continue;
		}
		size_t into = highest > 0 ? (lb.middle[j] >= la.top[highest] ? highest : lowest) : 1;
		for (size_t i = highest; i > 0 && i <= lowest; ++i) {
			if (lb.middle[j] >= la.bottom[i] && lb.middle[j] < la.top[i]) {
				into = i;
				break;
			}
		}
		// its bubbles up its own column into the top first (a side edge is no gas path), then all the rest across
		const std::vector<SpeciesAmount> gas = part_of(r.cells[j], 1.0, phase_bit(Phase::Gas));
		if (!gas.empty()) {
			const Energy carried = enthalpy_carried(table, gas, column_kelvin(r.cells[j]));
			for (size_t m = j; m >= 1; --m) {
				const Refusal refused = transfer(r.up[m - 1], r.cells[m], gas, carried);
				CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			}
		}
		std::vector<SpeciesAmount> all = part_of(r.cells[j], 1.0, PHASES_ALL);
		pass(EdgeId{ sd.edge[k][into * nr + j] }, r.cells[j], all);
	}
}

void Simulation::close_merged() {
	if (merging_.empty()) {
		return;
	}
	find_columns();
	std::vector<CellId> tops;
	for (const auto &[top, k] : merging_) {
		if (std::find(tops.begin(), tops.end(), top) == tops.end()) {
			tops.push_back(top);
		}
	}
	for (const CellId top : tops) {
		const auto sd = std::find_if(sides_.begin(), sides_.end(), [&](const Sides &s) { return s.top == top; });
		if (sd == sides_.end()) {
			continue;
		}
		const size_t n = sd->at.size();
		std::vector<char> gone(n, 0);
		for (const auto &[t, k] : merging_) {
			if (t == top && k + 1 < n) {
				gone[k + 1] = 1;
			}
		}
		// each survivor with the emptied ones after it: their shares its, the last one's boundary its
		struct Survivor {
			std::vector<CellId> cells;
			double share;
			bool held;
			CellMeta::Divider divider;
		};
		std::vector<Survivor> kept;
		std::vector<CellId> heads;
		for (size_t p = 0; p < n; ++p) {
			const Column &c = columns_[sd->at[p]];
			const CellMeta &head = world_.meta(c.cells[1]);
			if (!gone[p] || kept.empty()) {
				kept.push_back(Survivor{ c.cells, c.share, head.held, head.divider });
			} else {
				kept.back().share += c.share;
				kept.back().held = head.held;
				kept.back().divider = head.divider;
				heads.push_back(c.cells[1]);
			}
		}
		for (const CellId head : heads) {
			const Refusal closed = world_.unsplit(head);
			CHEM_ASSERT(closed == Refusal::None, refusal_text(closed));
		}
		for (size_t q = 0; q < kept.size(); ++q) {
			const Survivor &s = kept[q];
			const bool alone = kept.size() == 1, last = q + 1 == kept.size();
			for (size_t i = 1; i < s.cells.size(); ++i) {
				world_.set_divider(s.cells[i], CellMeta::Divider{});
				world_.set_side(s.cells[i], alone ? 0.0 : s.share, alone ? 0 : static_cast<uint8_t>(q), !alone && !last && s.held);
				if (!alone && !last) {
					world_.set_divider(s.cells[i], s.divider);
				}
			}
		}
		if (kept.size() > 1) {
			link_sides(top);
		}
		find_columns();
	}
	merging_.clear();
}

void Simulation::sideways() {
	find_columns();
	const SpeciesTable &table = world_.species();
	const double dt = step_seconds_;
	const size_t species_n = static_cast<size_t>(table.species_count());
	std::vector<double> flux(species_n), d_of(species_n);
	std::vector<char> scaled(species_n);
	const auto kelvin_of = [this](CellId c) { return column_kelvin(c); };
	for (const Sides &sd : sides_) {
		const CellMeta &top = world_.meta(sd.top);
		const size_t columns = sd.at.size();
		const Across x = across_of(sd);
		std::vector<char> emptied(columns, 0); // (merging into their left neighbours this step: only sized)
		for (const auto &[t, k] : merging_) {
			if (t == sd.top && k + 1 < columns) {
				emptied[k + 1] = 1;
			}
		}
		// the vessel's liquid, kg (a stirrer's turbulence is its power over it)
		double vessel_kg = 0.0;
		for (const size_t at : sd.at) {
			const Column &c = columns_[at];
			for (size_t i = 1; i < c.cells.size(); ++i) {
				double rho = 0.0;
				if (liquid_density(table, world_.snapshot_cell(c.cells[i]), column_kelvin(c.cells[i]), rho)) {
					vessel_kg += rho * solution_m3(table, world_.snapshot_cell(c.cells[i]), column_kelvin(c.cells[i]));
				}
			}
		}
		for (size_t b = 0; b + 1 < columns; ++b) {
			if (emptied[b] || emptied[b + 1]) {
				continue;
			}
			const Column &l = columns_[sd.at[b]], &r = columns_[sd.at[b + 1]];
			const Column *side[2] = { &l, &r };
			const size_t nr = r.cells.size();
			const std::vector<int32_t> &edges = sd.edge[b];
			const CellMeta::Divider &divider = world_.meta(l.cells[1]).divider; // (no liquid runs across it)
			const bool parted = divider.thickness > 0.0;
			const double boundary = x.cumulative[b + 1], between = x.middle[b + 1] - x.middle[b];
			const auto edge_of = [&](size_t i, size_t j) { return EdgeId{ edges[i * nr + j] }; }; // the left one's i, the right one's j
			const auto cell = [&](int k, size_t i) { return side[k]->cells[i]; };
			const auto state = [&](int k, size_t i) -> const CellState & { return world_.snapshot_cell(cell(k, i)); };
			const auto kelvin = [&](int k, size_t i) { return column_kelvin(cell(k, i)); };
			const auto liquid = [&](int k, size_t i) { return holds(table, state(k, i), Phase::Liquid); };
			const auto volume = [&](int k, size_t i) { return solution_m3(table, state(k, i), kelvin(k, i)); };
			const auto density = [&](int k, size_t i) {
				double rho = 0.0;
				return liquid_density(table, state(k, i), kelvin(k, i), rho) ? rho : 0.0;
			};
			// from column k's layer i to the other's layer j
			const auto across = [&](int k, size_t i, size_t j, std::vector<SpeciesAmount> &amounts) { pass(k == 0 ? edge_of(i, j) : edge_of(j, i), cell(k, i), amounts); };
			struct Summary {
				double v = 0.0;
				size_t high = 0, low = 0; // its topmost and lowest liquid layers (0: none)
			};
			const auto summary = [&](int k) {
				Summary out;
				for (size_t i = 1; i < side[k]->cells.size(); ++i) {
					if (liquid(k, i)) {
						out.v += volume(k, i);
						out.high = out.high == 0 ? i : out.high;
						out.low = i;
					}
				}
				return out;
			};
			// the two surfaces at one level: what stands higher runs across from its topmost liquid
			{
				const Summary a = summary(0), c = summary(1);
				const double ha = height_of(top, a.v / l.share), hc = height_of(top, c.v / r.share);
				const int from = ha > hc ? 0 : 1;
				const Summary &f = from == 0 ? a : c, &t = from == 0 ? c : a;
				const double dv = (from == 0 ? a.v * r.share - c.v * l.share : c.v * l.share - a.v * r.share) / (l.share + r.share);
				if (std::fabs(ha - hc) > LEVEL_WITHIN && f.high > 0 && dv > 0.0) {
					std::vector<SpeciesAmount> amounts = part_of(cell(from, f.high), std::min(dv / volume(from, f.high), ACROSS_AT_MOST), PHASES_LIQUID);
					across(from, f.high, t.high > 0 ? t.high : 1, amounts);
				}
			}
			// The exchange by height: at each height the liquid runs across by the difference of the two columns'
			// pressures there (each one's weight of liquid over that height), less the one offset that leaves no net flow
			// (the two surfaces at one level), at c sqrt(|dp| / rho) a slice of the boundary; c such that two even halves
			// carry Rotunno et al.'s flux across their lock (each layer half the depth at 0.4746 sqrt(g' H): c = 0.4746 3 /
			// sqrt 2). What runs across lands at the height its density belongs at on the other: merged into a layer alike
			// it, else a layer of its own between the lighter over it and the denser under it.
			if (!parted) {
				struct Piece {
					double bottom, top, rho;
					size_t at;
				};
				const auto pieces_of = [&](int k) {
					std::vector<Piece> out;
					const Levels lv = levels_of(table, world_, sd.top, side[k]->cells, kelvin_of, side[k]->share);
					for (size_t i = 1; i < side[k]->cells.size(); ++i) {
						if (liquid(k, i) && lv.top[i] > lv.bottom[i]) {
							out.push_back(Piece{ lv.bottom[i], lv.top[i], density(k, i), i });
						}
					}
					return out; // (from the top down)
				};
				const std::vector<Piece> pieces[2] = { pieces_of(0), pieces_of(1) };
				if (!pieces[0].empty() && !pieces[1].empty()) {
					const double surface[2] = { pieces[0].front().top, pieces[1].front().top };
					const double depth = std::min(surface[0], surface[1]);
					std::vector<double> cuts;
					for (int s = 0; s <= EXCHANGE_SLICES; ++s) {
						cuts.push_back(depth * s / EXCHANGE_SLICES);
					}
					for (const std::vector<Piece> &ps : pieces) {
						for (const Piece &p : ps) {
							for (const double z : { p.bottom, p.top }) {
								if (z > 0.0 && z < depth) {
									cuts.push_back(z);
								}
							}
						}
					}
					std::sort(cuts.begin(), cuts.end());
					cuts.erase(std::unique(cuts.begin(), cuts.end()), cuts.end());
					const auto piece_at = [&](int k, double z) -> const Piece * {
						for (const Piece &p : pieces[k]) {
							if (z >= p.bottom && z < p.top) {
								return &p;
							}
						}
						return nullptr;
					};
					const auto pressure = [&](int k, double z) {
						double p = 0.0;
						for (const Piece &q : pieces[k]) {
							p += q.rho * std::max(std::min(q.top, surface[k]) - std::max(q.bottom, z), 0.0);
						}
						return GRAVITY * p;
					};
					struct Slice {
						double dp, width; // Pa (the left one's over the right one's), m^2 (its height times the boundary's length)
						const Piece *of[2];
						double most; // m^3 a step: half the less of the two columns' volumes in it (no column overfilled in a step)
					};
					std::vector<Slice> slices;
					double rho_sum = 0.0, rho_n = 0.0, lo = 0.0, hi = 0.0;
					for (size_t s = 0; s + 1 < cuts.size(); ++s) {
						const double z = 0.5 * (cuts[s] + cuts[s + 1]);
						const Piece *pa = piece_at(0, z), *pb = piece_at(1, z);
						if (pa == nullptr || pb == nullptr) {
							continue;
						}
						const double dp = pressure(0, z) - pressure(1, z), whole = area_at(top, z) * (cuts[s + 1] - cuts[s]);
						slices.push_back(Slice{ dp, (cuts[s + 1] - cuts[s]) * split_chord(area_at(top, z), boundary), { pa, pb }, ACROSS_AT_MOST * std::min(l.share, r.share) * whole });
						rho_sum += pa->rho + pb->rho;
						rho_n += 2.0;
						lo = slices.size() == 1 ? dp : std::min(lo, dp);
						hi = slices.size() == 1 ? dp : std::max(hi, dp);
					}
					const double rho = rho_n > 0.0 ? rho_sum / rho_n : 0.0;
					const double c = LOCK_FRONT * 3.0 / std::sqrt(2.0);
					const auto speed = [&](double dp) { return dp >= 0.0 ? c * std::sqrt(dp / rho) : -c * std::sqrt(-dp / rho); };
					// a slice's volume across in the step, no more than it may carry (an explicit step's bound: what a narrow
					// column takes in a step it passes on in the next)
					const auto carries = [&](const Slice &sl, double offset) { return std::clamp(speed(sl.dp - offset) * sl.width * dt, -sl.most, sl.most); };
					const auto net = [&](double offset) {
						double q = 0.0;
						for (const Slice &sl : slices) {
							q += carries(sl, offset);
						}
						return q;
					};
					if (rho > 0.0 && hi - lo > OVERTURN_BELOW * rho * GRAVITY * depth) {
						// the offset that leaves no net flow (the flow falls as the offset rises)
						double lo_offset = lo, hi_offset = hi;
						for (int it = 0; it < 80; ++it) {
							const double m = 0.5 * (lo_offset + hi_offset);
							(net(m) > 0.0 ? lo_offset : hi_offset) = m;
						}
						const double offset = 0.5 * (lo_offset + hi_offset);
						// what each piece gives across this step, m^3 (the left one's from those that run right, the right's left)
						std::vector<double> gives[2] = { std::vector<double>(l.cells.size(), 0.0), std::vector<double>(nr, 0.0) };
						for (const Slice &sl : slices) {
							const double q = carries(sl, offset);
							const int from = q > 0.0 ? 0 : 1;
							gives[from][sl.of[from]->at] += std::fabs(q);
						}
						// each column's layers where they are now (a layer made in the other moves those under it a place)
						std::vector<size_t> where[2];
						for (int k = 0; k < 2; ++k) {
							where[k].resize(side[k]->cells.size());
							for (size_t i = 0; i < where[k].size(); ++i) {
								where[k][i] = i;
							}
						}
						// what arrives on the other from column k's layer i: at the height its density belongs at there
						const auto intrude = [&](int k, size_t i, double part) {
							const int to = 1 - k;
							const Column &into = *side[to];
							std::vector<SpeciesAmount> parcel = part_of(cell(k, i), part, PHASES_LIQUID);
							if (parcel.empty()) {
								return;
							}
							const double rho_in = density(k, i);
							const CellState &from_state = state(k, i);
							const double from_k = kelvin(k, i);
							size_t high = 0, low = 0, denser = 0, above = 0;
							for (size_t j = 1; j < into.cells.size(); ++j) {
								if (liquid(to, j)) {
									high = high == 0 ? j : high;
									low = j;
									if (denser == 0 && density(to, j) > rho_in) {
										denser = j;
									}
									if (denser == 0) {
										above = j;
									}
								}
							}
							if (high == 0) {
								across(k, i, 1, parcel);
								return;
							}
							for (const size_t near : { above, denser }) {
								if (near > 0 && contrast(table, from_state, from_k, state(to, near), kelvin(to, near)) < MERGE_BELOW) {
									across(k, i, near, parcel);
									return;
								}
							}
							size_t at = denser > 0 ? denser : low + 1;
							if (at >= into.cells.size()) {
								at = low; // (no place under it: it mixes into the lowest)
							} else if (!empty(state(to, at))) {
								if (make_room(into, at)) {
									for (size_t &w : where[to]) {
										w += w >= at ? 1 : 0; // (those from `at` down a place)
									}
								} else {
									at = denser > 0 ? denser : low; // (no room: it mixes into the nearest)
								}
							}
							across(k, i, at, parcel);
						};
						for (int k = 0; k < 2; ++k) {
							for (size_t i = 1; i < gives[k].size(); ++i) {
								if (gives[k][i] > 0.0) {
									const size_t now = where[k][i];
									const double v = volume(k, now);
									if (v > 0.0) {
										intrude(k, now, std::min(gives[k][i] / v, ACROSS_AT_MOST));
									}
								}
							}
						}
					}
				}
			}
			// what lies beside each other across the overlap of their heights, over the distance between the two columns'
			// middles
			const Levels la = levels_of(table, world_, sd.top, l.cells, kelvin_of, l.share), lb = levels_of(table, world_, sd.top, r.cells, kelvin_of, r.share);
			// stirred: its turbulence, u = (epsilon w)^(1/3) across the boundary's length w (Kolmogorov's), exchanges what
			// faces across as far as the two are one
			const double stir = !parted && vessel_kg > 0.0 && top.stirring > 0.0 ? cbrt(top.stirring / vessel_kg * split_chord(area_at(top, 0.0), boundary)) : 0.0;
			for (size_t i = 1; i < l.cells.size(); ++i) {
				if (!liquid(0, i)) {
					continue;
				}
				for (size_t j = 1; j < nr; ++j) {
					if (!liquid(1, j) || edge_of(i, j).index < 0) {
						continue;
					}
					const double lo = std::max(la.bottom[i], lb.bottom[j]), hi = std::min(la.top[i], lb.top[j]);
					if (!(hi > lo)) {
						continue;
					}
					const double whole = area_at(top, 0.5 * (lo + hi)), chord = split_chord(whole, boundary);
					const double vi = volume(0, i), vj = volume(1, j);
					if (!(chord > 0.0) || !(vi > 0.0) || !(vj > 0.0)) {
						continue;
					}
					if (stir > 0.0) {
						const double v = std::min(stir * (hi - lo) * chord * dt, vi * vj / (vi + vj));
						std::vector<SpeciesAmount> to_right = part_of(cell(0, i), std::min(v / vi, ACROSS_AT_MOST), PHASES_LIQUID),
													 to_left = part_of(cell(1, j), std::min(v / vj, ACROSS_AT_MOST), PHASES_LIQUID);
						across(0, i, j, to_right);
						across(1, j, i, to_left);
					}
					std::vector<SpeciesAmount> to_right, to_left;
					// (a divider's slab in series: its thickness at D over its formation factor, a path that much longer)
					diffusion_moves(table, state(0, i), state(1, j), volume(0, i), volume(1, j), between * std::sqrt(whole / PI) + divider.thickness * divider.formation,
							(hi - lo) * chord, 0.5 * (kelvin(0, i) + kelvin(1, j)), dt, flux, scaled, d_of, to_right, to_left);
					across(0, i, j, to_right);
					across(1, j, i, to_left);
				}
			}
		}
		// the top is the size every column's layers leave it
		double below = 0.0;
		for (const size_t at : sd.at) {
			const Column &c = columns_[at];
			for (size_t i = 1; i < c.cells.size(); ++i) {
				const Fill f = fill_of(table, world_.snapshot_cell(c.cells[i]), column_kelvin(c.cells[i]));
				below += f.defined ? f.condensed : 0.0;
			}
		}
		const double size = top.column_volume - below;
		if (size != top.volume && size > 0.0) {
			const Refusal refused = world_.resize_column_top(sd.top, size);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		}
	}
}

} // namespace chem
