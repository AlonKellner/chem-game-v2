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
//   - (Stage 909) a steep step between two layers is held on their link, a front of an age (`front_path`), never in
//     thin layers; a layer its field orders splits in halves, which then evolve apart;
//   - the top is the size its layers leave it.
// Every move is a transfer along the column's own edges: conserved, and checked as any other.
#include "chem/overlap.hpp"
#include "chem/sim.hpp"

#include "chem/conduit.hpp" // (Stage 697: the blend time's constant, FlowLaw)
#include "chem/emulsion.hpp"
#include "chem/error.hpp"
#include "chem/sediment.hpp"
#include "chem/math.hpp"

#include "chem/thermo.hpp"
#include "excess.hpp" // (Stage 572) a kilogram of water
#include "membrane.hpp" // (Stage 900) a membrane's crossing
#include "rates.hpp" // (Stage 1045) which laws go on an overlap

#include <algorithm>
#include <array>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <cstdio>
#include <cmath>
#include <vector>

namespace chem {

namespace {

// how much two layers differ, in units of what is worth a layer of its own: a kelvin, or a thousandth of the
// solution's mass in what is dissolved, summed over its species (GAME_SPEC §6: design values)
constexpr double SPLIT_ABOVE = 1.0, MERGE_BELOW = 0.1;
// (Stage 116) the most layers a column (a side) grows to: its resolution, whatever the step (at steps of a tenth of a
// second a split vessel's sides, splitting a layer a step faster than alike ones merged, grew without end)
constexpr size_t MOST_LAYERS = 32;
constexpr double KELVIN_UNIT = 1.0, FRACTION_UNIT = 1e-3;
constexpr double OVERTURN_BELOW = 1e-9; // the lower lighter by more than this share overturns
// (Stage 1192) a layer under a vapour's boiling point by more than this share of its pressure condenses it (a thousandth:
// some 0.03 K at 100 C; a boiling layer, at its balance, passes its steam on)
constexpr double SUBCOOLED_SHARE = 1e-3;
constexpr double TRACE_SHARE = 1e-3; // (Stage 63) an ion carrying less of a layer's conductance than this is a trace
constexpr double THINNEST = 2.5e-4; // m: no layer is split below twice this (a diffusion zone is sub-millimetre for minutes)
// (Stirred, Stage 49: MIXING_EFFICIENCY, chem/world.hpp)
// (Stage 420) each law of a column reads the column's own field (field_at), never standard gravity
// A pour's stream (Stage 51; docs/DATA_SOURCES.md): a round turbulent jet's volume flux grows as 0.32 Q0 x / d0
// (Ricou and Spalding 1961), so by 0.32 sqrt(pi / 4) sqrt(M) a metre of its path, M = Q0 u0 its momentum flux; one
// driven into a denser liquid rises no further than 2.46 M^(3/4) B^(-1/2) (Turner 1966's forced fountain), B its
// buoyancy flux
constexpr double JET_ENTRAINMENT = 0.32, FOUNTAIN_HEIGHT = 2.46;

// (Stage 909, GAME_SPEC §6 "A front between two layers") the path, m, over which two layers that met at a sharp step `age`
// s ago exchange in a step of dt what diffuses at d: two uniform media meeting carry D dc / (2 sqrt(pi D t)) across their
// boundary, over the step dc sqrt(D / pi) grown, grown = sqrt(age + dt) - sqrt(age), so D dc dt / path with path =
// dt sqrt(pi D) / grown; no longer than the layers' middles are apart (dz), where a front long aged comes to their middles'
// law. An age below nought: none (dz)
double front_path(double d, double age, double dt, double dz) {
	constexpr double ROOT_PI = 1.7724538509055160273; // sqrt(pi)
	if (!(age >= 0.0) || !(d > 0.0) || !(dt > 0.0)) {
		return dz;
	}
	const double grown = dt / (std::sqrt(age + dt) + std::sqrt(age));
	const double path = grown > 0.0 ? dt * ROOT_PI * std::sqrt(d) / grown : dz;
	return std::min(path, dz);
}

bool holds(const SpeciesTable &table, const CellState &c, Phase phase) {
	for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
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
	for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (c.amount[s] > 0 && !d.wall && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
			v += static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM * d.molar_volume;
		}
	}
	return v != 0.0 ? cell_liquid_volume(table, c, kelvin, true) : 0.0; // (Stage 108: each liquid by its own)
}

// a cell's temperature for its volume: its own, or 25 C where it has none (an empty layer)
// each dissolved species' share of its solution's mass
std::vector<double> fractions(const SpeciesTable &table, const CellState &c) {
	std::vector<double> w(c.amount.size(), 0.0);
	double total = 0.0;
	for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (c.amount[s] > 0 && !d.wall && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
			const double g = static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) }));
			total += g;
			if (d.phase == Phase::Aqueous) {
				w[s] = g;
			}
		}
	}
	for (size_t s = c.amount.first(); s < w.size(); s = c.amount.after(s)) {
		w[s] = total > 0.0 ? w[s] / total : 0.0;
	}
	return w;
}

double contrast(const SpeciesTable &table, const CellState &a, double ta, const CellState &b, double tb) {
	double out = std::fabs(ta - tb) / KELVIN_UNIT;
	// what is dissolved: the sum of the differences of its species' shares (Stage 63: a salt is its ions, and the sum
	// is the salt's own difference whichever way it is split)
	const std::vector<double> wa = fractions(table, a), wb = fractions(table, b);
	double dissolved = 0.0;
	for (size_t s = either_from(a.amount, b.amount, 0); s < a.amount.size(); s = either_from(a.amount, b.amount, s + 1)) {
		dissolved += std::fabs(wa[s] - wb[s]);
	}
	// (Stage 99, GAME_SPEC §6, Layers of liquids that do not mix) and its liquids: the sum of the differences of each
	// liquid species' share of the liquids' own mass (one liquid's is 1 in both: nought, and water over water as before)
	double liquids = 0.0, mass_a = 0.0, mass_b = 0.0;
	for (size_t s = either_from(a.amount, b.amount, 0); s < a.amount.size(); s = either_from(a.amount, b.amount, s + 1)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (d.phase == Phase::Liquid && !d.wall) {
			const double g = static_cast<double>(table.molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) }));
			mass_a += a.amount[s] > 0 ? static_cast<double>(a.amount[s]) * g : 0.0;
			mass_b += b.amount[s] > 0 ? static_cast<double>(b.amount[s]) * g : 0.0;
		}
	}
	if (mass_a > 0.0 && mass_b > 0.0) {
		for (size_t s = either_from(a.amount, b.amount, 0); s < a.amount.size(); s = either_from(a.amount, b.amount, s + 1)) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (d.phase == Phase::Liquid && !d.wall && (a.amount[s] > 0 || b.amount[s] > 0)) {
				const double g = static_cast<double>(table.molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) }));
				liquids += std::fabs((a.amount[s] > 0 ? static_cast<double>(a.amount[s]) * g : 0.0) / mass_a - (b.amount[s] > 0 ? static_cast<double>(b.amount[s]) * g : 0.0) / mass_b);
			}
		}
	}
	return std::max(out, (dissolved + liquids) / FRACTION_UNIT);
}

// (Stage 99) how many liquid species a cell holds, to two
int liquid_kinds(const SpeciesTable &table, const CellState &c) {
	int kinds = 0;
	for (size_t s = c.amount.first(); s < c.amount.size() && kinds < 2; s = c.amount.after(s)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		kinds += c.amount[s] > 0 && d.phase == Phase::Liquid && !d.wall ? 1 : 0;
	}
	return kinds;
}

// (Stage 99) whether a cell's liquid stands as more than one (GAME_SPEC §10: the hull's flash)
bool two_liquids(const SpeciesTable &table, const CellState &c) {
	return liquid_kinds(table, c) >= 2 && liquids_of(table, c).count > 1;
}

// (Stage 532) Whether a cell's liquids part into layers: it stands as more than one, and each would lie at least a
// molecule deep in the column: a film thinner than that is no layer (the last quanta of one, dried, frozen or
// condensed, parted and closed up again a step in two, a tube's frozen plug carried from cell to cell with them). `stands`: the liquids it stands as; returned, the densest of them, -1 where the
// cell does not part
constexpr double MOLECULE = 3e-10; // m: (18 cm^3/mol / N_A)^(1/3), water's
constexpr double NO_FILM = 1e-10; // m^3: over a molecule deep on any bench's cross-section (a third of a square metre)
// `breadth()`: the cross-section it would lie over, m^2 (asked only of a cell whose liquids are films at most)
template <typename Breadth>
int parting(const SpeciesTable &table, const CellState &whole, double kelvin, Breadth breadth, Liquids &stands) {
	if (liquid_kinds(table, whole) < 2) {
		return -1;
	}
	stands = liquids_of(table, whole);
	if (stands.count < 2) {
		return -1;
	}
	int densest = -1;
	double most = 0.0;
	for (int j = 0; j < stands.count; ++j) {
		CellState part;
		part.amount.assign(whole.amount.size(), 0);
		for (int k = 0; k < stands.kinds; ++k) {
			const auto s = static_cast<size_t>(stands.species[static_cast<size_t>(k)]);
			part.amount[s] = std::llround(stands.share[static_cast<size_t>(j)][static_cast<size_t>(k)] * static_cast<double>(whole.amount[s]));
		}
		double rho = 0.0;
		if (!liquid_density(table, part, kelvin, rho) || !(rho > 0.0)) {
			return -1;
		}
		const double m3 = solution_m3(table, part, kelvin);
		if (!(m3 > NO_FILM) && !(m3 > breadth() * MOLECULE)) {
			return -1;
		}
		if (rho > most) {
			most = rho;
			densest = j;
		}
	}
	return densest;
}

// (Stage 560, GAME_SPEC §6 "Drops") A cell of two liquids as its two, the lighter and the denser, each with what it
// dissolves (a molality is per all of a cell's solvent, so each solvent keeps its share), and what the laws of their drops
// ask of them in a field. False where it stands as another number of liquids, or they weigh the same.
struct TwoLiquids {
	CellState light, dense;
	double light_m3 = 0.0, dense_m3 = 0.0, kg = 0.0;
	emulsion::Pair pair;
};
bool as_two(const SpeciesTable &table, const CellState &whole, double kelvin, double field, TwoLiquids &out, bool soap = true) {
	if (liquid_kinds(table, whole) < 2) {
		return false;
	}
	const Liquids stands = liquids_of(table, whole);
	if (stands.count != 2) {
		return false;
	}
	std::array<CellState, 2> part;
	std::array<double, 2> solvent{}, rho{}, m3{};
	size_t water = 2; // (Stage 605) the part that holds what is dissolved; none (2) where neither liquid dissolves anything
	for (size_t j = 0; j < 2; ++j) {
		part[j].amount.assign(whole.amount.size(), 0);
	}
	for (int k = 0; k < stands.kinds; ++k) {
		const auto s = static_cast<size_t>(stands.species[static_cast<size_t>(k)]);
		const int64_t first = std::clamp<int64_t>(std::llround(stands.share[0][static_cast<size_t>(k)] * static_cast<double>(whole.amount[s])), 0, whole.amount[s]);
		part[0].amount[s] = first;
		part[1].amount[s] = whole.amount[s] - first;
		if (table.species(SpeciesId{ static_cast<int32_t>(s) }).dissolves) {
			solvent[0] += static_cast<double>(first);
			solvent[1] += static_cast<double>(whole.amount[s] - first);
		}
	}
	if (solvent[0] + solvent[1] > 0.0) {
		const size_t most = solvent[0] >= solvent[1] ? 0 : 1;
		water = most;
		const double share = solvent[most] / (solvent[0] + solvent[1]);
		for (size_t s = whole.amount.first(); s < whole.amount.size(); s = whole.amount.after(s)) {
			if (whole.amount[s] > 0 && table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Aqueous) {
				const int64_t q = share >= 1.0 ? whole.amount[s] : std::llround(share * static_cast<double>(whole.amount[s]));
				part[most].amount[s] = q;
				part[1 - most].amount[s] = whole.amount[s] - q;
			}
		}
	}
	for (size_t j = 0; j < 2; ++j) {
		m3[j] = solution_m3(table, part[j], kelvin);
		if (!liquid_density(table, part[j], kelvin, rho[j]) || !(rho[j] > 0.0) || !(m3[j] > 0.0)) {
			return false;
		}
	}
	const size_t light = rho[0] <= rho[1] ? 0 : 1, dense = 1 - light;
	out.pair.light_kg_m3 = rho[light];
	out.pair.dense_kg_m3 = rho[dense];
	out.pair.light_pa_s = cell_liquid_viscosity(table, part[light], kelvin);
	out.pair.dense_pa_s = cell_liquid_viscosity(table, part[dense], kelvin);
	out.pair.tension = tension_between(table, part[light], part[dense], kelvin);
	if (water < 2 && soap) { // (Stage 605) a soap in the water lowers it, to a tenth of a millinewton a metre at least (none: the knob M11)
		out.pair.film = emulsion::film_of(table, part[water], m3[water], kelvin);
		if (out.pair.film.any()) {
			out.pair.tension = std::max(out.pair.tension - emulsion::lowered(out.pair.film), emulsion::LEAST_TENSION);
		}
	}
	out.pair.field = field;
	out.light_m3 = m3[light];
	out.dense_m3 = m3[dense];
	out.kg = m3[0] * rho[0] + m3[1] * rho[1];
	out.light = std::move(part[light]);
	out.dense = std::move(part[dense]);
	return out.pair.known();
}

// a cell's liquid species alone
CellState liquids_alone(const SpeciesTable &table, const CellState &c) {
	CellState out;
	out.amount.assign(c.amount.size(), 0);
	for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (c.amount[s] > 0 && d.phase == Phase::Liquid && !d.wall) {
			out.amount[s] = c.amount[s];
		}
	}
	return out;
}

// (Stage 99) whether two cells' liquids, taken together, would stand as more than one: they meet at a boundary
bool apart(const SpeciesTable &table, const CellState &a, const CellState &b) {
	CellState both = liquids_alone(table, a);
	for (size_t s = b.amount.first(); s < b.amount.size(); s = b.amount.after(s)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (b.amount[s] > 0 && d.phase == Phase::Liquid && !d.wall) {
			both.amount[s] += b.amount[s];
		}
	}
	return two_liquids(table, both);
}

// A column's heights (Stage 51; the world's since Stage 94, world.hpp: the closure's heads read them too)
double height_of(const CellMeta &m, double volume) {
	return column_height(m, volume);
}

double area_at(const CellMeta &m, double height) {
	return column_area(m, height);
}

// (Stage 558, GAME_SPEC §6 "Its weight") The mean of `psi`, a quadratic of the height at most, over what a column holds
// from the volume `lo` to `hi` (of its share of the cross-section). A column's shape is straight from row to row: Gauss and
// Legendre's three points over each straight run are exact, so a layer and its halves weigh the same however it is cut (one
// rule over a round foot gave a split 1e-5 of the column's weight, paid from its liquid's heat: T2 fell).
template <typename Psi>
double mean_between(const CellMeta &m, double lo, double hi, double share, const Psi &psi) {
	constexpr double NODE = 0.774596669241483377; // sqrt(3/5)
	const auto over = [&](double from, double to) {
		const double mid = from + 0.5 * (to - from), half = 0.5 * (to - from);
		return (5.0 * psi(height_of(m, (mid - NODE * half) / share)) + 8.0 * psi(height_of(m, mid / share)) + 5.0 * psi(height_of(m, (mid + NODE * half) / share))) / 18.0;
	};
	const std::vector<double> &v = m.column_shape;
	if (v.size() < 3 || !(m.column_rise > 0.0) || !(hi > lo)) {
		return over(lo, hi);
	}
	double sum = 0.0, from = lo;
	const auto row = std::upper_bound(v.begin(), v.end(), lo / share);
	for (size_t k = std::max<size_t>(static_cast<size_t>(row - v.begin()), 1); k + 1 < v.size() && v[k] * share < hi; ++k) {
		const double under = v[k] - v[k - 1], next = v[k + 1] - v[k];
		if (std::fabs(next - under) > 1e-9 * under && v[k] * share > from) { // (as wide on: one run)
			sum += (v[k] * share - from) * over(from, v[k] * share);
			from = v[k] * share;
		}
	}
	return from > lo ? (sum + (hi - from) * over(from, hi)) / (hi - lo) : over(lo, hi);
}

// Each cell of a column, from the top (0) down: the heights over the floor of its liquid's bottom, middle (by
// volume) and top, stacked from the bottom up; and the cross-section across the interface under it
struct Levels {
	std::vector<double> bottom, middle, top, across;
	double thick(size_t i) const { return top[i] - bottom[i]; }
};

// (Stage 72) each cell's temperature from the simulation's kept thermal state, `kelvin(cell)`: T0 where it has none
template <typename Kelvin, typename Volume>
// (Stage 112) a column beside another holds `share` of the cross-section at every height: its heights are the whole's
// at its volume over its share, its cross-section its share of the whole's. (Stage 119) Each layer's volume by
// `volume(cell, kelvin)`: the simulation's, kept by the cell's revision (Simulation::column_m3)
Levels levels_of(const World &world, CellId top_cell, const std::vector<CellId> &cells, Kelvin kelvin, Volume volume, double share = 1.0) {
	const CellMeta &m = world.meta(top_cell);
	const size_t n = cells.size();
	Levels out{ std::vector<double>(n), std::vector<double>(n), std::vector<double>(n), std::vector<double>(n) };
	double below = 0.0;
	for (size_t k = n; k-- > 0;) {
		double v = volume(cells[k], kelvin(cells[k]));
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

bool liquids_apart(const SpeciesTable &table, const CellState &a, const CellState &b) {
	return apart(table, a, b);
}

// (Stage 444) how fast what a cell's liquid holds of a species diffuses in it, m^2/s: a dissolved one's own, a liquid's by
// Stokes and Einstein's (as liquids_cross's)
static double diffuses(const SpeciesTable &table, const CellState &c, SpeciesId s, double kelvin) {
	const SpeciesDef &def = table.species(s);
	if (def.phase == Phase::Aqueous) {
		return diffusion(table, s, kelvin);
	}
	if (def.phase == Phase::Liquid && def.molar_volume > 0.0) {
		constexpr double BOLTZMANN = 1.380649e-23, AVOGADRO = 6.02214076e23, PI = 3.14159265358979323846;
		const double eta = cell_liquid_viscosity(table, c, kelvin);
		return eta > 0.0 ? BOLTZMANN * kelvin / (6.0 * PI * eta * cbrt(3.0 * def.molar_volume / (4.0 * PI * AVOGADRO))) : 0.0;
	}
	return 0.0;
}

void Simulation::column_spans(const Column &column, std::vector<double> &bottom, std::vector<double> &top) {
	const Levels at = levels_of(world_, column.top, column.cells, [this](CellId c) { return column_kelvin(c); }, [this](CellId c, double t) { return column_m3(c, t); }, column.share);
	bottom = at.bottom;
	top = at.top;
}

double Simulation::column_m3(CellId cell, double kelvin) {
	const auto c = static_cast<size_t>(cell.index);
	if (volume_memo_.size() <= c) {
		volume_memo_.resize(static_cast<size_t>(world_.cell_count()));
	}
	VolumeMemo &m = volume_memo_[c];
	const uint64_t revision = world_.revision(cell);
	if (!m.set || m.revision != revision || m.kelvin != kelvin) {
		m.revision = revision;
		m.kelvin = kelvin;
		m.m3 = solution_m3(world_.species(), world_.snapshot_cell(cell), kelvin);
		m.set = true;
	}
	return m.m3;
}

// (Stage 532) the cross-section a film in the column lies over, m^2: where what it holds, solids too, comes to (a round
// bottom's floor is next to nothing)
double Simulation::column_breadth(const Column &col) const {
	double held = 0.0;
	for (const CellId c : col.cells) {
		const Thermal &t = kept_thermal(c);
		const Fill f = fill_of(world_.species(), world_.snapshot_cell(c), t.defined && t.temperature > 0.0 ? t.temperature : T0, &world_.open_meta());
		held += f.defined ? f.condensed : 0.0;
	}
	const CellMeta &top = world_.meta(col.top);
	return column_area(top, column_height(top, std::min(held, top.column_volume))) * col.share;
}

// (Stage 426, GAME_SPEC §6 Its weight) A cell's solids and liquids, kg: what its volume holds (never its gas, never a
// wall: as `volumes_of`)
namespace {

double condensed_kg(const SpeciesTable &table, const CellState &cell) {
	double kg = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		if (cell.amount[s] <= 0) {
			continue;
		}
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table.species(id);
		if (!def.wall && def.phase != Phase::Gas) {
			kg += static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(id)) * 1e-9;
		}
	}
	return kg;
}

} // namespace

double Simulation::column_potential(const Column &col, double &surface, double cooler) {
	const SpeciesTable &table = world_.species();
	const CellMeta &m = world_.meta(col.top);
	const size_t n = col.cells.size();
	const double share = col.share;
	std::vector<double> volume(n), kg(n);
	std::vector<std::vector<std::pair<double, double>>> solids(n); // (Stage 508) each solid's kg and m^3
	double whole = 0.0;
	for (size_t k = 0; k < n; ++k) {
		const double scale = k == 0 && share < 1.0 ? share : 1.0; // (a split vessel's top: its film over both sides)
		volume[k] = column_m3(col.cells[k], column_kelvin(col.cells[k]) - cooler) * scale;
		const CellState &c = world_.snapshot_cell(col.cells[k]);
		kg[k] = condensed_kg(table, c) * scale;
		for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (c.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && def.molar_volume > 0.0 && volume[k] > 0.0) {
				const double mol = static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM * scale;
				solids[k].emplace_back(mol * static_cast<double>(table.molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-9, mol * def.molar_volume);
				kg[k] -= solids[k].back().first;
			}
		}
		whole += volume[k];
	}
	if (surface < 0.0) {
		surface = height_of(m, whole / share);
	}
	// psi(h) = a0 h + w2 (H h - h^2 / 2), J/kg: the work the field does on a kilogram from h down to the floor
	const double a0 = m.field, w2 = m.field_gradient, top = surface;
	const auto psi = [&](double h) { return w2 != 0.0 ? a0 * h + w2 * (top * h - 0.5 * h * h) : a0 * h; };
	double energy = 0.0, below = 0.0;
	for (size_t k = n; k-- > 0;) {
		if (kg[k] > 0.0) {
			const double mean = mean_between(m, below, below + volume[k], share, psi); // (exact: Stage 558)
			energy += kg[k] * mean;
		}
		below += volume[k];
	}
	// (Stage 508, GAME_SPEC §6 Its weight) a solid in a liquid lifts as much of it as it takes the room of: m psi(h) and its
	// volume times the head over it, at h where it lies, its layer's foot or, lighter than its liquid, its layer's top
	double head = 0.0, over = psi(height_of(m, whole / share));
	for (size_t k = 0; k < n; ++k) {
		below -= volume[k];
		const double under = psi(height_of(m, std::max(below, 0.0) / share)), rho = volume[k] > 0.0 ? kg[k] / volume[k] : 0.0, foot = head + rho * (over - under);
		for (const auto &[mass, m3] : solids[k]) {
			energy += mass < rho * m3 ? mass * over + m3 * head : mass * under + m3 * foot;
		}
		head = foot;
		over = under;
	}
	return energy;
}

double Simulation::column_warmth(const Column &col) {
	double heat = 0.0, whole = 0.0;
	for (const CellId c : col.cells) {
		const Thermal &t = thermal(c);
		if (t.defined && t.heat_capacity > 0.0) {
			heat += t.heat_capacity * t.temperature;
			whole += t.heat_capacity;
		}
	}
	return whole > 0.0 ? heat / whole : 0.0;
}

// (Stage 900) a column's condensed mass lifted `raised` metres in its top's field (a mouth's inner, its floor over its
// outer's: the two weighed in one frame)
double Simulation::raised_potential(const Column &col, double raised) {
	const SpeciesTable &table = world_.species();
	double kg = 0.0;
	for (const CellId c : col.cells) {
		kg += condensed_kg(table, world_.snapshot_cell(c));
	}
	return world_.meta(col.top).field * raised * kg;
}

void Simulation::weigh_column(const Column &col, double before, double warmth, double surface, const std::vector<uint64_t> &revisions, double unweighed, double raised) {
	const CellId gravity = world_.gravity_cell();
	if (gravity.index < 0) {
		return;
	}
	const double own = column_potential(col, surface);
	double after = own;
	if (raised != 0.0) {
		after += raised_potential(col, raised); // (Stage 900)
	}
	const int64_t weight = std::llround((before - after - unweighed) / JOULE_PER_QUANTUM);
	if (weight == 0) {
		return;
	}
	// (Stage 316) a stirred column's rise is its stirrer's work: from the stirrers' reservoir to gravity's, its cells'
	// heat untouched (a solid lifted off its floor takes no entropy from the liquid: T2)
	const EdgeId stirs = weight < 0 && world_.meta(col.top).stirring > 0.0 ? world_.stirs_edge() : EdgeId{};
	if (stirs.index >= 0) {
		const Refusal paid = transfer(stirs, world_.stirs_cell(), {}, Energy{ -weight });
		CHEM_ASSERT(paid == Refusal::None, refusal_text(paid));
		Weighed row;
		row.top = col.top;
		row.before = before;
		row.after = after;
		row.unweighed = unweighed; // (Stage 1420: what the weight was rounded from, as below)
		row.weight = weight;
		row.cells.push_back(world_.stirs_cell());
		row.shares.push_back(weight);
		weighed_.push_back(std::move(row));
		return;
	}
	// shared by heat capacity among the cells its process changed (largest remainders, the first first on a tie);
	// none with one: its top's
	const size_t n = col.cells.size();
	std::vector<size_t> took;
	std::vector<double> capacity;
	double whole = 0.0;
	for (size_t i = 0; i < n; ++i) {
		if (world_.matter_revision(col.cells[i]) == revisions[i]) {
			continue;
		}
		const Thermal &t = thermal(col.cells[i]);
		if (t.defined && t.heat_capacity > 0.0) {
			took.push_back(i);
			capacity.push_back(t.heat_capacity);
			whole += t.heat_capacity;
		}
	}
	if (took.empty()) {
		took.push_back(0);
		capacity.push_back(1.0);
		whole = 1.0;
	}
	const int64_t size = weight < 0 ? -weight : weight;
	std::vector<int64_t> shares(took.size());
	std::vector<double> rest(took.size());
	int64_t given = 0;
	for (size_t j = 0; j < took.size(); ++j) {
		const double exact = static_cast<double>(size) * capacity[j] / whole;
		shares[j] = std::min<int64_t>(size, static_cast<int64_t>(exact));
		rest[j] = exact - static_cast<double>(shares[j]);
		given += shares[j];
	}
	while (given < size) {
		size_t best = 0;
		for (size_t j = 1; j < took.size(); ++j) {
			if (rest[j] > rest[best]) {
				best = j;
			}
		}
		++shares[best];
		rest[best] = -1.0;
		++given; // (the floors leave fewer over than cells: each takes one at most)
	}
	Weighed row;
	row.top = col.top;
	row.before = before;
	row.after = after;
	row.unweighed = unweighed;
	row.weight = weight;
	// (Stage 508) what its own warming lifted of it (Weighed::lift): its potential energy less what it would be had its
	// cells stayed as warm as they were; read only where a liquid's growth, under 1e-3 a kelvin, could matter to T2
	const double now = column_warmth(col), warmed = now - warmth;
	if (now > 0.0 && warmth > 0.0 && std::fabs(after * 1e-3 * warmed) > 1e-11 * now) {
		row.lift = (own - column_potential(col, surface, warmed)) / now;
	}
	for (size_t j = 0; j < took.size(); ++j) {
		if (shares[j] == 0) {
			continue;
		}
		const CellId cell = col.cells[took[j]];
		const EdgeId edge = world_.gravity_edge(cell);
		const Refusal weighed = edge.index >= 0 ? (weight > 0 ? transfer(edge, gravity, {}, Energy{ shares[j] }) : transfer(edge, cell, {}, Energy{ shares[j] }))
												: Refusal::UnknownEdge;
		CHEM_ASSERT(weighed == Refusal::None, refusal_text(weighed));
		row.cells.push_back(cell);
		row.shares.push_back(weight > 0 ? shares[j] : -shares[j]);
	}
	weighed_.push_back(std::move(row));
}

// (Stage 428, GAME_SPEC §6 "The head in a column") Each layer's head: what stands over it in its column's field, at its
// mean depth, over its area. At a height h in a layer of density rho, p(h) = the cells over it, each rho_j (psi(top_j) -
// psi(floor_j)), and rho (psi(top) - psi(h)); psi the field's work on a kilogram from h down to the floor (column_potential's,
// so a(depth) = a0 + w2 depth); its mean over the layer's volume exact for the column's shape (`mean_between`). None in a column whose Level is held ideal (V5), nor in a world with no temperatures.
void Simulation::weigh_heads() {
	if (!world_.thermal()) {
		return;
	}
	find_columns();
	for (const Column &col : columns_) {
		weigh_heads_of(col);
	}
}

void Simulation::weigh_heads_of(const Column &col) {
	const SpeciesTable &table = world_.species();
	const CellMeta &m = world_.meta(col.top);
	const size_t n = col.cells.size();
	if (n < 2 || m.frozen) {
		return;
	}
	const bool level = (m.ideal & ideal_bit(Ideal::Level)) != 0;
	const double share = col.share;
	std::vector<double> volume(n), kg(n);
	double whole = 0.0;
	for (size_t k = 0; k < n; ++k) {
		const double scale = k == 0 && share < 1.0 ? share : 1.0; // (a split vessel's top: its film over both sides)
		if (!level) {
			volume[k] = column_m3(col.cells[k], column_kelvin(col.cells[k])) * scale;
			kg[k] = condensed_kg(table, world_.snapshot_cell(col.cells[k])) * scale;
		}
		whole += volume[k];
	}
	const double top = level ? 0.0 : height_of(m, whole / share);
	const double a0 = m.field, w2 = m.field_gradient;
	const auto psi = [&](double h) { return w2 != 0.0 ? a0 * h + w2 * (top * h - 0.5 * h * h) : a0 * h; };
	std::vector<double> under(n, 0.0); // each cell's floor, as the volume under it
	for (size_t k = n - 1; k-- > 0;) {
		under[k] = under[k + 1] + volume[k + 1];
	}
	double above = 0.0; // Pa: the weight of the cells over this one
	for (size_t k = 0; k < n; ++k) {
		const double rho = volume[k] > 0.0 ? kg[k] / volume[k] : 0.0;
		const double lo = under[k], hi = lo + volume[k];
		const double at_top = psi(height_of(m, hi / share));
		if (k > 0) {
			double head = 0.0;
			if (!level) {
				head = std::max(above + rho * (at_top - mean_between(m, lo, hi, share, psi)), 0.0);
			}
			const Refusal set = world_.set_head(col.cells[k], head);
			CHEM_ASSERT(set == Refusal::None, refusal_text(set));
		}
		above += rho * (at_top - psi(height_of(m, lo / share)));
	}
}

// (Stage 1045, GAME_SPEC §7 "Reactions on an overlap") Two layers that met at a sharp step hold their dissolved reactants
// apart but for the front between them. Mixed, each layer reacted what had crossed into it through its whole depth; here
// at the overlap of the two species' profiles, read from the layers' amounts, the front's age and what it has reacted
void Simulation::read_fronts() {
	front_shares_.clear();
	const SpeciesTable &table = world_.species();
	if (!meets_known_) {
		meets_known_ = true;
		meets_.clear();
		for (size_t r = 0; r < reactions_.size(); ++r) {
			const Kinetics &k = reactions_[r].kinetics();
			const rates::Law *law = rates::law_of(k.law);
			if (law != nullptr && law->meets && k.order_count == 2 && k.orders[0].order == 1.0 && k.orders[1].order == 1.0 &&
					table.species(k.orders[0].species).phase == Phase::Aqueous && table.species(k.orders[1].species).phase == Phase::Aqueous) {
				meets_.push_back(static_cast<int32_t>(r));
			}
		}
	}
	if (meets_.empty() || world_.links(LinkKind::Column).empty()) {
		return;
	}
	find_columns();
	std::vector<int32_t> here;
	for (const Column &col : columns_) {
		if (world_.ideal(Ideal::Mixed, col.top)) {
			continue;
		}
		std::optional<Levels> at;
		for (size_t i = 0; i < col.up.size(); ++i) {
			const Edge &e = world_.edges()[static_cast<size_t>(col.up[i].index)];
			if (!(e.age > 0.0) || !(e.age < SETTLED)) {
				continue;
			}
			const CellId over = col.cells[i], under = col.cells[i + 1];
			const CellState &u = world_.snapshot_cell(over), &l = world_.snapshot_cell(under);
			const auto held = [&](SpeciesId s) { return u.amount[static_cast<size_t>(s.index)] > 0 || l.amount[static_cast<size_t>(s.index)] > 0; };
			here.clear();
			for (const int32_t r : meets_) {
				const Kinetics &k = reactions_[static_cast<size_t>(r)].kinetics();
				if (held(k.orders[0].species) && held(k.orders[1].species)) {
					here.push_back(r);
				}
			}
			for (const int32_t r : here) {
				const Reaction &reaction = reactions_[static_cast<size_t>(r)];
				const SpeciesId a = reaction.kinetics().orders[0].species, b = reaction.kinetics().orders[1].species;
				// two that share a species in one front go mixed, as before the stage (docs/TDD_1045: known wrong, a later stage's)
				if (std::any_of(here.begin(), here.end(), [&](int32_t other) {
						const Kinetics &k = reactions_[static_cast<size_t>(other)].kinetics();
						return other != r && (k.orders[0].species == a || k.orders[0].species == b || k.orders[1].species == a || k.orders[1].species == b);
					})) {
					continue;
				}
				if (!at) {
					at = levels_of(world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, [this](CellId c, double t) { return column_m3(c, t); }, col.share);
				}
				const double tu = column_kelvin(over), tl = column_kelvin(under), vu = solution_m3(table, u, tu), vl = solution_m3(table, l, tl);
				Overlap o{ .age = e.age, .reach = at->middle[i] - at->middle[i + 1], .upper = at->thick(i), .lower = at->thick(i + 1) };
				if (!(vu > 0.0) || !(vl > 0.0) || !(o.upper > 0.0) || !(o.lower > 0.0)) {
					continue;
				}
				o.d_a = diffusion(table, a, 0.5 * (tu + tl));
				o.d_b = diffusion(table, b, 0.5 * (tu + tl));
				o.nu_a = std::max(-reaction.nu(a), 0);
				o.nu_b = std::max(-reaction.nu(b), 0);
				const auto conc = [](const CellState &c, SpeciesId s, double v) { return static_cast<double>(c.amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM / v; };
				o.a_upper = conc(u, a, vu);
				o.a_lower = conc(l, a, vl);
				o.b_upper = conc(u, b, vu);
				o.b_lower = conc(l, b, vl);
				for (const FrontUse &use : e.front) {
					if (use.a == a && use.b == b) {
						o.reacted_upper = use.upper;
						o.reacted_lower = use.lower;
					}
				}
				const OverlapRead read = read_overlap(o);
				front_shares_.push_back(FrontShare{ over.index, r, col.up[i].index, true, read.upper, read.front_upper, vu / o.upper });
				front_shares_.push_back(FrontShare{ under.index, r, col.up[i].index, false, read.lower, read.front_lower, vl / o.lower });
			}
		}
	}
}

// a layer between two fronts: each takes its own part from the whole layer's rate
double Simulation::front_share(size_t cell, size_t reaction) const {
	double share = 1.0;
	for (const FrontShare &f : front_shares_) {
		if (static_cast<size_t>(f.cell) == cell && static_cast<size_t>(f.reaction) == reaction) {
			share += f.share - 1.0;
		}
	}
	return std::max(share, 0.0);
}

void Simulation::use_fronts(size_t cell, size_t reaction, int64_t extent) {
	const double share = front_share(cell, reaction);
	for (const FrontShare &f : front_shares_) {
		if (static_cast<size_t>(f.cell) != cell || static_cast<size_t>(f.reaction) != reaction || !(share > 0.0) || !(f.area > 0.0)) {
			continue;
		}
		const double used = static_cast<double>(extent) * MOL_PER_QUANTUM * std::min(f.share * f.in_front / share, 1.0) / f.area;
		const Kinetics &k = reactions_[reaction].kinetics();
		const Refusal r = world_.use_front(EdgeId{ f.edge }, FrontUse{ k.orders[0].species, k.orders[1].species, f.upper ? used : 0.0, f.upper ? 0.0 : used });
		CHEM_ASSERT(r == Refusal::None, refusal_text(r));
	}
}

double Simulation::layer_thickness(CellId layer) {
	find_columns();
	for (const Column &col : columns_) {
		for (size_t i = 0; i < col.cells.size(); ++i) {
			if (col.cells[i] == layer) {
				const Levels at = levels_of(world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, [this](CellId c, double t) { return column_m3(c, t); }, col.share);
				return at.thick(i);
			}
		}
	}
	return 0.0;
}

// (Stage 1041, GAME_SPEC §6 "Cells and profiles") A species is concentrated past DILUTE of its liquid's mass: its own weight
// orders the liquid it stands in, and its shape is its Galerkin's (`Profiles`), not Mason and Weaver's
constexpr double DILUTE = 0.01;
// a layer's table of a species' rest exponent: TABLE_STEPS + 1 rows over its concentration's share of its mean to TABLE_MOST
constexpr int TABLE_STEPS = 64;
constexpr double TABLE_MOST = 4.0, TABLE_LEAST = 1.0 / 64.0;
// the pressure a table's second column is read at, Pa over the room's (some 1,000 atm: a rotor's foot); between, straight
// (the exponent's 1 / (1 + P k) curved by under a thousandth of it there)
constexpr double PRESSED_PA = 1e8;

// what diffuses for a species of a layer: an ion with its salt (Nernst and Hartley's: its ions' D held together, the
// harmonic mean by their charges' share), a neutral solute or a liquid its own
// (the ions' together: every ion's, made once for a layer's loop over its species; -1 where none diffuses)
static double ions_drift(const SpeciesTable &table, const CellState &c, double kelvin) {
	double charge = 0.0, over = 0.0;
	for (size_t k = c.amount.first(); k < c.amount.size(); k = c.amount.after(k)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(k) });
		const double dk = d.phase == Phase::Aqueous && d.charge != 0 && c.amount[k] > 0 ? diffusion(table, SpeciesId{ static_cast<int32_t>(k) }, kelvin) : 0.0;
		if (dk > 0.0) {
			const double z = std::fabs(static_cast<double>(d.charge)) * static_cast<double>(c.amount[k]);
			charge += z;
			over += z / dk;
		}
	}
	return over > 0.0 ? charge / over : -1.0;
}
static double drifts(const SpeciesTable &table, const CellState &c, SpeciesId s, double kelvin, double *ions = nullptr) {
	const SpeciesDef &def = table.species(s);
	if (def.phase != Phase::Aqueous || def.charge == 0) {
		return diffuses(table, c, s, kelvin);
	}
	double together = 0.0;
	if (ions == nullptr) {
		together = ions_drift(table, c, kelvin);
	} else {
		if (std::isnan(*ions)) {
			*ions = ions_drift(table, c, kelvin);
		}
		together = *ions;
	}
	return together > 0.0 ? together : diffuses(table, c, s, kelvin);
}

// the liquid a layer holds most of, by its quanta: its solvent (-1: none)
static int32_t solvent_of(const SpeciesTable &table, const CellState &c) {
	int32_t out = -1;
	int64_t most = 0;
	for (size_t k = c.amount.first(); k < c.amount.size(); k = c.amount.after(k)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(k) });
		if (!d.wall && d.phase == Phase::Liquid && c.amount[k] > most) {
			most = c.amount[k];
			out = static_cast<int32_t>(k);
		}
	}
	return out;
}

// whether a species of a layer stands by a profile of its own: dissolved, or a liquid not its solvent
static bool profiled(const SpeciesTable &table, const CellState &c, size_t k, int32_t solvent) {
	const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(k) });
	return c.amount[k] > 0 && !d.wall && (d.phase == Phase::Aqueous || d.phase == Phase::Liquid) && static_cast<int32_t>(k) != solvent;
}

// the solvent's amount that makes x's liquid fill `whole` m^3, x's others as they are: three rounds of Newton on its
// partial volume (a concentrated salt's own, risen with it, makes it other than its mean share's)
static void fill_room(const SpeciesTable &table, CellState &x, int32_t solvent, double whole, double kelvin) {
	if (solvent < 0 || !(whole > 0.0)) {
		return;
	}
	const auto w = static_cast<size_t>(solvent);
	for (int round = 0; round < 3; ++round) {
		const double v = partial_molar_volume(table, x, SpeciesId{ solvent }, kelvin) * MOL_PER_QUANTUM;
		if (!(v > 0.0)) {
			return;
		}
		const double q = static_cast<double>(x.amount[w]) + (whole - cell_liquid_volume(table, x, kelvin, true)) / v;
		const int64_t next = q > 0.0 ? static_cast<int64_t>(q + 0.5) : 0;
		if (next == x.amount[w]) {
			return; // (come to it: a round more would make it again)
		}
		x.amount[w] = next;
	}
}

bool Simulation::concentrated(const CellState &c, int32_t species) const {
	const SpeciesTable &table = world_.species();
	double all = 0.0, own = 0.0;
	for (size_t k = c.amount.first(); k < c.amount.size(); k = c.amount.after(k)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(k) });
		if (c.amount[k] > 0 && !d.wall && (d.phase == Phase::Aqueous || d.phase == Phase::Liquid)) {
			const double kg = static_cast<double>(c.amount[k]) * static_cast<double>(table.molar_mass_ug(SpeciesId{ static_cast<int32_t>(k) }));
			all += kg;
			own += static_cast<int32_t>(k) == species ? kg : 0.0;
		}
	}
	return all > 0.0 && own >= DILUTE * all;
}

bool Simulation::placed(CellId layer, Placed &out) {
	find_columns();
	// (Stage 1041) kept while its column's cells and the columns stand: each read of a profile asks it
	const auto li = static_cast<size_t>(layer.index);
	if (placed_memo_.size() <= li) {
		placed_memo_.resize(static_cast<size_t>(world_.cell_count()));
	}
	PlacedMemo &memo = placed_memo_[li];
	if (memo.set && memo.columns == columns_version_ && memo.in_step == in_step_) { // (its temperatures read the step's own in it)
		bool same = memo.col == nullptr;
		if (!same) {
			same = memo.revisions.size() == memo.col->cells.size() + 1 && memo.revisions.back() == world_.revision(memo.col->top);
			for (size_t q = 0; same && q < memo.col->cells.size(); ++q) {
				same = memo.revisions[q] == world_.revision(memo.col->cells[q]);
			}
		}
		if (same) {
			out = memo.at;
			return memo.col != nullptr;
		}
	}
	memo = PlacedMemo{};
	memo.set = true;
	memo.columns = columns_version_;
	memo.in_step = in_step_;
	for (const Column &col : columns_) {
		for (size_t i = 0; i < col.cells.size(); ++i) {
			if (col.cells[i] != layer) {
				continue;
			}
			memo.col = &col;
			for (const CellId x : col.cells) {
				memo.revisions.push_back(world_.revision(x));
			}
			memo.revisions.push_back(world_.revision(col.top));
			const Levels at = levels_of(world_, col.top, col.cells, [this](CellId x) { return column_kelvin(x); }, [this](CellId x, double t) { return column_m3(x, t); }, col.share);
			out = Placed{ &col, i, at.thick(i), at.top[0] - at.middle[i], at.top[0] - at.top[i], 0.0 };
			const CellMeta &m = world_.meta(col.top);
			const double over = area_at(m, at.top[i]), under = area_at(m, at.bottom[i]);
			out.widening = out.h > 0.0 && over > 0.0 && under > 0.0 ? log(under / over) / out.h : 0.0;
			out.top_height = at.top[i];
			memo.at = out;
			return true;
		}
	}
	return false;
}

Simulation::Table Simulation::table_of(const CellState &cell, double kelvin, int32_t species) {
	const double below = std::floor(kelvin), f = kelvin - below;
	const Table &lo = table_at(cell, static_cast<int64_t>(below), species);
	if (f == 0.0) {
		return lo;
	}
	Table out = lo; // (the next may clear the store: its rows held by their pointer)
	const Table &hi = table_at(cell, static_cast<int64_t>(below) + 1, species);
	out.hi = hi.rows;
	out.hi_slot = hi.slot;
	out.f = f;
	return out;
}

void Simulation::Table::row(const SpeciesTable &table, size_t j, double &bare, double &pressed) const {
	const auto made = [&table, j](TableRows &r) {
		if (j < r.made.size() && r.made[j] == 0) {
			r.make(table, j);
			r.made[j] = 1;
		}
	};
	made(*rows);
	bare = rows->sigma[slot][j];
	pressed = rows->pressed[slot][j];
	if (hi) { // (straight between the kelvins either side, as each was read)
		made(*hi);
		bare += f * (hi->sigma[hi_slot][j] - bare);
		pressed += f * (hi->pressed[hi_slot][j] - pressed);
	}
}

namespace {
// (Stage 1041) a cell's amounts to three figures, what is under a part in 1e5 of it all left out but those `kept`, and
// `more` places after them: what a memo of a slow function of its composition is keyed on
template <typename Kept> std::vector<int64_t> composition_key(const CellState &cell, Kept kept, size_t more) {
	const size_t n = cell.amount.size();
	std::vector<int64_t> key(n + more, 0);
	double all = 0.0;
	for (size_t k = cell.amount.first(); k < n; k = cell.amount.after(k)) {
		all += static_cast<double>(std::max<int64_t>(cell.amount[k], 0));
	}
	for (size_t k = cell.amount.first(); k < n; k = cell.amount.after(k)) {
		int64_t q = cell.amount[k], unit = 1;
		if (static_cast<double>(q) < 1e-5 * all && !kept(k)) {
			continue;
		}
		while (q / unit >= 1000) {
			unit *= 10;
		}
		key[k] = (q + unit / 2) / unit * unit;
	}
	return key;
}
} // namespace

const Simulation::Table &Simulation::table_at(const CellState &cell, int64_t kelvin, int32_t species) {
	// its amounts to three figures, what is under a part in 1e5 of it all left out (a trace no species' exponent reads; a
	// growing one made it again each step), at a whole kelvin: the table is of these alone (its exponents to a part in a
	// thousand, a tenth of the bound's hundredth)
	const size_t n = cell.amount.size();
	std::vector<int64_t> key = composition_key(cell, [species](size_t k) { return static_cast<int32_t>(k) == species; }, 2);
	key[n] = kelvin;
	key[n + 1] = species;
	const auto found = tables_.find(key);
	if (found != tables_.end()) {
		return found->second;
	}
	if (tables_.size() >= 256) {
		tables_.clear(); // (each made again as it was: of its key alone)
	}
	const SpeciesTable &table = world_.species();
	const double t = static_cast<double>(key[n]);
	const SpeciesDef &own = table.species(SpeciesId{ species });
	const bool ion = own.phase == Phase::Aqueous && own.charge != 0;
	// (each row the liquid where the species stands at f of its mean: it, or its salt's ions, f times; the solvent what fills
	// the same room)
	CellState rounded = cell;
	for (size_t k = 0; k < n; ++k) {
		if (key[k] > 0 || rounded.amount[k] != 0) {
			rounded.amount[k] = key[k];
		}
	}
	const int32_t solvent = solvent_of(table, rounded);
	const double whole = cell_liquid_volume(table, rounded, t, true);
	// (an ion's, its salt's ions' together, so each of them whose key is this one's but for its name has its table of the
	// same rows)
	std::vector<size_t> also{ static_cast<size_t>(species) };
	for (size_t k = cell.amount.first(); ion && k < n; k = cell.amount.after(k)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(k) });
		if (static_cast<int32_t>(k) == species || cell.amount[k] <= 0 || d.phase != Phase::Aqueous || d.charge == 0) {
			continue;
		}
		std::vector<int64_t> theirs = composition_key(cell, [k](size_t q) { return q == k; }, 2);
		theirs[n] = kelvin;
		theirs[n + 1] = species;
		if (theirs == key) {
			also.push_back(k);
		}
	}
	// (each row as it is first read: of the key's own state alone, so the same numbers whenever it is made)
	auto rows = std::make_shared<TableRows>();
	rows->sigma.assign(also.size(), std::vector<double>(TABLE_STEPS + 1, 0.0));
	rows->pressed.assign(also.size(), std::vector<double>(TABLE_STEPS + 1, 0.0));
	rows->made.assign(TABLE_STEPS + 1, 0);
	rows->rounded = std::move(rounded);
	rows->key = key;
	rows->solvent = solvent;
	rows->species = species;
	rows->whole = whole;
	rows->t = t;
	rows->ion = ion;
	rows->also = also;
	for (size_t a = 1; a < also.size(); ++a) {
		std::vector<int64_t> theirs = key;
		theirs[n + 1] = static_cast<int64_t>(also[a]);
		tables_.emplace(std::move(theirs), Table{ rows, a, nullptr, 0, 0.0 });
	}
	return tables_.emplace(std::move(key), Table{ rows, 0, nullptr, 0, 0.0 }).first->second;
}

// (Stage 1287) row j of a table: the liquid where its species stands at f of its mean, it or its salt's ions f times, the
// solvent what fills the same room; of its key alone, whenever it is made
void Simulation::TableRows::make(const SpeciesTable &table, size_t j) {
	const size_t n = rounded.amount.size();
	const double f = TABLE_LEAST + (TABLE_MOST - TABLE_LEAST) * static_cast<double>(j) / TABLE_STEPS;
	CellState c = rounded;
	for (size_t k = 0; k < n; ++k) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(k) });
		const bool scaled = ion ? (d.phase == Phase::Aqueous && d.charge != 0) : static_cast<int32_t>(k) == species;
		if (scaled && key[k] > 0) {
			c.amount[k] = static_cast<int64_t>(static_cast<double>(key[k]) * f);
		}
	}
	fill_room(table, c, solvent, whole, t);
	const double v = solution_m3(table, c, t);
	// (its own slope alone read: the others' are not asked of the table. Its slope at no pressure and its rise per pascal
	// read once: at the room's and at PRESSED_PA's, each judged as rest_exponents judges it)
	std::vector<char> own_slope(n, 0);
	own_slope[static_cast<size_t>(species)] = 1;
	std::vector<double> slope, per_pa;
	const std::vector<double> ideal = rest_exponents(table, c, t, v, 1.0, 0.0, &slope, &own_slope, nullptr, &per_pa);
	const auto over = [&](size_t k, double pa) {
		const double joined = k < slope.size() && k < per_pa.size() ? slope[k] + pa * per_pa[k] : 1.0;
		return joined > 0.05 && joined < 20.0 ? ideal[k] / joined : ideal[k];
	};
	for (size_t a = 0; a < also.size(); ++a) {
		sigma[a][j] = over(also[a], 0.0);
		pressed[a][j] = over(also[a], PRESSED_PA);
	}
}

sediment::Sigma Simulation::sigma_of(const Placed &at, const CellState &cell, double kelvin, int32_t species, double a0, double w2, double own, bool *depth_alone) {
	const CellMeta &top = world_.meta(at.column->top);
	// (Stage 1041) a dilute species' exponent is its molar buoyancy times the field over RT: no concentration of its own moves
	// it, and its partial volume's rise with its own concentration, what the pressure reads, is nought; the field's own,
	// from the one it was read in (the table's 130 activities, made again as the temperature moved, were a rotor's cost)
	const double read_in = field_at(top, at.depth);
	if (own != 0.0 && read_in > 0.0 && !concentrated(cell, species)) {
		const double per = own / read_in, from = at.top_depth;
		if (depth_alone != nullptr) {
			*depth_alone = true;
		}
		return [per, a0, w2, from](double down, double) { return per * (a0 + w2 * (from + down)); };
	}
	// the pressure over the layer's top: its head (at its middle, Stage 428) less its own weight down to its middle, in the
	// field now; another field's by the ratio of its weight there
	const SpeciesTable &table = world_.species();
	double rho = 0.0;
	if (!liquid_density(table, cell, kelvin, rho)) {
		rho = 0.0;
	}
	const auto psi = [](double f0, double g, double d) { return f0 * d + 0.5 * g * d * d; };
	const double now = psi(top.field, top.field_gradient, at.top_depth), then = psi(a0, w2, at.top_depth);
	double above = std::max(world_.meta(at.column->cells[at.index]).head - rho * (psi(top.field, top.field_gradient, at.depth) - now), 0.0);
	above = now > 0.0 ? above * then / now : 0.0;
	const Table t = table_of(cell, kelvin, species);
	// (its rest exponent at p of its mean, in a field a0 + w2 depth, from the layer's top's depth: at the pressure there,
	// `above` Pa over its top and its liquid's weight rho down to it)
	return [&table, t, a0, w2, from = at.top_depth, above, rho](double down, double p) {
		const double x = std::clamp((p - TABLE_LEAST) / (TABLE_MOST - TABLE_LEAST) * TABLE_STEPS, 0.0, TABLE_STEPS - 1e-9);
		const auto j = static_cast<size_t>(x);
		const double f = x - static_cast<double>(j), share = (above + rho * down * (a0 + w2 * (from + 0.5 * down))) / PRESSED_PA;
		double s0 = 0.0, p0 = 0.0, s1 = 0.0, p1 = 0.0;
		t.row(table, j, s0, p0);
		t.row(table, j + 1, s1, p1);
		const double bare = s0 + f * (s1 - s0), held = p0 + f * (p1 - p0);
		return (bare + share * (held - bare)) * (a0 + w2 * (from + down));
	};
}

std::vector<double> Simulation::exponents_of(CellId layer, const Placed &at, const CellState &c, double kelvin, double volume, double field, double reach, double head,
		std::vector<double> *factor, bool *flat) {
	const SpeciesTable &table = world_.species();
	std::vector<char> slopes(c.amount.size(), 0);
	// (the ideal ones, slopes of one: each its molar buoyancy over RT, the ions' held correction with them, times the field,
	// which no head moves; kept in a field of one while the layer, its temperature and room stand, the step's profiles
	// and the screen's shapes, in the field now and the one it held, asking them in turn)
	const bool own = &c == &world_.snapshot_cell(layer);
	Ideals &kept = ideals_[layer.index];
	if (!(own && kept.set && kept.amount == c.amount && kept.kelvin == kelvin && kept.volume == volume)) {
		DriftTerms read;
		std::vector<double> made = rest_exponents(table, c, kelvin, volume, 1.0, 0.0, nullptr, &slopes, &read);
		if (!own) {
			kept = Ideals{};
			kept.ideal = std::move(made);
		} else {
			kept = Ideals{ true, world_.revision(layer), kelvin, volume, 1.0, 0.0, std::move(made), std::move(read), true, c.amount };
		}
	}
	std::vector<double> ideal(kept.ideal.size(), 0.0);
	for (size_t k = 0; k < ideal.size() && field > 0.0; ++k) {
		ideal[k] = kept.ideal[k] * field;
	}
	// a rest's most from its mean is sigma h / 2, over the slope d ln a / d ln c, which rest_exponents takes within 1/20 and
	// 20: under a tenth of the bound at the steepest, it is flat within the bound, and under a hundredth (the least a
	// varying column's modes keep) wherever the slope is past 1/2, as in every solution of the lab's (sucrose 1.1, caesium
	// chloride at 1.7 g/mL 0.66, haemoglobin 1.0006)
	const double scale = field > 0.0 ? std::max(reach, field) / field : 0.0;
	bool any = false;
	for (size_t k = c.amount.first(); k < c.amount.size(); k = c.amount.after(k)) {
		const bool shows = std::fabs(ideal[k]) * scale * at.h / 2.0 * 20.0 >= 0.1 * sediment::BOUND;
		const bool keeps = profiles_.find({ layer.index, static_cast<int32_t>(k) }) != profiles_.end();
		slopes[k] = shows || keeps ? 1 : 0;
		any = any || slopes[k] != 0;
	}
	if (flat != nullptr) {
		*flat = !any;
	}
	if (!any) {
		if (factor != nullptr) {
			factor->assign(c.amount.size(), 1.0);
		}
		return ideal;
	}
	// the slopes, d ln a / d ln c: a slow function of the composition and its temperature, kept by these to three figures
	// and a tenth of a kelvin (each a part in a thousand of the slope), and of the species read; each in two parts, at
	// no pressure and its rise per pascal, joined at the head over it (the potential straight in its pressure)
	const size_t n = c.amount.size();
	std::vector<int64_t> key = composition_key(c, [&slopes](size_t k) { return slopes[k] != 0; }, 1);
	key[n] = static_cast<int64_t>(std::lround(kelvin * 10.0));
	for (size_t k = c.amount.first(); k < n; k = c.amount.after(k)) {
		if (slopes[k] != 0) {
			key.push_back(static_cast<int64_t>(k)); // (the species read, by name)
		}
	}
	auto found = factors_.find(key);
	if (found == factors_.end()) {
		if (factors_.size() >= 256) {
			factors_.clear(); // (each made again as it was: of its key alone)
		}
		// (read at the key's own state: what it holds is of the key alone, whichever cell made it)
		CellState at_key = c;
		for (size_t k = c.amount.first(); k < n; k = c.amount.after(k)) {
			at_key.amount[k] = key[k];
		}
		std::vector<double> made, per_pa;
		const double t_key = static_cast<double>(key[n]) / 10.0;
		const double v_key = solution_m3(table, at_key, t_key);
		rest_exponents(table, at_key, t_key, v_key, 1.0, 0.0, &made, &slopes, nullptr, &per_pa);
		found = factors_.emplace(std::move(key), std::make_pair(std::move(made), std::move(per_pa))).first;
	}
	std::vector<double> out = ideal, slope(n, 1.0);
	const auto &[bare, per_pa] = found->second;
	for (size_t k = 0; k < n && k < bare.size() && k < per_pa.size(); ++k) {
		const double joined = bare[k] + head * per_pa[k];
		if (joined > 0.05 && joined < 20.0) { // (a factor no solution has: the activity's read failed; left as it was)
			slope[k] = joined;
			out[k] /= joined;
		}
	}
	if (factor != nullptr) {
		*factor = std::move(slope);
	}
	return out;
}

Simulation::LayerReads::LayerReads(const World &w, CellId at, CellId top) : set(true), own(w.snapshot_cell(at)), own_meta(w.meta(at)) {
	if (top != at) {
		top_state = w.snapshot_cell(top);
		top_meta = w.meta(top);
	}
	own_meta.brim = top_meta.brim = 0.0;
}

bool Simulation::LayerReads::same(const World &w, CellId at, CellId top) const {
	const auto meta_same = [](const CellMeta &kept, const CellMeta &now) {
		if (now.brim == kept.brim) {
			return now == kept;
		}
		CellMeta was = kept;
		was.brim = now.brim;
		return now == was;
	};
	if (!set || !(w.snapshot_cell(at) == own) || !meta_same(own_meta, w.meta(at))) {
		return false;
	}
	return top == at || (w.snapshot_cell(top) == top_state && meta_same(top_meta, w.meta(top)));
}

Simulation::Shapes *Simulation::shapes_of(CellId layer) {
	Placed at;
	if (!placed(layer, at)) {
		return nullptr;
	}
	const CellId top_id = at.column->top;
	const CellMeta &top = world_.meta(top_id);
	auto &memo = shapes_[layer.index];
	if (memo.ticks == world_.ticks() && memo.field == top.field && memo.gradient == top.field_gradient && memo.h == at.h &&
			((memo.revision == world_.revision(layer) && memo.top_revision == world_.revision(top_id)) || memo.reads.same(world_, layer, top_id))) {
		memo.revision = world_.revision(layer);
		memo.top_revision = world_.revision(top_id);
		return &memo;
	}
	Shapes out;
	out.ticks = world_.ticks();
	out.revision = world_.revision(layer);
	out.top_revision = world_.revision(top_id);
	out.reads = LayerReads(world_, layer, top_id);
	out.field = top.field;
	out.gradient = top.field_gradient;
	out.h = at.h;
	const SpeciesTable &table = world_.species();
	if (world_.ideal(Ideal::Sedimentation, top_id) || world_.ideal(Ideal::Mixed, top_id) || !(at.h > 0.0)) {
		memo = std::move(out);
		return &memo;
	}
	const CellState &c = world_.snapshot_cell(layer);
	const double kelvin = column_kelvin(layer) > 0.0 ? column_kelvin(layer) : T0, volume = solution_m3(table, c, kelvin);
	if (!(volume > 0.0)) {
		memo = std::move(out);
		return &memo;
	}
	const double h = at.h;
	const double head = world_.meta(layer).head; // (its pressure's flattening, Stage 428's head at its middle)
	std::vector<double> factor; // (each species' d ln a / d ln c: its diffusion's, as its rest's)
	const bool held_on = top.held_field > 0.0 && top.held_ticks >= top.mixed_ticks;
	const double floor_depth = at.top_depth + h, reach = std::max(field_at(top, floor_depth), held_on ? top.held_field + top.held_gradient * floor_depth : 0.0);
	// (every species it profiles carried by its modes: its shape is theirs, no exponent read; and it is not flat, which a
	// species' keeping modes rules out)
	bool moded_all = false;
	{
		const int32_t solvent = solvent_of(table, c);
		for (size_t k = c.amount.first(); k < c.amount.size(); k = c.amount.after(k)) {
			if (!profiled(table, c, k, solvent)) {
				continue;
			}
			const auto m = profiles_.find({ layer.index, static_cast<int32_t>(k) });
			moded_all = m != profiles_.end() && !m->second.shape.a.empty();
			if (!moded_all) {
				break;
			}
		}
	}
	bool flat = false;
	const std::vector<double> sigma = moded_all ? std::vector<double>{} : exponents_of(layer, at, c, kelvin, volume, field_at(top, at.depth), reach, head, &factor, &flat);
	if (flat) { // (Stage 1041: within a hundredth of the bound of its mean, every species: no shape, N nought)
		memo = std::move(out);
		return &memo;
	}
	const std::vector<double> held = held_on && !moded_all ? exponents_of(layer, at, c, kelvin, volume, top.held_field + top.held_gradient * at.depth, reach, head, nullptr, nullptr) : std::vector<double>{};
	DriftTerms terms;
	if (const auto kept = ideals_.find(layer.index); kept != ideals_.end() && kept->second.set && kept->second.has_terms && kept->second.amount == c.amount && kept->second.kelvin == kelvin
			&& kept->second.volume == volume) {
		terms = kept->second.terms; // (what its exponents read, the same layer at the same key)
	} else {
		drift_terms(table, c, kelvin, volume, terms);
	}
	out.solvent = solvent_of(table, c);
	double ions_d = NAN; // (its ions' drift, made as the first asks)
	for (size_t k = c.amount.first(); k < c.amount.size(); k = c.amount.after(k)) {
		if (!profiled(table, c, k, out.solvent)) {
			continue;
		}
		const auto s = static_cast<int32_t>(k);
		out.filled[s] = static_cast<double>(c.amount[k]) * MOL_PER_QUANTUM * terms.partial[k] / volume;
		const auto modes = profiles_.find({ layer.index, s });
		if (modes != profiles_.end()) {
			// (concentrated) its Galerkin's, or at rest the equilibrium ODE's in the field it rests in
			const Modes &m = modes->second;
			if (m.shape.a.empty()) {
				bool alone = false;
				const sediment::Sigma by = sigma_of(at, c, kelvin, s, top.field, top.field_gradient, sigma[k], &alone);
				const auto rest = std::make_shared<sediment::Rest>(sediment::equilibrium(h, by, alone));
				out.of[s] = [rest, h](double z) { return rest->at(h - z); };
			} else {
				const sediment::Galerkin g = m.shape;
				most_modes_ = std::max(most_modes_, static_cast<int>(g.a.size()));
				out.of[s] = [g, h](double z) { return g.at((h - z) * g.h / h); };
				out.moded[s] = { g, 1.0 };
			}
			continue;
		}
		const double d = drifts(table, c, SpeciesId{ s }, kelvin, &ions_d) * factor[k];
		// (dilute) this epoch's from uniform, aged from its field's last move or its mixing, whichever is later; and what the
		// field before left, where it is held, relaxing in this one (Mason and Weaver's equation is linear)
		double age = ticks_seconds(world_.ticks() - std::max(top.mixed_ticks, top.field_since));
		// (a rotor's: its field's rise with depth and its section's widening; and a field that rose from one held while its
		// profile was young, as a rotor comes up to speed, carried on: that epoch's drift counted in this one's time)
		const bool rotor = top.field_gradient != 0.0;
		// (Stage 1041) the series' middle is its height's, not its volume's (at.depth): in a sector one cell's volume's
		// middle stands a quarter of a millimetre under it, and the front left its meniscus 0.4 % fast; its exponent with it
		// (a dilute species' is its field's)
		const double a_mid = field_at(top, at.top_depth + 0.5 * h), a_volume = field_at(top, at.depth);
		const double to_mid = a_volume > 0.0 && a_mid > 0.0 ? a_mid / a_volume : 1.0;
		const bool rose = held_on && rotor && held[k] * sigma[k] > 0.0 && std::fabs(held[k]) <= std::fabs(sigma[k]) && d * top.held_age / (h * h) < sediment::EARLY;
		if (rose) {
			age += top.held_age * held[k] / sigma[k];
		}
		const sediment::Series now = rotor && a_mid > 0.0 ? sediment::series(sigma[k] * to_mid, d, h, age, top.field_gradient / a_mid, at.widening) : sediment::series(sigma[k], d, h, age);
		most_modes_ = std::max(most_modes_, now.modes);
		std::optional<sediment::Relaxing> left;
		if (held_on && d > 0.0 && !rose) {
			const double held_volume = top.held_field + top.held_gradient * at.depth, held_mid = top.held_field + top.held_gradient * (at.top_depth + 0.5 * h);
			const double held_to_mid = held_volume > 0.0 && held_mid > 0.0 ? held_mid / held_volume : 1.0;
			const sediment::Series was = top.held_gradient != 0.0 && held_mid > 0.0 ? sediment::series(held[k] * held_to_mid, d, h, top.held_age, top.held_gradient / held_mid, at.widening)
																					   : sediment::series(held[k], d, h, top.held_age);
			const double t = ticks_seconds(world_.ticks() - top.held_ticks);
			if (std::fabs(sigma[k] * h) < 0.1 && std::fabs(held[k] * h) > sediment::STEEP && was.early) {
				left = sediment::let_go(was, sigma[k], t); // (a young steep one let go: its closed form)
				most_modes_ = std::max(most_modes_, static_cast<int>(left->b.size()));
			} else if (std::fabs(sigma[k] * h) < 0.1 && std::fabs(held[k] * h) > sediment::STEEP && !was.early && was.modes == 0 && d * t / (h * h) < sediment::IMAGE_UNTIL) {
				left = sediment::image(held[k], d, h, t); // (a steep rest let go: the floor's image)
			} else {
				left = sediment::relax([was](double z) { return was.at(z); }, held[k], sigma[k], d, h, t);
				most_modes_ = std::max(most_modes_, static_cast<int>(left->b.size()));
			}
		}
		out.of[s] = [now, left](double z) {
			const double p = now.at(z) + (left ? left->at(z) : 0.0);
			return p > 0.0 ? p : 0.0;
		};
	}
	// (Stage 1041) in a section that varies, each profile over its own mean by volume: what the layer holds is its mean
	// concentration over its volume, so a reader by height (a draw, a density, a band) holds its amount
	const double a_mid = area_at(top, at.top_height - 0.5 * at.h);
	bool varies = false;
	for (int q = 0; q <= 8 && a_mid > 0.0 && !varies; ++q) {
		varies = std::fabs(area_at(top, at.top_height - at.h * q / 8.0) / a_mid - 1.0) > sediment::BOUND;
	}
	if (varies) {
		// (the modes' and their rest's alone: the closed forms hold their amount by their own make, a steep one in a pile
		// at its foot no rule of a few parts reads; Gauss and Legendre's eight points on sixteen panels, a rest's steepest,
		// sigma h 60, within a part in 1e6)
		constexpr int PANELS = 16;
		std::array<double, PANELS * sediment::PARTS> area{}, height{};
		double whole = 0.0;
		for (int p = 0; p < PANELS; ++p) {
			for (int q = 0; q < sediment::PARTS; ++q) {
				const auto i = static_cast<size_t>(p * sediment::PARTS + q);
				height[i] = (p + 0.5 + 0.5 * sediment::GAUSS_X[static_cast<size_t>(q)]) * at.h / PANELS;
				area[i] = sediment::GAUSS_W[static_cast<size_t>(q)] * area_at(top, at.top_height - at.h + height[i]);
				whole += area[i];
			}
		}
		// (a moded one's by its own weak form's points and the section under them, the step's where its height is the
		// layer's: what its series holds, its modes by their integrals, which its step kept. Its depth is the layer's
		// stretched to its own height, as its shape reads it: a tube out of its rotor stands its liquid otherwise)
		const double top_at = std::round(at.top_height * 1e7) / 1e7;
		std::map<double, std::vector<double>> areas_at;
		for (auto &entry : out.of) {
			if (profiles_.find({ layer.index, entry.first }) == profiles_.end()) {
				continue;
			}
			std::function<double(double)> &f = entry.second;
			double by_volume = 0.0;
			const auto moded = out.moded.find(entry.first);
			if (moded != out.moded.end()) {
				const sediment::Galerkin &g = moded->second.first;
				auto read = areas_at.find(g.h);
				if (read == areas_at.end()) {
					const double stretch = g.h > 0.0 ? at.h / g.h : 1.0;
					const sediment::Section section = stretch == 1.0 ? sediment::Section([&top, top_at](double down) { return area_at(top, top_at - down); })
																	 : sediment::Section([&top, top_at, stretch](double down) { return area_at(top, top_at - down * stretch); });
					read = areas_at.emplace(g.h, sediment::weak_areas(g.h, section)).first;
				}
				double series_whole = 0.0;
				const double series = sediment::galerkin_held(g, read->second, series_whole);
				if (series > 0.0 && series_whole > 0.0) {
					const double by = series_whole / series;
					f = [k = std::move(f), by](double z) { return k(z) * by; };
					moded->second.second = by;
				}
				continue;
			}
			for (size_t i = 0; i < area.size(); ++i) {
				by_volume += area[i] * f(height[i]);
			}
			if (by_volume > 0.0 && whole > 0.0) {
				const double by = whole / by_volume;
				f = [g = std::move(f), by](double z) { return g(z) * by; };
				if (moded != out.moded.end()) {
					moded->second.second = by;
				}
			}
		}
	}
	memo = std::move(out);
	return &memo;
}

double Simulation::profile(CellId layer, SpeciesId s, double height) {
	const CellState &c = world_.snapshot_cell(layer);
	const size_t k = static_cast<size_t>(s.index);
	if (k >= c.amount.size() || c.amount[k] <= 0) {
		return 1.0;
	}
	Shapes *shapes = shapes_of(layer);
	if (shapes == nullptr) {
		return 1.0;
	}
	const auto own = shapes->of.find(s.index);
	if (own != shapes->of.end()) {
		return own->second(height);
	}
	if (s.index != shapes->solvent || shapes->of.empty()) {
		return 1.0;
	}
	if (const auto was = shapes->solvent_at.find(height); was != shapes->solvent_at.end()) {
		return was->second; // (read at this height since its shapes were made)
	}
	const double made = solvent_profile(layer, shapes, c, k, height);
	if (shapes->solvent_at.size() < 512) {
		shapes->solvent_at.emplace(height, made);
	}
	return made;
}

void Simulation::profiles(CellId layer, const std::vector<int32_t> &species, const std::vector<double> &heights, std::vector<std::vector<double>> &out) {
	out.assign(species.size(), std::vector<double>(heights.size(), 1.0));
	const CellState &c = world_.snapshot_cell(layer);
	Shapes *shapes = shapes_of(layer);
	if (shapes == nullptr) {
		return;
	}
	const bool solvent_asked = std::find(species.begin(), species.end(), shapes->solvent) != species.end() && !shapes->of.empty();
	std::map<int32_t, double> others;
	for (size_t j = 0; j < heights.size(); ++j) {
		const double z = heights[j];
		if (solvent_asked) {
			others.clear();
			for (const auto &[s, f] : shapes->of) {
				others[s] = f(z);
			}
		}
		for (size_t i = 0; i < species.size(); ++i) {
			const auto k = static_cast<size_t>(species[i]);
			if (k >= c.amount.size() || c.amount[k] <= 0) {
				continue;
			}
			const auto own = shapes->of.find(species[i]);
			if (own != shapes->of.end()) {
				out[i][j] = solvent_asked ? others[species[i]] : own->second(z);
			} else if (species[i] == shapes->solvent && !shapes->of.empty()) {
				if (const auto was = shapes->solvent_at.find(z); was != shapes->solvent_at.end()) {
					out[i][j] = was->second;
				} else {
					out[i][j] = solvent_profile(layer, shapes, c, k, z, &others);
					if (shapes->solvent_at.size() < 512) {
						shapes->solvent_at.emplace(z, out[i][j]);
					}
				}
			}
		}
	}
}

double Simulation::solvent_profile(CellId layer, const Shapes *shapes, const CellState &c, size_t k, double height, const std::map<int32_t, double> *others) {
	const SpeciesId s{ static_cast<int32_t>(k) };
	// (each other's profile there: read, or as given)
	const auto value = [&](int32_t other, const std::function<double(double)> &shape) {
		if (others != nullptr) {
			if (const auto v = others->find(other); v != others->end()) {
				return v->second;
			}
		}
		return shape(height);
	};
	// the solvent the room the others leave: first by their partial volumes at the layer's mean, then (each species' amount
	// there) what fills the layer's own room (fill_room)
	double filled = 0.0, left = 1.0;
	for (const auto &[other, share] : shapes->filled) {
		const auto p = shapes->of.find(other);
		filled += share * (p != shapes->of.end() ? value(other, p->second) : 1.0);
		left -= share;
	}
	double p = left > 1e-6 ? std::max((1.0 - filled) / left, 0.0) : 1.0;
	const SpeciesTable &table = world_.species();
	const double kelvin = column_kelvin(layer) > 0.0 ? column_kelvin(layer) : T0, whole = cell_liquid_volume(table, c, kelvin, true);
	if (!(whole > 0.0) || !(p > 0.0)) {
		return p;
	}
	CellState there = c;
	for (const auto &[other, shape] : shapes->of) {
		there.amount[static_cast<size_t>(other)] = static_cast<int64_t>(static_cast<double>(c.amount[static_cast<size_t>(other)]) * value(other, shape));
	}
	there.amount[k] = static_cast<int64_t>(static_cast<double>(c.amount[k]) * p);
	fill_room(table, there, s.index, whole, kelvin);
	return static_cast<double>(there.amount[k]) / static_cast<double>(c.amount[k]);
}

double Simulation::density_at(CellId layer, double height) {
	const SpeciesTable &table = world_.species();
	CellState c = world_.snapshot_cell(layer);
	for (size_t k = c.amount.first(); k < c.amount.size(); k = c.amount.after(k)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(k) });
		if (d.phase == Phase::Solid || d.phase == Phase::Gas || d.wall) {
			c.amount[k] = 0;
		} else if (c.amount[k] > 0) {
			c.amount[k] = static_cast<int64_t>(static_cast<double>(c.amount[k]) * profile(layer, SpeciesId{ static_cast<int32_t>(k) }, height));
		}
	}
	double rho = 0.0;
	const double kelvin = column_kelvin(layer) > 0.0 ? column_kelvin(layer) : T0;
	return liquid_density(table, c, kelvin, rho) ? rho : 0.0;
}

std::vector<Simulation::LayerPart> Simulation::parts(CellId layer) {
	std::vector<LayerPart> out;
	Placed at;
	if (!placed(layer, at)) {
		return out;
	}
	const SpeciesTable &table = world_.species();
	const CellState &c = world_.snapshot_cell(layer);
	const double kelvin = column_kelvin(layer) > 0.0 ? column_kelvin(layer) : T0, volume = solution_m3(table, c, kelvin);
	const size_t n = c.amount.size();
	out.resize(sediment::PARTS);
	for (size_t q = 0; q < out.size(); ++q) {
		out[q].height = 0.5 * (1.0 + sediment::GAUSS_X[q]) * at.h;
		out[q].share = 0.5 * sediment::GAUSS_W[q];
		out[q].quanta.assign(n, 0);
		out[q].mol_m3.assign(n, 0.0);
	}
	for (size_t k = c.amount.first(); k < n; k = c.amount.after(k)) {
		if (c.amount[k] <= 0) {
			continue;
		}
		// each point's share of the species, its profile there over the sum (so they hold it all), then whole quanta by largest
		// remainders (ties to the lower point)
		std::array<double, sediment::PARTS> held{};
		double sum = 0.0;
		for (size_t q = 0; q < out.size(); ++q) {
			held[q] = out[q].share * profile(layer, SpeciesId{ static_cast<int32_t>(k) }, out[q].height);
			sum += held[q];
		}
		const auto whole = c.amount[k];
		int64_t given = 0;
		std::array<double, sediment::PARTS> rest{};
		for (size_t q = 0; q < out.size(); ++q) {
			const double exact = sum > 0.0 ? static_cast<double>(whole) * held[q] / sum : static_cast<double>(whole) * out[q].share;
			out[q].quanta[k] = std::min(static_cast<int64_t>(exact), whole - given);
			given += out[q].quanta[k];
			rest[q] = exact - static_cast<double>(out[q].quanta[k]);
		}
		while (given < whole) {
			size_t best = 0;
			for (size_t q = 1; q < out.size(); ++q) {
				best = rest[q] > rest[best] ? q : best;
			}
			++out[best].quanta[k];
			rest[best] -= 1.0;
			++given;
		}
		for (size_t q = 0; q < out.size(); ++q) {
			out[q].mol_m3[k] = volume > 0.0 ? static_cast<double>(out[q].quanta[k]) * MOL_PER_QUANTUM / (volume * out[q].share) : 0.0;
		}
	}
	return out;
}

Simulation::Densities &Simulation::densities_of(CellId layer, const Placed &at) {
	const CellMeta &top = world_.meta(at.column->top);
	Densities &memo = densities_[layer.index];
	const CellId top_id = at.column->top;
	if (!(memo.ticks == world_.ticks() && memo.field == top.field && memo.gradient == top.field_gradient && memo.h == at.h &&
				((memo.revision == world_.revision(layer) && memo.top_revision == world_.revision(top_id)) || memo.reads.same(world_, layer, top_id)))) {
		memo = Densities{ world_.revision(layer), world_.revision(top_id), world_.ticks(), top.field, top.field_gradient, at.h, {}, {}, LayerReads(world_, layer, top_id) };
		memo.rho.assign(1, density_at(layer, 0.0));
	}
	memo.revision = world_.revision(layer);
	memo.top_revision = world_.revision(top_id);
	return memo;
}

double Simulation::density_on_rests(CellId layer, Densities &memo, size_t j) {
	// (Stage 1041) density_at at the j-th of the RESTS + 1 heights: each profiled species' read at all of them at once as
	// the band first reaches past the floor (its modes' together, sediment::Galerkin::on_rests)
	Shapes *shapes = shapes_of(layer);
	if (shapes == nullptr || shapes->of.empty()) {
		return density_at(layer, memo.h * static_cast<double>(j) / sediment::RESTS);
	}
	const double h = memo.h;
	if (memo.grid.empty()) {
		std::array<double, sediment::RESTS + 1> down{};
		for (const auto &[s, f] : shapes->of) {
			std::vector<double> &row = memo.grid[s];
			row.resize(sediment::RESTS + 1);
			if (const auto moded = shapes->moded.find(s); moded != shapes->moded.end()) {
				moded->second.first.on_rests(down.data()); // (at depth i of its own height: height RESTS - i of the layer's)
				for (int q = 0; q <= sediment::RESTS; ++q) {
					row[static_cast<size_t>(q)] = down[static_cast<size_t>(sediment::RESTS - q)] * moded->second.second;
				}
			} else {
				for (int q = 0; q <= sediment::RESTS; ++q) {
					row[static_cast<size_t>(q)] = f(h * q / sediment::RESTS);
				}
			}
		}
	}
	const SpeciesTable &table = world_.species();
	const CellState &snapshot = world_.snapshot_cell(layer);
	CellState c = snapshot;
	std::map<int32_t, double> others;
	for (const auto &[s, row] : memo.grid) {
		others[s] = row[j];
	}
	for (size_t k = c.amount.first(); k < c.amount.size(); k = c.amount.after(k)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(k) });
		if (d.phase == Phase::Solid || d.phase == Phase::Gas || d.wall) {
			c.amount[k] = 0;
		} else if (c.amount[k] > 0) {
			const auto s = static_cast<int32_t>(k);
			const auto own = others.find(s);
			const double p = own != others.end() ? own->second : s == shapes->solvent ? solvent_profile(layer, shapes, snapshot, k, h * static_cast<double>(j) / sediment::RESTS, &others) : 1.0;
			c.amount[k] = static_cast<int64_t>(static_cast<double>(c.amount[k]) * p);
		}
	}
	double rho = 0.0;
	const double kelvin = column_kelvin(layer) > 0.0 ? column_kelvin(layer) : T0;
	return liquid_density(table, c, kelvin, rho) ? rho : 0.0;
}

double Simulation::floor_density(CellId layer) {
	Placed at;
	return placed(layer, at) ? densities_of(layer, at).rho[0] : density_at(layer, 0.0);
}

sediment::Band Simulation::band(CellId layer, SpeciesId solid) {
	Placed at;
	const SpeciesTable &table = world_.species();
	const CellState &c = world_.snapshot_cell(layer);
	const size_t k = static_cast<size_t>(solid.index);
	sediment::Band out;
	out.at = sediment::Band::At::Floor;
	if (!placed(layer, at) || k >= c.amount.size() || c.amount[k] <= 0 || !(table.species(solid).molar_volume > 0.0)) {
		return out;
	}
	const SpeciesDef &def = table.species(solid);
	const double own = static_cast<double>(table.molar_mass_ug(solid)) * 1e-9 / def.molar_volume;
	const double particles = k < c.particles.size() ? static_cast<double>(c.particles[k]) : 0.0;
	const double particle_m3 = particles > 0.0 ? static_cast<double>(c.amount[k]) * MOL_PER_QUANTUM * def.molar_volume / particles : 0.0;
	const double kelvin = column_kelvin(layer) > 0.0 ? column_kelvin(layer) : T0;
	// (the layer's densities at the band's heights, once a tick; a layer with no shape, its mean's at each)
	const CellMeta &top = world_.meta(at.column->top);
	Densities &memo = densities_of(layer, at);
	// (a solid denser than the liquid at the floor rests on it, as sediment::band has it: the rest unread)
	if (own >= memo.rho[0]) {
		out.amount = static_cast<double>(c.amount[k]);
		return out;
	}
	if (memo.rho.size() == 1) {
		const Shapes *shapes = shapes_of(layer);
		const bool even = shapes == nullptr || shapes->of.empty();
		memo.rho.resize(sediment::RESTS + 1, even ? memo.rho[0] : NAN); // (each read as the band reaches it)
	}
	const double h = at.h;
	return sediment::band(
			[this, &memo, layer, h](double z) {
				const auto j = static_cast<size_t>(std::clamp(std::lround(z / h * sediment::RESTS), 0L, static_cast<long>(sediment::RESTS)));
				if (std::isnan(memo.rho[j])) {
					memo.rho[j] = density_on_rests(layer, memo, j);
				}
				return memo.rho[j];
			},
			at.h, own, particle_m3, field_at(top, at.depth), kelvin, static_cast<double>(c.amount[k]));
}

// (Stage 1041, GAME_SPEC §6 "Cells and profiles") A step of a column's layers' Galerkin modes: each concentrated species of a
// layer whose rest departs from uniform past the bound keeps them, made from its profile as it stood (Mason and Weaver's)
// where it came to, uniform where its column was mixed; carried by Lamm's equation on its table of sigma; at its rest (the
// step moved them by under a hundredth of the bound) the equilibrium ODE's. Gone where its rest and its modes are within the
// bound of uniform, where it holds none of it, or M9 or M1 is off.
void Simulation::carry_profiles(const Column &col) {
	const SpeciesTable &table = world_.species();
	const int64_t ends = world_.ticks() + step_ticks_;
	const bool off = world_.ideal(Ideal::Sedimentation, col.top) || world_.ideal(Ideal::Mixed, col.top);
	const CellMeta &top = world_.meta(col.top);
	const bool mixed = top.mixed_ticks == ends;
	for (const CellId layer : col.cells) {
		const CellState &c = world_.snapshot_cell(layer);
		Placed at;
		const bool here = !off && placed(layer, at) && at.h > 0.0;
		const double kelvin = column_kelvin(layer) > 0.0 ? column_kelvin(layer) : T0, volume = here ? solution_m3(table, c, kelvin) : 0.0;
		const int32_t solvent = solvent_of(table, c);
		std::vector<double> sigma, factor;
		if (here && volume > 0.0) {
			// (none can depart past a hundredth of the bound in the field now, nor keeps modes: nothing to carry)
			bool flat = false;
			sigma = exponents_of(layer, at, c, kelvin, volume, field_at(top, at.depth), field_at(top, at.top_depth + at.h), world_.meta(layer).head, &factor, &flat);
			if (flat) {
				sigma.clear();
			}
		}
		// (Stage 1041) where its section or its field varies past the bound over it, Mason and Weaver's closed form is not
		// its equation's: a species not too steep for its modes (sigma h under 60; a steeper one's front is thin, its early
		// form's) keeps them, dilute or not; in an even section and a uniform field only a concentrated one does
		bool varies = false;
		if (!sigma.empty()) {
			const double a_mid = area_at(top, at.top_height - 0.5 * at.h), f_mid = field_at(top, at.depth);
			for (int q = 0; q <= 8 && a_mid > 0.0 && !varies; ++q) {
				varies = std::fabs(area_at(top, at.top_height - at.h * q / 8.0) / a_mid - 1.0) > sediment::BOUND;
			}
			varies = varies || std::fabs(top.field_gradient) * at.h > sediment::BOUND * std::fabs(f_mid);
		}
		// (a front a steep field left, while it is young, stays its closed form's: thin, it sees neither the section nor the
		// field, and no few modes hold it; let go, until its spread is a sixth of the layer, as `let_go` keeps it)
		std::vector<double> held_sigma;
		if (varies && top.held_field > 0.0 && top.held_ticks >= top.mixed_ticks) {
			std::vector<char> none(c.amount.size(), 0); // (its steepness past 60: the ideal exponent's, the slope's factor near 1 for one so dilute)
			held_sigma = rest_exponents(table, c, kelvin, volume, top.held_field + top.held_gradient * at.depth, world_.meta(layer).head, nullptr, &none);
		}
		const double since_held = ticks_seconds(world_.ticks() - top.held_ticks);
		const auto young_steep = [&](size_t k) {
			if (k >= held_sigma.size() || std::fabs(held_sigma[k] * at.h) < 60.0) {
				return false;
			}
			const double d = drifts(table, c, SpeciesId{ static_cast<int32_t>(k) }, kelvin) * factor[k];
			return d * top.held_age / (at.h * at.h) < sediment::EARLY && 2.0 * d * (top.held_age + since_held) < at.h * at.h / 36.0;
		};
		const auto by_modes = [&](size_t k) {
			return concentrated(c, static_cast<int32_t>(k)) || (varies && k < sigma.size() && std::fabs(sigma[k] * at.h) < 60.0 && !young_steep(k));
		};
		// what it keeps that it no longer holds, or no longer orders
		for (auto it = profiles_.lower_bound({ layer.index, 0 }); it != profiles_.end() && it->first.first == layer.index;) {
			const auto k = static_cast<size_t>(it->first.second);
			const bool keeps = !sigma.empty() && k < c.amount.size() && profiled(table, c, k, solvent) && by_modes(k);
			it = keeps ? std::next(it) : profiles_.erase(it);
		}
		if (sigma.empty()) {
			continue;
		}
		const double h = at.h;
		// (the section read from the layer's top to a tenth of a micrometre: its weak form's matrices stand while it does)
		const double top_at = std::round(at.top_height * 1e7) / 1e7;
		const sediment::Section section = varies ? sediment::Section([&top, top_at](double down) { return area_at(top, top_at - down); }) : sediment::Section{};
		std::map<double, std::vector<double>> areas_at;
		double ions_d = NAN; // (its ions' drift, made as the first asks)
		for (size_t k = c.amount.first(); k < c.amount.size(); k = c.amount.after(k)) {
			const auto s = static_cast<int32_t>(k);
			if (!profiled(table, c, k, solvent) || !by_modes(k)) {
				continue;
			}
			const double d = drifts(table, c, SpeciesId{ s }, kelvin, &ions_d) * factor[k]; // (at its mean: its thermodynamic factor's)
			// (Stage 1041) in a section or field that varies, from a hundredth of the bound: its departure there is what a draw
			// by height reads (a salt's 1e-3 in a day's spin), and the series it would fall back on is not its own
			const double least = varies ? 0.01 * sediment::BOUND : sediment::BOUND;
			const bool ordered = std::fabs(sigma[k] * h) / 4.0 > least && d > 0.0 && std::fabs(sigma[k] * h) < 60.0;
			const auto key = std::make_pair(layer.index, s);
			auto it = profiles_.find(key);
			if (mixed) { // (its column mixed as the step ends: uniform from there)
				if (it != profiles_.end()) {
					profiles_.erase(it);
				}
				if (ordered) {
					profiles_[key] = Modes{ top.field, top.field_gradient, sediment::galerkin_uniform(sigma[k], h, sediment::GALERKIN_MODES) };
				}
				continue;
			}
			if (it == profiles_.end()) {
				if (!ordered) {
					continue;
				}
				// (it comes to be ordered: its modes from its profile as it stands, Mason and Weaver's)
				std::function<double(double)> stands = [](double) { return 1.0; };
				if (const Shapes *shapes = shapes_of(layer)) {
					const auto p = shapes->of.find(s);
					if (p != shapes->of.end()) {
						stands = p->second;
					}
				}
				it = profiles_.emplace(key, Modes{ top.field, top.field_gradient, sediment::galerkin_of(sigma[k], h, sediment::GALERKIN_MODES, [&](double down) { return stands(h - down); }) }).first;
			}
			Modes &m = it->second;
			const sediment::Sigma by = sigma_of(at, c, kelvin, s, top.field, top.field_gradient, sigma[k]);
			const bool moved = std::fabs(m.field - top.field) > 1e-3 * std::max(std::fabs(m.field), 1e-9) || std::fabs(m.gradient - top.field_gradient) > 1e-3 * std::max(std::fabs(m.gradient), 1e-9);
			if (m.shape.a.empty()) {
				if (!moved) {
					continue; // (at rest in its field)
				}
				// its rest in the field it was in, on this field's modes, on its way again
				bool alone = false;
				const sediment::Sigma was = sigma_of(at, c, kelvin, s, m.field, m.gradient, sigma[k], &alone);
				const sediment::Rest rest = sediment::equilibrium(h, was, alone);
				m.shape = sediment::galerkin_of(sigma[k], h, sediment::GALERKIN_MODES, [&](double down) { return rest.at(down); });
			} else if (std::fabs(m.shape.sb * m.shape.h - sigma[k] * h) > 0.5 || std::fabs(m.shape.h - h) > 1e-3 * h) {
				// (its basis far from this field's, or its height moved: on this one's modes)
				const sediment::Galerkin was = m.shape;
				m.shape = sediment::galerkin_of(sigma[k], h, std::max(static_cast<int>(was.a.size()), 2), [&](double down) { return was.at(down * was.h / h); });
			}
			m.field = top.field;
			m.gradient = top.field_gradient;
			const std::vector<double> before = m.shape.a;
			// (a dilute one's exponent is its field's: the weak form's linear, its matrices kept)
			const double read_in = field_at(top, at.depth);
			sediment::Linear lin{};
			const bool dilute = !concentrated(c, s) && read_in > 0.0;
			if (dilute) {
				const double per = sigma[k] / read_in;
				lin = sediment::Linear{ per * (top.field + top.field_gradient * at.top_depth), per * top.field_gradient };
			}
			// (the section at the weak form's points, read once for the layer's species of one height)
			const std::vector<double> *areas = nullptr;
			if (varies) {
				auto read = areas_at.find(m.shape.h);
				if (read == areas_at.end()) {
					read = areas_at.emplace(m.shape.h, sediment::weak_areas(m.shape.h, section)).first;
				}
				areas = &read->second;
			}
			sediment::galerkin_step(m.shape, d, step_seconds_, by, section, dilute ? &lin : nullptr, areas);
			if (varies) {
				sediment::galerkin_fit(m.shape, least);
			} else {
				sediment::galerkin_trim(m.shape, least);
			}
			most_modes_ = std::max(most_modes_, static_cast<int>(m.shape.a.size()));
			// at its rest: what is left of its way, the step's move over the share of it a step takes at its slowest mode's
			// rate, under a tenth of the bound
			double change = 0.0;
			for (size_t q = 1; q < before.size(); ++q) {
				change += std::fabs((q < m.shape.a.size() ? m.shape.a[q] : 0.0) - before[q]);
			}
			const double slowest = d * (9.8696044010893586 / (h * h) + 0.25 * sigma[k] * sigma[k]), taken = 1.0 - exp(-slowest * step_seconds_);
			if (taken > 0.0 && change / taken < 0.1 * sediment::BOUND) {
				if (!ordered) {
					if (sediment::galerkin_structure(m.shape) < least) {
						profiles_.erase(it); // (its field gone and its modes faded: uniform, within the bound)
					}
				} else {
					m.shape.a.clear();
				}
			}
		}
	}
	shapes_.clear(); // (what the step moved, read again)
}

double Simulation::column_density(CellId cell, double kelvin) {
	const auto c = static_cast<size_t>(cell.index);
	if (volume_memo_.size() <= c) {
		volume_memo_.resize(static_cast<size_t>(world_.cell_count()));
	}
	VolumeMemo &m = volume_memo_[c];
	const uint64_t revision = world_.revision(cell);
	if (!m.dense || m.density_revision != revision || m.density_kelvin != kelvin) {
		double rho = 0.0;
		m.density = liquid_density(world_.species(), world_.snapshot_cell(cell), kelvin, rho) ? rho : 0.0;
		m.density_revision = revision;
		m.density_kelvin = kelvin;
		m.dense = true;
	}
	return m.density;
}

double Simulation::column_kelvin(CellId cell) {
	const Thermal &t = in_step_ ? thermal(cell) : kept_thermal(cell);
	return t.defined && t.temperature > 0.0 ? t.temperature : T0;
}

// (Stage 1192) the share of a convecting layer's floor buoyancy flux its plumes return at its top's density step, mixing it
// (Deardorff, Willis and Stockton 1980, J. Fluid Mech. 100, 41-64: w_e / w* = 0.25 / Ri*; docs/DATA_SOURCES.md)
constexpr double PENETRATIVE_ENTRAINMENT = 0.25;
// (Stage 1192) the Rayleigh number past which a layer heated from below convects, between rigid plates (S. Chandrasekhar,
// 1961, Hydrodynamic and Hydromagnetic Stability, 1707.8; docs/DATA_SOURCES.md)
constexpr double RAYLEIGH_ONSET = 1707.8;

double jet_entrains(double flux, double speed) {
	return flux > 0.0 && speed > 0.0 ? JET_ENTRAINMENT * 0.8862269254527580 * std::sqrt(flux * speed) : 0.0; // 0.32 Q0 / d0 = 0.32 sqrt(pi / 4) sqrt(M)
}

double penetrative_power(double heat_w, double alpha, double height, double specific_heat, double field) {
	return heat_w > 0.0 && alpha > 0.0 && height > 0.0 && specific_heat > 0.0 ? 0.5 * PENETRATIVE_ENTRAINMENT * field * alpha * heat_w * height / specific_heat : 0.0;
}

// (Stage 1666) a sphere's added mass is half the liquid it displaces (Lamb, Hydrodynamics, art. 92), its drift the same
// (Darwin 1953)
constexpr double SPHERE_ADDED_MASS = 0.5;

double bubble_drift(double gas_m3) {
	return gas_m3 > 0.0 ? SPHERE_ADDED_MASS * gas_m3 : 0.0;
}

double bubbles_entrain(double work_j) {
	return work_j > 0.0 ? 0.5 * PENETRATIVE_ENTRAINMENT * work_j : 0.0;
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
	mouths_.clear();
	const std::span<const Edge> edges = world_.edges();
	const auto cells = static_cast<size_t>(world_.cell_count());
	// each cell's lowers along the open column edges, in the edges' order (a layer has one; a split vessel's top one a
	// side: Stage 112)
	std::vector<std::vector<int32_t>> lowers(cells), lower_edges(cells);
	std::vector<uint8_t> is_lower(cells, 0);
	for (const int32_t x : world_.links(LinkKind::Column)) { // (Stage 267: the columns' edges, in order)
		const auto i = static_cast<size_t>(x);
		const Edge &e = edges[i];
		if (e.open && e.column) {
			lowers[static_cast<size_t>(e.b.index)].push_back(e.a.index);
			lower_edges[static_cast<size_t>(e.b.index)].push_back(static_cast<int32_t>(i));
			is_lower[static_cast<size_t>(e.a.index)] = 1;
		}
	}
	for (const int32_t headed : world_.cells_of(CellRole::Column)) { // (GAME_SPEC §4.9, Stage 268: a column's volume)
		const auto c = static_cast<size_t>(headed);
		// the head of a column: its top, over a layer or not yet (a vessel's column has none until it is layered)
		if (is_lower[c] || world_.meta(CellId{ headed }).frozen) {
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
		// (Stage 112) a split vessel's two columns, the left first, and the side edge between each two of their layers
		if (columns_.size() - first == 2 && columns_[first].share < 1.0 && columns_[first + 1].share < 1.0) {
			if (columns_[first].side > columns_[first + 1].side) {
				std::swap(columns_[first], columns_[first + 1]);
			}
			Sides sides;
			sides.top = CellId{ static_cast<int32_t>(c) };
			sides.left = first;
			sides.right = first + 1;
			const Column &l = columns_[first], &r = columns_[first + 1];
			sides.edge.assign(l.cells.size() * r.cells.size(), -1);
			std::vector<int32_t> left_at(cells, -1), right_at(cells, -1);
			for (size_t i = 1; i < l.cells.size(); ++i) {
				left_at[static_cast<size_t>(l.cells[i].index)] = static_cast<int32_t>(i);
			}
			for (size_t j = 1; j < r.cells.size(); ++j) {
				right_at[static_cast<size_t>(r.cells[j].index)] = static_cast<int32_t>(j);
			}
			for (const int32_t x : world_.links(LinkKind::Side)) { // (Stage 267: the sides' edges, in order)
				const auto i = static_cast<size_t>(x);
				const Edge &e = edges[i];
				if (!e.open || !e.side) {
					continue;
				}
				const auto a = static_cast<size_t>(e.a.index), b = static_cast<size_t>(e.b.index);
				int32_t li = left_at[a], rj = right_at[b];
				if (li < 0 || rj < 0) {
					li = left_at[b];
					rj = right_at[a];
				}
				if (li >= 0 && rj >= 0) {
					sides.edge[static_cast<size_t>(li) * r.cells.size() + static_cast<size_t>(rj)] = static_cast<int32_t>(i);
				}
			}
			sides_.push_back(std::move(sides));
		}
	}
	// (Stage 900) each mouth a membrane in another's liquid: its column and the other's (each whole, neither split), and the
	// membrane edge between each two of their cells
	for (size_t ci = 0; ci < columns_.size(); ++ci) {
		const int32_t into = world_.meta(columns_[ci].top).mouth.into;
		if (into < 0 || columns_[ci].share < 1.0) {
			continue;
		}
		const auto whole_of = [&](int32_t top) {
			size_t at = columns_.size(), n = 0;
			for (size_t k = 0; k < columns_.size(); ++k) {
				if (columns_[k].top.index == top) {
					at = columns_[k].share >= 1.0 ? k : at;
					++n;
				}
			}
			return n == 1 ? at : columns_.size();
		};
		const size_t co = whole_of(into);
		if (co == columns_.size() || whole_of(columns_[ci].top.index) != ci) {
			continue;
		}
		Mouths mo;
		mo.top = columns_[ci].top;
		mo.inner = ci;
		mo.outer = co;
		const Column &in = columns_[ci], &out = columns_[co];
		mo.edge.assign(in.cells.size() * out.cells.size(), -1);
		std::vector<int32_t> in_at(cells, -1), out_at(cells, -1);
		for (size_t i = 0; i < in.cells.size(); ++i) {
			in_at[static_cast<size_t>(in.cells[i].index)] = static_cast<int32_t>(i);
		}
		for (size_t j = 0; j < out.cells.size(); ++j) {
			out_at[static_cast<size_t>(out.cells[j].index)] = static_cast<int32_t>(j);
		}
		for (const int32_t x : world_.links(LinkKind::Membrane)) {
			const Edge &e = edges[static_cast<size_t>(x)];
			if (!e.open || !e.membrane) {
				continue;
			}
			const int32_t i = in_at[static_cast<size_t>(e.a.index)], j = out_at[static_cast<size_t>(e.b.index)];
			if (i >= 0 && j >= 0) {
				mo.edge[static_cast<size_t>(i) * out.cells.size() + static_cast<size_t>(j)] = x;
			}
		}
		mouths_.push_back(std::move(mo));
	}
}

// At the step's start (Stage 47): a column with no spare layer, whose steep step wants one, grows by a block of
// COLUMN_BLOCK empty layers under its bottom. From the state alone, so a saved lab grows as an unsaved one does.
void Simulation::grow_columns() {
	find_columns();
	const SpeciesTable &table = world_.species();
	// (Stage 112) a split vessel is one again once its sides are alike, unless they are held apart; and a sealed one
	// (a vessel at one pressure stands as one column: Stage 88)
	if (!sides_.empty()) {
		for (const Sides &sd : sides_) {
			if (world_.meta(sd.top).sealed || (!world_.meta(columns_[sd.left].cells[1]).held && alike_sides(sd))) {
				join_vessel(sd.top);
			}
		}
	}
	std::vector<CellId> grow, link;
	for (const Sides &sd : sides_) {
		const size_t nr = columns_[sd.right].cells.size();
		for (size_t at = 0; at < sd.edge.size(); ++at) {
			if (sd.edge[at] < 0 && at / nr > 0 && at % nr > 0) {
				link.push_back(sd.top); // (a side edge missing: one built without them)
				break;
			}
		}
	}
	for (const Column &col : columns_) {
		const size_t n = col.cells.size();
		if (n > 1 && empty(world_.snapshot_cell(col.cells[n - 1]))) {
			continue; // a spare one there
		}
		if (n >= MOST_LAYERS) {
			continue; // (Stage 116) as finely as a column is resolved: a steep step waits for a layer to come free
		}
		if (col.share < 1.0) {
			grow.push_back(col.cells[n - 1]); // (Stage 112: a side always keeps one, for what runs under it)
			link.push_back(col.top);
			continue;
		}
		const double area = world_.meta(col.top).column_area;
		// (Stage 99) a cell that holds two liquids wants a layer to part into
		bool parts = false;
		for (size_t i = 0; i < n && !parts && area > 0.0; ++i) {
			Liquids stands;
			const double t = column_kelvin(col.cells[i]);
			parts = parting(table, world_.snapshot_cell(col.cells[i]), t > 0.0 ? t : T0, [&] { return column_breadth(col); }, stands) >= 0;
		}
		if (parts) {
			grow.push_back(col.cells[n - 1]);
			continue;
		}
		if (world_.ideal(Ideal::Mixed, col.top)) {
			continue; // (Stage 270, M1 off) well mixed: its miscible liquids one layer, whatever their contrast
		}
		// (Stage 909) a steep step between two layers wants none: its front is held on their link; (Stage 1041) nor a layer its
		// field orders: it is one cell with its profile (GAME_SPEC §6 "Cells and profiles")
	}
	for (CellId bottom : grow) {
		for (int k = 0; k < COLUMN_BLOCK; ++k) {
			bottom = world_.add_layer_under(bottom);
		}
	}
	for (const CellId top : link) {
		link_sides(top); // (the new layers on their side, beside every layer of the other)
	}
	// (Stage 900) a mouth's membrane edges, each new layer of either column joined to every cell of the other
	find_columns();
	std::vector<CellId> tie;
	for (const Mouths &mo : mouths_) {
		if (std::find(mo.edge.begin(), mo.edge.end(), -1) != mo.edge.end()) {
			tie.push_back(mo.top);
		}
	}
	for (const CellId top : tie) {
		link_mouths(top);
	}
}

// At the step's start, before anything moves: two layers of liquid conduct heat to each other across the distance
// between their middles, k A / dz (the solvent's conductivity, data/solutions.json); a layer with none, nothing.
// (Stage 909) Across their front's path, as its link's age has it (`front_path`, at kappa): dz once long aged.
void Simulation::configure_columns() {
	find_columns();
	const SpeciesTable &table = world_.species();
	for (const Column &col : columns_) {
		const double area = world_.meta(col.top).column_area;
		const Levels at = levels_of(world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, [this](CellId c, double t) { return column_m3(c, t); }, col.share);
		for (size_t i = 0; i + 1 < col.cells.size(); ++i) {
			const CellState &upper = world_.snapshot_cell(col.cells[i]), &lower = world_.snapshot_cell(col.cells[i + 1]);
			double g = 0.0;
			const Thermal &tu = thermal(col.cells[i]), &tl = thermal(col.cells[i + 1]);
			if (area > 0.0 && tu.defined && tl.defined && holds(table, upper, Phase::Liquid) && holds(table, lower, Phase::Liquid)) {
				const double dz = at.middle[i] - at.middle[i + 1]; // (Stage 51: by the column's shape)
				const double film = 0.5 * (tu.temperature + tl.temperature); // (Stage 108: each layer's own liquid, their mean)
				const SolventPoint pu = cell_liquid_at(table, upper, film), pl = cell_liquid_at(table, lower, film);
				const double k = 0.5 * (pu.k + pl.k);
				// (Stage 909) across the front of its link's age, heat's as what is dissolved: at kappa = k / (rho c_p)
				const auto kappa_of = [](const SolventPoint &p) { return p.alpha > 0.0 ? p.alpha : p.rho > 0.0 && p.cp > 0.0 ? p.k / (p.rho * p.cp) : 0.0; };
				const double path = dz > 0.0 ? front_path(0.5 * (kappa_of(pu) + kappa_of(pl)), world_.edges()[static_cast<size_t>(col.up[i].index)].age, step_seconds_, dz) : 0.0;
				g = path > 0.0 ? k * at.across[i] / path : 0.0;
			}
			if (world_.edges()[static_cast<size_t>(col.up[i].index)].conductance != g) {
				world_.set_conductance(col.up[i], g);
			}
		}
	}
	// (Stage 112) two layers side by side conduct across the overlap of their heights, k A / dx, dx the distance
	// between the two sides' middles (half the cross-section over the partition's length)
	for (const Sides &sd : sides_) {
		const Column &l = columns_[sd.left], &r = columns_[sd.right];
		const CellMeta &top = world_.meta(sd.top);
		const auto kelvin_of = [this](CellId c) { return column_kelvin(c); };
		const Levels la = levels_of(world_, sd.top, l.cells, kelvin_of, [this](CellId c, double t) { return column_m3(c, t); }, l.share), lb = levels_of(world_, sd.top, r.cells, kelvin_of, [this](CellId c, double t) { return column_m3(c, t); }, r.share);
		const size_t nr = r.cells.size();
		for (size_t i = 1; i < l.cells.size(); ++i) {
			for (size_t j = 1; j < nr; ++j) {
				const EdgeId e{ sd.edge[i * nr + j] };
				if (e.index < 0) {
					continue;
				}
				double g = 0.0;
				const Thermal &ta = thermal(l.cells[i]), &tb = thermal(r.cells[j]);
				const double lo = std::max(la.bottom[i], lb.bottom[j]), hi = std::min(la.top[i], lb.top[j]);
				if (hi > lo && ta.defined && tb.defined && holds(table, world_.snapshot_cell(l.cells[i]), Phase::Liquid) && holds(table, world_.snapshot_cell(r.cells[j]), Phase::Liquid)) {
					const double whole = area_at(top, 0.5 * (lo + hi)), chord = split_chord(whole, l.share);
					const double k = solvent_at(table, 0.5 * (ta.temperature + tb.temperature)).k;
					const CellMeta::Divider &divider = world_.meta(l.cells[1]).divider; // (Stage 112: its slab in series)
					const double across = whole / (2.0 * chord) / k + (divider.thickness > 0.0 && divider.conductivity > 0.0 ? divider.thickness / divider.conductivity : 0.0);
					g = chord > 0.0 ? (hi - lo) * chord / across : 0.0;
				}
				if (world_.edges()[static_cast<size_t>(e.index)].conductance != g) {
					world_.set_conductance(e, g);
				}
			}
		}
	}
}

void Simulation::stratify() {
	find_columns();
	for (const Sides &sd : sides_) {
		if (held_off(Process::Column, sd)) {
			continue; // (Stage 266)
		}
		// (Stage 112) a vessel joining: its right into its left; else what came into its top, into its sides
		const int32_t layers = layer_cells(sd.top); // (Stage 1041, CC1)
		if (std::find(joining_.begin(), joining_.end(), sd.top) != joining_.end()) {
			join_sides(sd);
			note_layers(sd.top, layers, LayeredBy::Merge);
		} else {
			share_out(sd);
			note_layers(sd.top, layers, LayeredBy::Pour);
		}
	}
	for (const Column &col : columns_) {
		// (Stage 444) a column stirred or poured into mixes as the step ends, its process held off or not: its layers'
		// profiles uniform from there (SD2)
		const int64_t ends = world_.ticks() + step_ticks_;
		if ((world_.meta(col.top).stirring > 0.0 || world_.meta(col.top).landing > 0.0) && world_.meta(col.top).mixed_ticks != ends) {
			world_.set_mixed(col.top, ends);
		}
		if (!held_off(Process::Column, col)) { // (Stage 266)
			stratify(col);
		}
		carry_profiles(col); // (Stage 1041) its layers' Galerkin modes a step on
	}
	if (!sides_.empty()) {
		// (Stage 1041, CC1) what runs across from one side lands on the other, a layer of its own where none is alike it
		std::vector<int32_t> layers;
		for (const Sides &sd : sides_) {
			layers.push_back(layer_cells(sd.top));
		}
		sideways();
		find_columns();
		for (size_t k = 0; k < sides_.size() && k < layers.size(); ++k) {
			note_layers(sides_[k].top, layers[k], LayeredBy::Pour);
		}
	}
	find_columns();
	if (!mouths_.empty()) {
		across_mouths(); // (Stage 900)
	}
}

namespace {

// (Stage 444) Bernoulli's function, x / (e^x - 1): 1 at nought exactly, by its series near it (the core's own exp
// past it, the same bits everywhere); and its slope, (e^x - 1 - x e^x) / (e^x - 1)^2
double bernoulli(double x) {
	if (x == 0.0) {
		return 1.0;
	}
	if (std::fabs(x) < 1e-3) {
		const double x2 = x * x;
		return 1.0 - 0.5 * x + x2 / 12.0 - x2 * x2 / 720.0;
	}
	if (x > 700.0) {
		return x * exp(-x);
	}
	return x / (exp(x) - 1.0);
}

double bernoulli_slope(double x) {
	if (std::fabs(x) < 1e-3) {
		return -0.5 + x / 6.0 - x * x * x / 180.0;
	}
	if (x > 700.0) {
		return (1.0 - x) * exp(-x);
	}
	const double e = exp(x), m = e - 1.0;
	return (m - x * e) / (m * m);
}

// (Stage 452) each of a column's cells' mean head under its top's liquid surface (Pa): the weight over its mean depth in the
// column's field, each cell's density `rho` (nought: none), by its thickness and the field at its middle (Stage 428's
// for a cylinder in a linear field)
std::vector<double> mean_heads(const CellMeta &top, const Levels &at, const std::vector<double> &rho) {
	std::vector<double> out(rho.size(), 0.0);
	double over = 0.0;
	for (size_t i = 0; i < rho.size(); ++i) {
		if (!(rho[i] > 0.0)) {
			continue;
		}
		const double own = rho[i] * field_at(top, at.top[0] - at.middle[i]) * at.thick(i);
		out[i] = over + 0.5 * own;
		over += own;
	}
	return out;
}

// (Stage 444, GAME_SPEC §6 "What is dissolved in a field") the drift down a column's gap, a species each: (M - v rho) `weight`,
// its buoyant weight down the gap over RT (`weight` a dz / RT; nought with M9 off), v the two layers' mean partial molar
// volume, rho the liquid's over the gap; less the rise of its ln gamma down it, where both layers hold it. (Stage 452)
// And less P (v_lower - v_upper) / RT (`over` the two layers' mean head over RT, mol/m3; nought with M9 off): its
// potential's head, v P, differs down the gap by v dP (the buoyancy's) and by P dv, its partial molar volume's change
// with the strength (Stage 427), as the column's weight has it (what moving it down lifts or lowers over it)
void drift_down(const SpeciesTable &table, const CellState &u, const CellState &l, const DriftTerms &tu, const DriftTerms &tl, double rho, double weight, double over,
		std::vector<double> &drift) {
	drift.assign(u.amount.size(), 0.0);
	for (size_t s = either_from(u.amount, l.amount, 0); s < drift.size(); s = either_from(u.amount, l.amount, s + 1)) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if ((def.phase != Phase::Aqueous && def.phase != Phase::Liquid) || def.wall || (u.amount[s] <= 0 && l.amount[s] <= 0)) {
			continue;
		}
		const double partial = 0.5 * (tu.partial[s] + tl.partial[s]);
		drift[s] = weight != 0.0 ? (static_cast<double>(table.molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-9 - partial * rho) * weight - over * (tl.partial[s] - tu.partial[s]) : 0.0;
		if (def.phase == Phase::Aqueous && u.amount[s] > 0 && l.amount[s] > 0) {
			drift[s] -= tl.ln_gamma[s] - tu.ln_gamma[s];
		}
	}
}

// (Stage 444) the drift between two cells across no field (a split vessel's sides, a tube's slugs): each dissolved
// species' fall of ln gamma from `a` to `b`, where both hold it
void activity_drift(const SpeciesTable &table, const CellState &a, double ka, double va, const CellState &b, double kb, double vb, std::vector<double> &drift) {
	DriftTerms ta, tb;
	drift_terms(table, a, ka > 0.0 ? ka : T0, va, ta, { &b });
	drift_terms(table, b, kb > 0.0 ? kb : T0, vb, tb, { &a });
	drift.assign(a.amount.size(), 0.0);
	for (size_t s = a.amount.first(); s < drift.size(); s = a.amount.after(s)) {
		if (a.amount[s] > 0 && b.amount[s] > 0) {
			drift[s] = ta.ln_gamma[s] - tb.ln_gamma[s];
		}
	}
}

// (Stage 452) A gap's moves made neutral: each direction (`down_moves` from `upper`, `up_moves` from `lower`) by a
// carrier that moves both ways, then trimmed to its neutral part (Stage 444's `diffusion_moves`' tail, the column's
// implicit solve's too)
void neutral_moves(const SpeciesTable &table, const CellState &upper, const CellState &lower, std::vector<SpeciesAmount> &down_moves, std::vector<SpeciesAmount> &up_moves) {
	const size_t species_n = static_cast<size_t>(table.species_count());
	// each direction made neutral by a carrier that moves both ways: the charged species of the sign each lacks that
	// both layers hold the most of, as much of the charge as it can carry; (Stage 351) what it cannot (a quantum or
	// two of a charge its own does not divide: sulfate's 2 under an odd charge), by the next that both hold the most of.
	// Before, an odd charge passed the most-held over whole, to a trace ion (hydrogen sulfate) that then moved far past
	// its own gradient: the world's entropy fell (T2, the layers bench at the screen's pace).
	const auto carry = [&](std::vector<SpeciesAmount> &moves, const CellState &from) {
		int64_t q = 0;
		for (const SpeciesAmount &m : moves) {
			q += table.species(m.species).charge * m.amount.quanta;
		}
		std::vector<char> used(species_n, 0);
		while (q != 0) {
			size_t best = species_n;
			int64_t most = 0;
			for (size_t s = upper.amount.first(); s < species_n; s = upper.amount.after(s)) { // (one both hold)
				const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
				if (used[s] || def.phase != Phase::Aqueous || def.charge * q >= 0 || (q < 0 ? -q : q) < (def.charge < 0 ? -def.charge : def.charge)) {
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
			used[best] = 1;
			const int64_t z = table.species(SpeciesId{ static_cast<int32_t>(best) }).charge;
			const int64_t k = std::min(q / -z, most);
			if (k <= 0) {
				continue;
			}
			q += z * k;
			bool found = false;
			for (SpeciesAmount &m : moves) {
				if (static_cast<size_t>(m.species.index) == best) {
					m.amount.quanta += k;
					found = true;
					break;
				}
			}
			if (!found) {
				moves.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(best) }, Amount{ k } });
			}
		}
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

// What is dissolved moves down its gradient between two layers (Fick's law across the distance dz between their
// middles, through `across`; Nernst and Planck's at no current): the neutral matter that goes down (from `upper` to
// `lower`) and up in a step of dt. (Stage 112: a column's layers, and two layers side by side, `upper` the one, `lower`
// the other.) flux, scaled and d_of are the caller's scratch, a species each.
//
// (Stage 112) Across a gradient of an age (s; below nought: none, the two layers' middles dz apart as a column's are):
// two liquids that met at a sharp step `age` ago exchange over the step what the closed form of two uniform media
// meeting gives (their boundary at the mean of the two: a flux D dc / (2 sqrt(pi D t))), dc sqrt(D / pi) (sqrt(age +
// dt) - sqrt(age)) through `across` (each species' error-function profile, its own D), until its profile is wider than
// the two layers' middles are apart (its path 2 sqrt(pi D t) past dz: then as theirs); a slab between them (a
// divider's, m at D) in series. Each species then as at a path of its own.
void diffusion_moves(const SpeciesTable &table, const CellState &upper, const CellState &lower, double vu, double vl, double dz, double across, double t, double dt,
		std::vector<double> &flux, std::vector<char> &scaled, std::vector<double> &d_of, std::vector<SpeciesAmount> &down_moves, std::vector<SpeciesAmount> &up_moves,
		double age = -1.0, double slab = 0.0, const std::function<int64_t(size_t, double)> &whole = {}, const std::vector<double> *drift = nullptr, double *field_out = nullptr) {
	// a species' diffusion as at the layers' middles' distance: over its own path, the profile's (or dz) and the slab's
	// (Stage 909: the front's law, `front_path`, a column's too)
	const auto as_at_dz = [&](double d) { return d * dz / (front_path(d, age, dt, dz) + slab); };
	const size_t species_n = static_cast<size_t>(table.species_count());
	const auto conc = [&](const CellState &c, size_t s, double v) { return static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM / v; };
	const auto phi_of = [&](size_t s) { return drift != nullptr ? (*drift)[s] : 0.0; };
	// (Stage 444) Scharfetter and Gummel's flux down, a unit of D A / dz, at a drive x (its total potential's fall down the
	// gap over RT), and its slope in x
	const auto sg = [](double x, double cu, double cl) { return bernoulli(-x) * cu - bernoulli(x) * cl; };
	const auto sg_slope = [](double x, double cu, double cl) { return -bernoulli_slope(-x) * cu - bernoulli_slope(x) * cl; };
	double field_num = 0.0, field_den = 0.0;
	// (Stage 75) a species neither layer holds adds nothing (its terms are signed zeros, its move none): it is passed
	// over, and what diffuses has its diffusion worked out once
	for (size_t s = either_from(upper.amount, lower.amount, 0); s < species_n; s = either_from(upper.amount, lower.amount, s + 1)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table.species(id);
		flux[s] = 0.0;
		scaled[s] = 0;
		d_of[s] = 0.0;
		if (def.phase != Phase::Aqueous || (upper.amount[s] == 0 && lower.amount[s] == 0)) {
			continue;
		}
		d_of[s] = diffusion(table, id, t);
		if (age >= 0.0 && d_of[s] > 0.0) {
			d_of[s] = as_at_dz(d_of[s]); // (Stage 112: across a gradient of an age)
		}
		if (def.charge == 0) {
			continue;
		}
		const double d = d_of[s];
		if (!(d > 0.0)) {
			continue;
		}
		const double cu = conc(upper, s, vu), cl = conc(lower, s, vl), z = def.charge;
		field_num += z * d * (cu - cl + 0.5 * (cu + cl) * phi_of(s));
		field_den += z * z * d * 0.5 * (cu + cl);
	}
	// (Stage 444) the field that carries no current, F (phi_lower - phi_upper) / RT: the root of sum z_i J_i, which falls
	// as it rises; from its first order (Stage 63's Nernst and Planck's) by Newton's steps, at most a fixed number
	double phi = field_den > 0.0 ? field_num / field_den : 0.0;
	if (field_den > 0.0) {
		for (int round = 0; round < 12; ++round) {
			double current = 0.0, slope = 0.0;
			for (size_t s = either_from(upper.amount, lower.amount, 0); s < species_n; s = either_from(upper.amount, lower.amount, s + 1)) {
				const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
				const double d = d_of[s];
				if (def.phase != Phase::Aqueous || def.charge == 0 || !(d > 0.0)) {
					continue;
				}
				const double cu = conc(upper, s, vu), cl = conc(lower, s, vl), z = def.charge, x = phi_of(s) - z * phi;
				current += z * d * sg(x, cu, cl);
				slope -= z * z * d * sg_slope(x, cu, cl);
			}
			if (!(slope < 0.0)) {
				break;
			}
			const double step = current / slope;
			phi -= step;
			if (!(std::fabs(step) > 1e-15 * (1.0 + std::fabs(phi)))) {
				break;
			}
		}
	}
	if (field_out != nullptr) {
		*field_out = phi;
	}
	double ions_scale = 1.0;
	for (size_t s = either_from(upper.amount, lower.amount, 0); s < species_n; s = either_from(upper.amount, lower.amount, s + 1)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table.species(id);
		if (def.phase != Phase::Aqueous || (upper.amount[s] == 0 && lower.amount[s] == 0)) {
			continue;
		}
		const double d = d_of[s];
		if (!(d > 0.0)) {
			continue;
		}
		const double cu = conc(upper, s, vu), cl = conc(lower, s, vl), z = def.charge, x = phi_of(s) - z * phi;
		const double mol = d * across * sg(x, cu, cl) / dz * dt; // downward
		// (Stage 444) no further than half the way to its rest split, c_lower = c_upper e^x of what the two hold (x nought:
		// half the way to equal)
		const double held = cu * vu + cl * vl;
		const double rest_upper = x > 700.0 ? 0.0 : held / (vu + exp(x) * vl);
		const double to_rest = (cu - rest_upper) * vu; // mol down
		const double most = mol * to_rest > 0.0 ? 0.5 * std::fabs(to_rest) : 0.0;
		// an ion that carries a share of the current under TRACE_SHARE (a trace: H+ and OH- in a salt) is held to its
		// own bound, as a neutral species is; the rest by the one factor, so no current runs
		const bool trace = !(z * z * d * 0.5 * (cu + cl) >= TRACE_SHARE * field_den);
		if (def.charge == 0 || trace) {
			flux[s] = mol > 0.0 ? std::min(mol, most) : -std::min(-mol, most);
		} else {
			flux[s] = mol;
			scaled[s] = 1;
			if (std::fabs(mol) > most) {
				ions_scale = std::min(ions_scale, most / std::fabs(mol));
			}
		}
	}
	down_moves.clear();
	up_moves.clear();
	for (size_t s = either_from(upper.amount, lower.amount, 0); s < species_n; s = either_from(upper.amount, lower.amount, s + 1)) {
		const double mol = scaled[s] ? flux[s] * ions_scale : flux[s];
		// (Stage 116) what is under a quantum carried, where the caller carries it: a solute a few quanta a step
		const int64_t signed_q = whole ? whole(s, mol / MOL_PER_QUANTUM) : static_cast<int64_t>(mol / MOL_PER_QUANTUM);
		const int64_t q = signed_q < 0 ? -signed_q : signed_q;
		if (q > 0) {
			(signed_q > 0 ? down_moves : up_moves).push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
		}
	}
	neutral_moves(table, upper, lower, down_moves, up_moves);
}

// (Stage 452, GAME_SPEC §6 "What is dissolved in a field") A tridiagonal system by Thomas's algorithm: row i is
// lo[i] x[i-1] + mid[i] x[i] + hi[i] x[i+1] = rhs[i]. False where a pivot is none (never for a column's M-matrix).
bool thomas(const std::vector<double> &lo, std::vector<double> mid, const std::vector<double> &hi, std::vector<double> rhs, std::vector<double> &x) {
	const size_t n = mid.size();
	x.assign(n, 0.0);
	for (size_t i = 1; i < n; ++i) {
		if (!(mid[i - 1] != 0.0)) {
			return false;
		}
		const double w = lo[i] / mid[i - 1];
		mid[i] -= w * hi[i - 1];
		rhs[i] -= w * rhs[i - 1];
	}
	if (n == 0) {
		return true;
	}
	if (!(mid[n - 1] != 0.0)) {
		return false;
	}
	x[n - 1] = rhs[n - 1] / mid[n - 1];
	for (size_t i = n - 1; i-- > 0;) {
		x[i] = (rhs[i] - hi[i] * x[i + 1]) / mid[i];
	}
	return true;
}

// (Stage 452) One species through a column's gaps in one backward Euler step: what goes down gap i is a[i] N_i -
// b[i] N_{i+1} a second (mol/s), N its amounts at the step's end; `start` its amounts as the step begins (mol, a cell
// each). `down` what each gap moves down in dt. Each cell's N - N0 = dt (J_{i-1} - J_i): its columns sum to one, an
// M-matrix (a, b no less than nought): nothing under nought, and its fixed point every J nought.
bool linear_step(const std::vector<double> &a, const std::vector<double> &b, const std::vector<double> &start, double dt, std::vector<double> &down) {
	const size_t n = start.size();
	down.assign(n > 0 ? n - 1 : 0, 0.0);
	if (n < 2) {
		return true;
	}
	std::vector<double> lo(n, 0.0), mid(n, 1.0), hi(n, 0.0), end;
	for (size_t i = 0; i + 1 < n; ++i) {
		mid[i] += dt * a[i];
		hi[i] = -dt * b[i];
		lo[i + 1] = -dt * a[i];
		mid[i + 1] += dt * b[i];
	}
	if (!thomas(lo, mid, hi, start, end)) {
		return false;
	}
	for (size_t i = 0; i + 1 < n; ++i) {
		down[i] = dt * (a[i] * end[i] - b[i] * end[i + 1]);
	}
	return true;
}

// (Stage 452) A small dense system m x = r by Gauss's elimination with partial pivoting: m k x k, r k x c (row-major),
// r its solution. False where it is singular.
bool dense_solve(std::vector<double> &m, std::vector<double> &r, size_t k, size_t c) {
	for (size_t col = 0; col < k; ++col) {
		size_t pivot = col;
		for (size_t row = col + 1; row < k; ++row) {
			if (std::fabs(m[row * k + col]) > std::fabs(m[pivot * k + col])) {
				pivot = row;
			}
		}
		if (!(m[pivot * k + col] != 0.0)) {
			return false;
		}
		if (pivot != col) {
			for (size_t j = 0; j < k; ++j) {
				std::swap(m[pivot * k + j], m[col * k + j]);
			}
			for (size_t j = 0; j < c; ++j) {
				std::swap(r[pivot * c + j], r[col * c + j]);
			}
		}
		for (size_t row = col + 1; row < k; ++row) {
			const double w = m[row * k + col] / m[col * k + col];
			if (w == 0.0) {
				continue;
			}
			for (size_t j = col; j < k; ++j) {
				m[row * k + j] -= w * m[col * k + j];
			}
			for (size_t j = 0; j < c; ++j) {
				r[row * c + j] -= w * r[col * c + j];
			}
		}
	}
	for (size_t col = k; col-- > 0;) {
		for (size_t j = 0; j < c; ++j) {
			double v = r[col * c + j];
			for (size_t q = col + 1; q < k; ++q) {
				v -= m[col * k + q] * r[q * c + j];
			}
			r[col * c + j] = v / m[col * k + col];
		}
	}
	return true;
}

// (Stage 452) An ion of a column, for its implicit step: its charge, each gap's D A / dz (nought where it crosses none)
// and drift (Stage 444's), its amounts as the step begins (mol), and an amount to measure it by (its mean a cell)
struct IonLaw {
	double z = 0.0, ref = 0.0;
	std::vector<double> g, phi, start;
};

// (Stage 452, GAME_SPEC §6 "What is dissolved in a field") A column's ions in one backward Euler step together with each
// gap's no-current field: unknowns each cell's amounts and each gap's field (F (phi_lower - phi_upper) / RT), equations
// each ion's step in each cell and each gap's sum z J nought; block-tridiagonal, by Newton's (12 rounds at most, from
// `field` as given: the start's) and block Thomas's algorithm. `volume` each cell's solution (m3), `ohm` each gap's
// sum z^2 G c at the start (its current's scale; nought: a gap no ion crosses, its field nought). `field` the gaps'
// fields found; `down` each ion's moves down each gap in dt (mol). False where it did not converge.
bool ions_step(const std::vector<IonLaw> &ions, const std::vector<double> &volume, const std::vector<double> &ohm, double dt, std::vector<double> &field,
		std::vector<std::vector<double>> &down) {
	const size_t n = volume.size(), m = ions.size(), k = m + 1;
	if (n < 2 || m == 0 || field.size() + 1 != n) {
		return false;
	}
	field.push_back(0.0); // (the last cell's: no gap under it, its row's unknown held at nought)
	std::vector<double> amount(m * n);
	for (size_t q = 0; q < m; ++q) {
		for (size_t i = 0; i < n; ++i) {
			amount[q * n + i] = ions[q].start[i];
		}
	}
	const auto conc = [&](size_t q, size_t i) { return volume[i] > 0.0 ? amount[q * n + i] / volume[i] : 0.0; };
	// an ion's flux down gap i, and its slopes in the amounts over and under it and in the gap's field
	struct Flux {
		double j = 0.0, over = 0.0, under = 0.0, by_field = 0.0;
	};
	const auto flux = [&](size_t q, size_t i) {
		Flux f;
		const double g = ions[q].g[i];
		if (!(g > 0.0)) {
			return f;
		}
		const double x = ions[q].phi[i] - ions[q].z * field[i], cu = conc(q, i), cl = conc(q, i + 1);
		const double bu = bernoulli(-x), bl = bernoulli(x);
		f.j = g * (bu * cu - bl * cl);
		f.over = g * bu / volume[i];
		f.under = -g * bl / volume[i + 1];
		f.by_field = ions[q].z * g * (bernoulli_slope(-x) * cu + bernoulli_slope(x) * cl);
		return f;
	};
	std::vector<double> lower(n * k * k), mid(n * k * k), upper(n * k * k), rhs(n * k), sideways(n * k * k), carried(n * k), delta(n * k);
	std::vector<Flux> fl(m * n);
	bool done = false;
	for (int round = 0; round < 12 && !done; ++round) {
		std::fill(lower.begin(), lower.end(), 0.0);
		std::fill(mid.begin(), mid.end(), 0.0);
		std::fill(upper.begin(), upper.end(), 0.0);
		for (size_t q = 0; q < m; ++q) {
			for (size_t i = 0; i + 1 < n; ++i) {
				fl[q * n + i] = flux(q, i);
			}
		}
		for (size_t i = 0; i < n; ++i) {
			double *lo = &lower[i * k * k], *mi = &mid[i * k * k], *up = &upper[i * k * k];
			for (size_t q = 0; q < m; ++q) {
				const double ref = ions[q].ref;
				double f = amount[q * n + i] - ions[q].start[i];
				mi[q * k + q] = 1.0;
				if (i > 0) {
					const Flux &a = fl[q * n + i - 1];
					f -= dt * a.j;
					lo[q * k + q] = -dt * a.over;
					mi[q * k + q] -= dt * a.under;
					lo[q * k + m] = -dt * a.by_field / ref;
				}
				if (i + 1 < n) {
					const Flux &b = fl[q * n + i];
					f += dt * b.j;
					mi[q * k + q] += dt * b.over;
					up[q * k + q] = dt * b.under;
					mi[q * k + m] = dt * b.by_field / ref;
				}
				rhs[i * k + q] = -f / ref;
			}
			if (i + 1 < n && ohm[i] > 0.0) {
				double current = 0.0, slope = 0.0;
				for (size_t q = 0; q < m; ++q) {
					const Flux &b = fl[q * n + i];
					current += ions[q].z * b.j;
					slope += ions[q].z * b.by_field;
					mi[m * k + q] = ions[q].z * b.over * ions[q].ref / ohm[i];
					up[m * k + q] = ions[q].z * b.under * ions[q].ref / ohm[i];
				}
				mi[m * k + m] = slope / ohm[i];
				rhs[i * k + m] = -current / ohm[i];
			} else {
				mi[m * k + m] = 1.0;
				rhs[i * k + m] = -field[i];
			}
		}
		// block Thomas: forward, each block's sideways (its inverse times the block over it) and its carried right side
		std::vector<double> block(k * k), sides(k * (k + 1));
		for (size_t i = 0; i < n; ++i) {
			std::copy(mid.begin() + static_cast<std::ptrdiff_t>(i * k * k), mid.begin() + static_cast<std::ptrdiff_t>((i + 1) * k * k), block.begin());
			for (size_t r = 0; r < k; ++r) {
				for (size_t c = 0; c < k; ++c) {
					sides[r * (k + 1) + c] = i + 1 < n ? upper[i * k * k + r * k + c] : 0.0;
				}
				sides[r * (k + 1) + k] = rhs[i * k + r];
			}
			if (i > 0) {
				const double *lo = &lower[i * k * k], *x = &sideways[(i - 1) * k * k], *w = &carried[(i - 1) * k];
				for (size_t r = 0; r < k; ++r) {
					for (size_t t = 0; t < k; ++t) {
						const double l = lo[r * k + t];
						if (l == 0.0) {
							continue;
						}
						for (size_t c = 0; c < k; ++c) {
							block[r * k + c] -= l * x[t * k + c];
						}
						sides[r * (k + 1) + k] -= l * w[t];
					}
				}
			}
			if (!dense_solve(block, sides, k, k + 1)) {
				field.pop_back();
				return false;
			}
			for (size_t r = 0; r < k; ++r) {
				for (size_t c = 0; c < k; ++c) {
					sideways[i * k * k + r * k + c] = sides[r * (k + 1) + c];
				}
				carried[i * k + r] = sides[r * (k + 1) + k];
			}
		}
		for (size_t i = n; i-- > 0;) {
			for (size_t r = 0; r < k; ++r) {
				double v = carried[i * k + r];
				if (i + 1 < n) {
					for (size_t c = 0; c < k; ++c) {
						v -= sideways[i * k * k + r * k + c] * delta[(i + 1) * k + c];
					}
				}
				delta[i * k + r] = v;
			}
		}
		double most = 0.0;
		for (size_t i = 0; i < n; ++i) {
			for (size_t q = 0; q < m; ++q) {
				amount[q * n + i] += delta[i * k + q] * ions[q].ref;
				most = std::max(most, std::fabs(delta[i * k + q]));
			}
			field[i] += delta[i * k + m];
			most = std::max(most, std::fabs(delta[i * k + m]));
		}
		if (!(most == most) || !(most < 1e300)) {
			field.pop_back();
			return false;
		}
		done = most < 1e-12;
	}
	field.pop_back();
	if (!done) {
		return false;
	}
	down.assign(m, std::vector<double>(n - 1, 0.0));
	for (size_t q = 0; q < m; ++q) {
		for (size_t i = 0; i + 1 < n; ++i) {
			down[q][i] = dt * flux(q, i).j;
		}
	}
	return true;
}

} // namespace

double Simulation::sedimentation_potential(CellId top) {
	find_columns();
	const SpeciesTable &table = world_.species();
	const size_t species_n = static_cast<size_t>(table.species_count());
	std::vector<double> flux(species_n), d_of(species_n), drift(species_n);
	std::vector<char> scaled(species_n);
	std::vector<SpeciesAmount> down, up;
	for (const Column &col : columns_) {
		if (col.top != top || !(world_.meta(col.top).column_area > 0.0)) {
			continue;
		}
		const bool sediments = !world_.ideal(Ideal::Sedimentation, col.top);
		const Levels at = levels_of(world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, [this](CellId c, double t) { return column_m3(c, t); }, col.share);
		std::vector<double> rho(col.cells.size(), 0.0);
		for (size_t i = 0; i < col.cells.size(); ++i) {
			const double k = column_kelvin(col.cells[i]) > 0.0 ? column_kelvin(col.cells[i]) : T0;
			if (!(solution_m3(table, world_.snapshot_cell(col.cells[i]), k) > 0.0) || !liquid_density(table, world_.snapshot_cell(col.cells[i]), k, rho[i])) {
				rho[i] = 0.0;
			}
		}
		const std::vector<double> heads = mean_heads(world_.meta(col.top), at, rho);
		double volts = 0.0;
		// (Stage 1041) within each layer, the field that holds its ions together over its height (a field-ordered layer is one)
		for (size_t i = 0; i < col.cells.size() && sediments; ++i) {
			const CellState &c = world_.snapshot_cell(col.cells[i]);
			const double k = column_kelvin(col.cells[i]) > 0.0 ? column_kelvin(col.cells[i]) : T0, v = solution_m3(table, c, k);
			if (v > 0.0) {
				volts += ions_held(table, c, k, v, field_at(world_.meta(col.top), at.top[0] - at.middle[i])) * at.thick(i) * GAS_CONSTANT * k / FARADAY;
			}
		}
		for (size_t i = 0; i + 1 < col.cells.size(); ++i) {
			const CellState &u = world_.snapshot_cell(col.cells[i]), &l = world_.snapshot_cell(col.cells[i + 1]);
			const double ku = column_kelvin(col.cells[i]) > 0.0 ? column_kelvin(col.cells[i]) : T0, kl = column_kelvin(col.cells[i + 1]) > 0.0 ? column_kelvin(col.cells[i + 1]) : T0;
			const double vu = solution_m3(table, u, ku), vl = solution_m3(table, l, kl), dz = at.middle[i] - at.middle[i + 1];
			double ru = 0.0, rl = 0.0;
			if (!(vu > 0.0) || !(vl > 0.0) || !(dz > 0.0) || !liquid_density(table, u, ku, ru) || !liquid_density(table, l, kl, rl) || liquids_apart(table, u, l)) {
				continue;
			}
			DriftTerms tu, tl;
			drift_terms(table, u, ku, vu, tu, { &l });
			drift_terms(table, l, kl, vl, tl, { &u });
			const double hu = 0.5 * at.thick(i), hl = 0.5 * at.thick(i + 1), t = 0.5 * (ku + kl);
			const double mean_rho = (ru * hu + rl * hl) / (hu + hl);
			const double weight = sediments ? field_at(world_.meta(col.top), at.top[0] - 0.5 * (at.middle[i] + at.middle[i + 1])) * dz / (GAS_CONSTANT * t) : 0.0;
			drift_down(table, u, l, tu, tl, mean_rho, weight, sediments ? 0.5 * (heads[i] + heads[i + 1]) / (GAS_CONSTANT * t) : 0.0, drift);
			double field = 0.0;
			diffusion_moves(table, u, l, vu, vl, dz, at.across[i], t, step_seconds_, flux, scaled, d_of, down, up, -1.0, 0.0, {}, &drift, &field);
			volts += field * GAS_CONSTANT * t / FARADAY;
		}
		return volts;
	}
	return 0.0;
}

void Simulation::stratify(const Column &col) {
	const SpeciesTable &table = world_.species();
	const size_t n = col.cells.size();
	const int64_t ends = world_.ticks() + step_ticks_;
	if (n < 2) {
		return;
	}
	// (Stage 426) its potential energy as its process begins, and what its cells' matter was then
	const bool weighs = world_.thermal() && world_.gravity_cell().index >= 0;
	double surface = -1.0;
	const double weight_before = weighs ? column_potential(col, surface) : 0.0, warmth = weighs ? column_warmth(col) : 0.0;
	// (Stage 444) M9 off: what is dissolved weighs nothing in the column's ledger (the field pulls on none of it), so what its
	// diffusion and the merging of two layers alike in it change of the column's potential energy is no work of gravity's
	const bool sediments = !world_.ideal(Ideal::Sedimentation, col.top);
	double unweighed = 0.0;
	// (Stage 444) whether a layer of it overturns this step (its layers' profiles from uniform again)
	bool stirs_it = false;
	std::vector<uint64_t> revisions;
	if (weighs) {
		revisions.reserve(n);
		for (const CellId c : col.cells) {
			revisions.push_back(world_.matter_revision(c));
		}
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
		Energy energy = enthalpy_carried(table, state(from), amounts, at_kelvin); // (Stage 341: each species' own excess in its giver)
		moved_m3 = 0.0;
		if (pressed) {
			const double pressure = thermal(col.cells[from]).pressure, over = pressure - world_.room_pressure(); // (its top's own; a layer's where it stands)
			moved_m3 = volume_at(table, amounts, at_kelvin, pressure, world_.room_pressure());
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
	// (Stage 909, GAME_SPEC §6 "A front between two layers") each place's layer by where the step found it: the run of the
	// step's first places it holds (lo..hi: an alike merge's), none, or one made in the step. A link's front ages only where
	// the same two layers stayed neighbours; a merge's outer links keep theirs
	enum class Was : uint8_t { None, Run, Made };
	struct Who {
		int lo = 0, hi = 0;
		Was was = Was::None;
		bool operator==(const Who &) const = default;
	};
	std::vector<double> ages(n - 1); // each link's as the step begins
	std::vector<std::vector<FrontUse>> fronts(n - 1); // (Stage 1045) and what has reacted in its front
	for (size_t i = 0; i + 1 < n; ++i) {
		ages[i] = world_.edges()[static_cast<size_t>(col.up[i].index)].age;
		fronts[i] = world_.edges()[static_cast<size_t>(col.up[i].index)].front;
	}
	std::vector<Who> who(n);
	for (size_t i = 0; i < n; ++i) {
		who[i] = empty(state(i)) ? Who{} : Who{ static_cast<int>(i), static_cast<int>(i), Was::Run };
	}
	int made = -1; // each layer made its own mark (below nought)
	const auto fresh = [&](size_t i) {
		who[i] = Who{ made, made, Was::Made };
		--made;
	};
	bool overturning = false; // the merge under way is an overturn: the merged layer's fronts are made again
	// all of `from` into `to`: moved where `to` was empty, else the two one
	const auto merge_into = [&](size_t to, size_t from) {
		const Who b = who[from];
		who[from] = Who{};
		Who &a = who[to];
		if (a.was == Was::None) {
			a = b;
		} else if (b.was != Was::None) {
			if (overturning || a.was != Was::Run || b.was != Was::Run) {
				fresh(to);
			} else {
				a = Who{ std::min(a.lo, b.lo), std::max(a.hi, b.hi), Was::Run };
			}
		}
	};
	// a place that came to hold something by a part of another's (a parting's, a parcel's) holds a layer made; one emptied, none
	const auto sync = [&] {
		for (size_t i = 0; i < n; ++i) {
			if (who[i].was == Was::None && !empty(state(i))) {
				fresh(i);
			} else if (who[i].was != Was::None && empty(state(i))) {
				who[i] = Who{};
			}
		}
	};
	// what of a cell is of these phases (never its wall), with its enthalpy at its temperature; of its solids (Stage
	// 71) those that sink into the layer `to`'s liquid (any out of a layer with none), or those that float on it
	const auto move = [&](size_t from, size_t to, PhaseMask phases, double share, Solids which = Solids::All, const std::vector<int32_t> *kept = nullptr) {
		const CellState &c = state(from);
		const double rho_to = which == Solids::All ? 0.0 : density_of(to);
		const bool held_up = holds(table, c, Phase::Liquid);
		std::vector<SpeciesAmount> amounts;
		for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (d.phase == Phase::Solid && which != Solids::All) {
				const bool lighter = solid_density(SpeciesId{ static_cast<int32_t>(s) }) < rho_to;
				if (which == Solids::Sinking ? held_up && lighter : !lighter) {
					continue;
				}
			}
			if (kept != nullptr && std::find(kept->begin(), kept->end(), static_cast<int32_t>(s)) != kept->end()) {
				continue; // (Stage 1192) a vapour its layer condenses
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
			if (every) {
				merge_into(to, from); // (Stage 909)
			}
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
	// (Stage 1041, GAME_SPEC §18 CC1) its count of layer cells, each change of it recorded with what made it
	int32_t layers_now = layer_cells(col.top);
	const auto layers_by = [&](LayeredBy why) { layers_now = note_layers(col.top, layers_now, why); };
	// gas rises, from the bottom up. (Stage 1192, GAME_SPEC §11) A vapour stops in the first liquid layer under its boiling
	// point, its vapour pressure there (its liquid's activity in the layer) short of the layer's pressure: its bubbles
	// collapse within millimetres of a kelvin's subcooling (Chen and Mayinger 1992, the lab's bubbles), and the layer's
	// settling condenses it, its liquid and its latent heat the layer's. A boiling lower layer's steam passed every cooler
	// layer over it to the top in one pass, warming none (the user's two layers, 2026-12-24)
	std::vector<int32_t> condenses;
	std::vector<double> rose(n, 0.0); // (Stage 1192) mol of gas each liquid layer passed up across the interface over it
	for (size_t i = n - 1; i >= 1; --i) {
		const CellState &here = state(i);
		if (!holds(table, here, Phase::Gas)) {
			continue;
		}
		condenses.clear();
		if (i + 1 < n && liquid(i)) { // (what a layer made itself rises: its own boiling is its settling's)
			const Thermal &t = thermal(col.cells[i]);
			const double pa = t.defined && t.pressure > 0.0 ? t.pressure : world_.meta(col.top).room;
			for (size_t g = here.amount.first(); g < here.amount.size(); g = here.amount.after(g)) {
				const SpeciesId vapour{ static_cast<int32_t>(g) }, its = table.liquid_of(vapour);
				if (here.amount[g] <= 0 || table.species(vapour).phase != Phase::Gas || its.index < 0 || here.amount[static_cast<size_t>(its.index)] <= 0 || !t.defined) {
					continue;
				}
				const Term terms[] = { Term{ its, -1 }, Term{ vapour, 1 } };
				const double holds_at = saturation_fraction(table, terms, t.temperature, pa, &world_.meta(col.cells[i])) * activity(table, here, its, &world_.meta(col.cells[i]));
				if (holds_at < 1.0 - SUBCOOLED_SHARE) {
					condenses.push_back(vapour.index);
				}
			}
		}
		if (liquid(i) && liquid(i - 1)) {
			for (size_t g = here.amount.first(); g < here.amount.size(); g = here.amount.after(g)) {
				const bool kept = std::find(condenses.begin(), condenses.end(), static_cast<int32_t>(g)) != condenses.end();
				if (here.amount[g] > 0 && table.species(SpeciesId{ static_cast<int32_t>(g) }).phase == Phase::Gas && !table.species(SpeciesId{ static_cast<int32_t>(g) }).wall && !kept) {
					rose[i] += static_cast<double>(here.amount[g]) * MOL_PER_QUANTUM;
				}
			}
		}
		move(i, i - 1, gas, 1.0, Solids::All, condenses.empty() ? nullptr : &condenses);
	}
	// (Stage 1192, GAME_SPEC §6 Mixed by work) Bubbles stir: gas rising through a liquid layer of height h does rho g V h of
	// work on it (a bubble column's power input, P / V = rho g u_G: Deckwer 1992, Bubble Column Reactors), each layer a
	// gas crosses an interface out of and the one over it (the top's own gas crosses none). Spent as a stirrer's turning
	// is, its power a stirrer's (below: MIXING_EFFICIENCY of it, as fast as Grenville's blend time lets it, the gas a stirrer
	// as wide as the column); the layers' fronts made again (Stage 909)
	double bubbled = 0.0;
	struct Eddy { // (Stage 1380) the gas's dispersion across the interface under a layer, m^2/s, and the two it was between
		Who over, under;
		double k = 0.0;
		double drift_m3 = 0.0; // (Stage 1666) the liquid of the lower its gas carries across with it (Darwin's drift)
	};
	std::vector<Eddy> eddy(n);
	if (!world_.ideal(Ideal::Bubbling, col.top) && std::any_of(rose.begin(), rose.end(), [](double m) { return m > 0.0; })) { // (Stage 270: M off, none)
		const Levels at = levels_of(world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, [this](CellId c, double t) { return column_m3(c, t); }, col.share);
		const auto work = [&](size_t k, double mol) {
			double d = 0.0;
			const Thermal &t = thermal(col.cells[k]);
			const double pa = t.defined && t.pressure > 0.0 ? t.pressure : world_.meta(col.top).room;
			if (!(mol > 0.0) || !t.defined || !(pa > 0.0) || !liquid_density(table, state(k), kelvin(k), d)) {
				return 0.0;
			}
			return field_at(world_.meta(col.top), at.top[0] - at.middle[k]) * d * (mol * GAS_CONSTANT * t.temperature / pa) * at.thick(k);
		};
		for (size_t k = 1; k < n; ++k) {
			bubbled += work(k, rose[k]);
		}
		bubbled += work(0, rose[1]);
		// (Stage 1380, GAME_SPEC §6 A front between two layers) the gas crossing an interface disperses the liquid about it:
		// a bubble column's axial dispersion at its superficial velocity there (Kato and Nishiwaki's), no more than its work
		// in the two layers pays for in the front's widening (an erf front's potential energy over a sharp step's, g drho
		// s^2 / 2 a square metre, s^2 its variance: d s^2 / dt = 2 K, so K = MIXING_EFFICIENCY u_G sum(rho h) / drho)
		for (size_t p = 0; p + 1 < n; ++p) {
			const Thermal &gas_t = thermal(col.cells[p + 1]);
			const double gas_pa = gas_t.defined && gas_t.pressure > 0.0 ? gas_t.pressure : world_.meta(col.top).room;
			double rho_over = 0.0, rho_under = 0.0;
			if (!(rose[p + 1] > 0.0) || !gas_t.defined || !(gas_pa > 0.0) || !liquid(p) || !liquid(p + 1) || !liquid_density(table, state(p), kelvin(p), rho_over) ||
					!liquid_density(table, state(p + 1), kelvin(p + 1), rho_under)) {
				continue;
			}
			const double across_m2 = column_area(world_.meta(col.top), at.top[p + 1]) * col.share;
			if (!(across_m2 > 0.0)) {
				continue;
			}
			const double u_gas = rose[p + 1] * GAS_CONSTANT * gas_t.temperature / gas_pa / (across_m2 * step_seconds_);
			const double paid = rho_under > rho_over ? MIXING_EFFICIENCY * u_gas * (rho_over * at.thick(p) + rho_under * at.thick(p + 1)) / (rho_under - rho_over) : std::numeric_limits<double>::infinity();
			eddy[p] = Eddy{ who[p], who[p + 1], std::min(axial_dispersion(u_gas, 2.0 * std::sqrt(across_m2 / 3.14159265358979323846)), paid),
				bubble_drift(rose[p + 1] * GAS_CONSTANT * gas_t.temperature / gas_pa) };
		}
	}
	// the layers in use stay together under the top: one with no liquid over it rises into that place. (Stage 532) Into
	// one that is dry, too, solids alone, and a dry one into the liquid over it: films that froze are no layers of their
	// own. (Stage 112) A
	// split vessel's top holds none: its sides' layers stay under it, and what comes into it is shared out (`sideways`)
	const bool split = col.share < 1.0;
	const auto close_up = [&] {
		for (bool again = true; again;) {
			again = false;
			for (size_t i = split ? 2 : 1; i < n; ++i) {
				if (!empty(state(i)) && (!liquid(i - 1) || !liquid(i))) {
					move(i, i - 1, PHASES_ALL & ~gas, 1.0);
					again = true;
				}
			}
		}
	};
	close_up();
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
	// (Stage 532) a layer whose last liquid froze is all solid: it sank or rose whole, and the layers under it close up
	close_up();
	layers_by(LayeredBy::Phase); // (Stage 1041: what froze, sank or rose)
	// layers merge where the lower is the lighter, or where two are alike (Stage 909: a steep step beside them or not: no
	// thin layers resolve it)
	// (Stage 99) two layers whose liquids together would be two liquids meet at a boundary: no gradient to resolve, and
	// nothing a stirrer's work exchanges
	const auto boundary = [&](size_t i) { // between i and i + 1
		return i + 1 < n && liquid(i) && liquid(i + 1) && apart(table, state(i), state(i + 1));
	};
	const size_t first = split ? 1 : 0; // (Stage 112: a split vessel's film merges with neither side's layer)
	// (Stage 270, M1 off) well mixed: two layers merge wherever their liquids mix, whatever their contrast
	const bool mixed = world_.ideal(Ideal::Mixed, col.top);
	// (Stage 532) a layer whose liquid is no molecule deep is no layer (`parting`): it and its neighbour are one, whatever
	// their liquids. A plug's last melt so stays with the dew on it, which freezes onto it
	const auto film = [&](size_t i) {
		const double m3 = column_m3(col.cells[i], volume_kelvin(i));
		return !(m3 > NO_FILM) && !(m3 > column_breadth(col) * MOLECULE);
	};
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
			const bool alike = contrast(table, state(i), kelvin(i), state(i + 1), kelvin(i + 1)) < MERGE_BELOW;
			const bool thin = film(i) || film(i + 1);
			if (overturns || alike || thin || (mixed && !boundary(i))) {
				stirs_it = stirs_it || overturns; // (Stage 444) an overturn mixes its column
				const bool weightless = weighs && !sediments && alike && !overturns && !(mixed && !boundary(i));
				const double from = weightless ? column_potential(col, surface) : 0.0;
				overturning = overturns; // (Stage 909: an overturn's fronts made again, an alike merge's outer ones kept)
				move(i + 1, i, PHASES_ALL, 1.0);
				overturning = false;
				// the layers under it rise a place
				for (size_t k = i + 2; k < n; ++k) {
					if (!empty(state(k))) {
						move(k, k - 1, PHASES_ALL, 1.0);
					}
				}
				if (weightless) {
					unweighed += from - column_potential(col, surface);
				}
				merged = true;
			}
		}
		if (!merged) {
			break;
		}
	}
	layers_by(LayeredBy::Merge); // (Stage 1041: an overturn's, two alike's)
	// Mixed by work (Stage 49, Stage 51): of the work a stirrer's turning or a pour's stream dissipates in the column,
	// MIXING_EFFICIENCY raises its potential energy. Two layers that exchange a volume v (each mixed as it lands) raise
	// it by g (rho_lower - rho_upper) v d, d the distance between their middles; at V_u V_l / (V_u + V_l) they are one,
	// and merge. The work is spent at one interface after another, from the bottom up (a stirrer stands on the floor)
	// or from the top down (a stream lands on the surface): where it pays for less, the two exchange what it pays for,
	// and the work is spent.
	const double area_m2 = world_.meta(col.top).column_area;
	// (Stage 427) the work beyond the additive volumes' of exchanging p m^3 between layers i and i + 1 (a merge where
	// p is the whole), J: each layer's change of volume of mixing over the column's area lifts its own mass by half of
	// it and what lies above it by all of it
	const auto mixing_work = [&](size_t i, double p, double whole, double vu, double vl, double up, double down, double field) {
		if (!(p > 0.0) || !(area_m2 > 0.0)) {
			return 0.0;
		}
		const CellState &u = state(i), &l = state(i + 1);
		const double tu = volume_kelvin(i), tl = volume_kelvin(i + 1);
		double above = 0.0; // kg over the upper layer
		for (size_t k = 0; k < i; ++k) {
			double d = 0.0;
			const double v = solution_m3(table, state(k), volume_kelvin(k));
			if (v > 0.0 && liquid_density(table, state(k), kelvin(k), d)) {
				above += d * v;
			}
		}
		const double mu = up * vu, ml = down * vl;
		if (p >= whole) {
			CellState joined = u;
			l.amount.each([&](size_t s, int64_t held) { joined.amount[s] += held; });
			const double shrink = volume_of_mixing(table, joined, tu) - volume_of_mixing(table, u, tu) - volume_of_mixing(table, l, tl);
			return shrink == 0.0 ? 0.0 : field * (0.5 * (mu + ml) + above) * shrink / area_m2;
		}
		const PhaseMask wet = phase_bit(Phase::Liquid) | phase_bit(Phase::Aqueous);
		CellState pu = u, pl = l, u2 = u, l2 = l;
		for (size_t s = either_from(u.amount, l.amount, 0); s < u.amount.size(); s = either_from(u.amount, l.amount, s + 1)) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			const bool moves = !d.wall && (wet & phase_bit(d.phase)) != 0;
			pu.amount[s] = moves ? static_cast<int64_t>(static_cast<double>(u.amount[s]) * (p / vu)) : 0;
			pl.amount[s] = moves ? static_cast<int64_t>(static_cast<double>(l.amount[s]) * (p / vl)) : 0;
			u2.amount[s] += pl.amount[s] - pu.amount[s];
			l2.amount[s] += pu.amount[s] - pl.amount[s];
		}
		const double of_pu = volume_of_mixing(table, pu, tu), of_pl = volume_of_mixing(table, pl, tl);
		const double du = volume_of_mixing(table, u2, tu) - volume_of_mixing(table, u, tu) + of_pu - of_pl;
		const double dl = volume_of_mixing(table, l2, tl) - volume_of_mixing(table, l, tl) + of_pl - of_pu;
		return du == 0.0 && dl == 0.0 ? 0.0 : field * ((0.5 * ml + mu + above) * dl + (0.5 * mu + above) * du) / area_m2;
	};
	const auto mix = [&](double budget, bool from_top) {
		for (size_t guard = 0; budget > 0.0 && area_m2 > 0.0 && guard < 2 * n; ++guard) {
			size_t i = n; // the interface: between i and i + 1, both liquid
			for (size_t k = 0; k + 1 < n; ++k) {
				const size_t at = from_top ? k : n - 2 - k;
				if (at >= first && liquid(at) && liquid(at + 1) && !boundary(at)) { // (Stage 99: each liquid stirred in itself)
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
			const Levels at = levels_of(world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, [this](CellId c, double t) { return column_m3(c, t); }, col.share);
			// J a m^3 exchanged: (Stage 420) the field at the depth between the two middles (exact for one linear in depth)
			const double field = field_at(world_.meta(col.top), at.top[0] - 0.5 * (at.middle[i] + at.middle[i + 1]));
			double per_m3 = field * (down > up ? down - up : 0.0) * (at.middle[i] - at.middle[i + 1]);
			// (Stage 427, GAME_SPEC §10 Volumes that mix) what is exchanged takes another volume in its new layer: each
			// layer thickens or thins by its change of volume of mixing, lifting or lowering its own mass by half of it and
			// all above by the whole. At the exchange the work would pay for alone (or the whole), once over: nought where
			// nothing mixes, the same bits
			if (per_m3 > 0.0) {
				const double p = std::min(budget / per_m3, whole);
				const double extra = mixing_work(i, p, whole, vu, vl, up, down, field) / p;
				if (extra != 0.0) {
					per_m3 = std::max(per_m3 + extra, 0.0);
				}
			}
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
				for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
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
	// (Stage 697, GAME_SPEC §6 Blending) Stirred, a column blends in time: each run of layers whose liquids mix (no
	// boundary between them) goes the share `most` of the way to one this step, every layer at once (Grenville's time is
	// the whole vessel's, however finely a gradient is cut), and no further than the work pays. Its largest layer
	// is the hub the eddies pass through: each other layer k exchanges with it the volume that takes the two that share
	// of the way to one, f V_k V_hub / (V_k + V_hub), its own liquid and what is dissolved in it there and as much of the
	// hub's, mixed, back; each parcel goes along the column's edges carrying
	// the energy it left with, so the layers it passes are as they were. Runs from the bottom up (the stirrer stands on
	// the floor); the most share any went, back
	const auto blend = [&](double budget, double most) {
		double went = 0.0;
		if (!(area_m2 > 0.0)) {
			return went;
		}
		const PhaseMask wet = phase_bit(Phase::Liquid) | phase_bit(Phase::Aqueous);
		struct Parcel {
			size_t from = 0, to = 0;
			std::vector<SpeciesAmount> amounts;
			Energy energy{};
			double m3 = 0.0;
		};
		const auto share_of = [&](size_t from, double share) {
			std::vector<SpeciesAmount> amounts;
			const CellState &c = state(from);
			for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
				const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
				const auto q = static_cast<int64_t>(static_cast<double>(c.amount[s]) * share);
				if (c.amount[s] > 0 && !d.wall && (wet & phase_bit(d.phase)) != 0 && q > 0) {
					amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
				}
			}
			return amounts;
		};
		const auto route = [&](const Parcel &p) { // hop by hop, the same amounts and energy at every hop
			for (size_t at = p.from; at != p.to;) {
				const size_t next = p.to > at ? at + 1 : at - 1;
				const Refusal refused = transfer(col.up[std::min(at, next)], col.cells[at], p.amounts, p.energy);
				CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
				moved_with(at, next, p.m3);
				at = next;
			}
		};
		for (size_t i = n; i-- > first;) {
			if (!liquid(i)) {
				continue;
			}
			size_t lo = i;
			while (lo > first && liquid(lo - 1) && !boundary(lo - 1)) {
				--lo;
			}
			const size_t hi = i;
			i = lo;
			if (lo == hi) {
				continue;
			}
			std::vector<double> v(hi + 1, 0.0), m(hi + 1, 0.0);
			bool known = true;
			size_t hub = lo;
			for (size_t k = lo; k <= hi && known; ++k) {
				double d = 0.0;
				v[k] = solution_m3(table, state(k), volume_kelvin(k));
				known = v[k] > 0.0 && liquid_density(table, state(k), kelvin(k), d);
				m[k] = d * v[k];
				hub = v[k] > v[hub] ? k : hub;
			}
			if (!known) {
				continue;
			}
			const Levels at = levels_of(world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, [this](CellId c, double t) { return column_m3(c, t); }, col.share);
			const double field = field_at(world_.meta(col.top), at.top[0] - 0.5 * (at.middle[lo] + at.middle[hi]));
			// J the exchanges take at f = 1 (their volumes the share's: the work goes as f): each one's density across the
			// heights it crosses, g q_k (rho_hub - rho_k) (z_k - z_hub)
			double whole_j = 0.0;
			for (size_t k = lo; k <= hi; ++k) {
				whole_j += k == hub ? 0.0 : v[k] * v[hub] / (v[k] + v[hub]) * (m[hub] / v[hub] - m[k] / v[k]) * field * (at.middle[k] - at.middle[hub]);
			}
			double f = most;
			if (whole_j > 0.0) {
				f = std::min(f, budget / whole_j);
				budget -= f * whole_j;
			}
			if (!(f > 0.0)) {
				continue;
			}
			went = std::max(went, f);
			// to the hub: each parcel made from its layer as the step left it, before any moves
			std::vector<Parcel> in;
			for (size_t k = lo; k <= hi; ++k) {
				Parcel p{ k, hub, share_of(k, f * v[hub] / (v[k] + v[hub])), Energy{}, 0.0 };
				if (k != hub && !p.amounts.empty()) {
					p.energy = carried_from(k, p.amounts, kelvin(k));
					p.m3 = moved_m3;
					in.push_back(std::move(p));
				}
			}
			for (const Parcel &p : in) {
				route(p);
			}
			// and back, of the hub as it is now (its temperature read again: what came in warmed or cooled it)
			const Thermal now = thermal_state(table, state(hub), hub == 0 ? &world_.meta(col.cells[hub]) : &world_.open_meta());
			const double hub_v = solution_m3(table, state(hub), now.defined ? now.temperature : volume_kelvin(hub));
			if (!now.defined || !(hub_v > 0.0)) {
				continue;
			}
			std::vector<Parcel> out;
			for (size_t k = lo; k <= hi; ++k) {
				if (k == hub) {
					continue;
				}
				Parcel p{ hub, k, share_of(hub, std::min(f * v[k] * v[hub] / (v[k] + v[hub]) / hub_v, 1.0)), Energy{}, 0.0 };
				if (!p.amounts.empty()) {
					p.energy = carried_from(hub, p.amounts, now.temperature);
					p.m3 = moved_m3;
					out.push_back(std::move(p));
				}
			}
			for (const Parcel &p : out) {
				route(p);
			}
		}
		return went;
	};
	// (Stage 560) a share of a liquid in layer `from`, with its share of what that liquid dissolves
	const auto part_of_it = [&](size_t from, const CellState &of, double share) {
		std::vector<SpeciesAmount> out;
		bool ions = false;
		for (size_t s = of.amount.first(); s < of.amount.size(); s = of.amount.after(s)) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (d.wall || (d.phase != Phase::Liquid && d.phase != Phase::Aqueous)) {
				continue;
			}
			const int64_t q = std::min<int64_t>(std::llround(share * static_cast<double>(of.amount[s])), state(from).amount[s]);
			if (q > 0) {
				out.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
				ions = ions || d.phase == Phase::Aqueous;
			}
		}
		if (ions) {
			neutral_part(table, out);
			std::erase_if(out, [](const SpeciesAmount &m) { return m.amount.quanta == 0; });
		}
		return out;
	};
	const auto send = [&](size_t from, size_t to, const std::vector<SpeciesAmount> &amounts) {
		if (amounts.empty()) {
			return;
		}
		const Energy energy = carried_from(from, amounts, kelvin(from));
		const double m3 = moved_m3;
		const Refusal refused = transfer(col.up[std::min(from, to)], col.cells[from], amounts, energy);
		CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		moved_with(from, to, m3);
	};
	const auto down_a_place = [&](size_t under) { // every layer under `under` down a place, the place under it left empty
		for (size_t k = n - 1; k > under + 1; --k) {
			if (!empty(state(k - 1))) {
				move(k - 1, k, PHASES_ALL, 1.0);
			}
		}
	};
	const auto up_a_place = [&](size_t hole) { // every layer under an empty place up one
		for (size_t k = hole + 1; k < n; ++k) {
			if (!empty(state(k))) {
				move(k, k - 1, PHASES_ALL, 1.0);
			}
		}
	};
	// the layer that holds the most of two liquids (a clear one over or under it may hold a trace past the other's saturation)
	const bool soapy = !world_.ideal(Ideal::Soap, col.top); // (Stage 605: the knob M11)
	const auto cloudy = [&](TwoLiquids &two) {
		size_t at = n;
		for (size_t i = first; i < n; ++i) {
			TwoLiquids here;
			if (as_two(table, state(i), volume_kelvin(i), world_.meta(col.top).field, here, soapy) && (at == n || std::min(here.light_m3, here.dense_m3) > std::min(two.light_m3, two.dense_m3))) {
				two = std::move(here);
				at = i;
			}
		}
		return at;
	};
	// (Stage 560, GAME_SPEC §6 "Drops") Two liquids stirred or shaken hard enough are one layer, the lesser in drops in the
	// other: while the power lasts the column is one, its drops coming to the size the power breaks them to
	bool shaken = false;
	const bool parts_in_time = !split && !world_.ideal(Ideal::Parting, col.top);
	if (parts_in_time && world_.meta(col.top).stirring > 0.0 && area_m2 > 0.0) {
		CellState all;
		all.amount.assign(static_cast<size_t>(table.species_count()), 0);
		for (size_t i = 0; i < n; ++i) {
			const CellState &c = state(i);
			for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
				const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
				if (c.amount[s] > 0 && !d.wall && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
					all.amount[s] += c.amount[s];
				}
			}
		}
		const CellMeta &top = world_.meta(col.top);
		TwoLiquids two;
		if (as_two(table, all, volume_kelvin(0), top.field, two, soapy)) {
			const bool rising = top.drop > 0.0 ? !top.drops_sink : two.light_m3 <= two.dense_m3;
			const double watts_kg = top.stirring / two.kg;
			if (emulsion::broken_m(two.pair, watts_kg, rising) < emulsion::capillary_m(two.pair)) {
				// The cloud begins where the two meet and spreads into both, at its fastest through the whole in SPREAD turns of its eddies
				const double all_m3 = two.light_m3 + two.dense_m3, whole = step_seconds_ / emulsion::spread_s(watts_kg, all_m3) * all_m3; // m^3 of clear liquid a step, at its fastest
				TwoLiquids in;
				size_t at = whole < all_m3 ? cloudy(in) : n;
				if (at < n && !(top.drop > 0.0) && std::min(in.light_m3, in.dense_m3) < 1e-3 * (in.light_m3 + in.dense_m3)) {
					at = n; // (a trace past a clear liquid's saturation is no cloud)
				}
				for (size_t i = first; i + 2 < n && at == n && whole < all_m3 && empty(state(n - 1)); ++i) {
					if (liquid(i) && liquid(i + 1) && apart(table, state(i), state(i + 1))) {
						down_a_place(i);
						at = i + 1;
					}
				}
				double clear = 0.0;
				for (size_t i = first; i < n && at < n; ++i) {
					clear += i != at && liquid(i) ? column_m3(col.cells[i], volume_kelvin(i)) : 0.0;
				}
				// (its own eddies draw the clear liquid in: slower while it is small, from a tenth as fast)
				const double taken = whole * std::clamp((all_m3 - clear) / (0.2 * all_m3), 0.1, 1.0);
				if (at < n && taken < clear) {
					// one clear layer on either side of it, and of each the same share into it
					while (at >= first + 2 && liquid(at - 1) && liquid(at - 2)) {
						move(at - 1, at - 2, PHASES_ALL, 1.0);
						up_a_place(at - 1);
						--at;
					}
					while (at + 2 < n && liquid(at + 1) && liquid(at + 2)) {
						move(at + 2, at + 1, PHASES_ALL, 1.0);
						up_a_place(at + 2);
					}
					if (at > first && liquid(at - 1)) {
						send(at - 1, at, part_of_it(at - 1, state(at - 1), taken / clear));
					}
					if (at + 1 < n && liquid(at + 1)) {
						send(at + 1, at, part_of_it(at + 1, state(at + 1), taken / clear));
					}
					if (as_two(table, state(at), volume_kelvin(at), top.field, in, soapy)) {
						two.light_m3 = in.light_m3;
						two.dense_m3 = in.dense_m3;
					}
				} else {
					for (size_t i = n - 1; i >= 1; --i) {
						if (!empty(state(i))) {
							move(i, i - 1, PHASES_ALL, 1.0);
						}
					}
				}
				const double was = top.drop > 0.0 ? std::max(top.drop, top.grown) : 0.0;
				const double drop = emulsion::stirred_m(two.pair, was, watts_kg, all_m3, step_seconds_, rising);
				const double share = (rising ? two.light_m3 : two.dense_m3) / (two.light_m3 + two.dense_m3);
				const Refusal set = world_.set_drops(col.top, drop, share, 0.0, !rising);
				CHEM_ASSERT(set == Refusal::None, refusal_text(set));
				stirs_it = shaken = true;
			}
		}
	}
	layers_by(LayeredBy::Parting); // (Stage 1041: two liquids stirred into one layer of drops)
	// stirred (Stage 49): what the turning dissipates, from the bottom up
	// (Stage 697, GAME_SPEC §6 Blending) as fast as Grenville's blend time lets it: each run of layers goes 1 - (1 - h)^(dt
	// / theta) of the way to its mean this step, theta from the stirring's power, the stirrer's length, the column's width at
	// its liquid's half height and its liquid's density (M12 off, Ideal::Blended: as far as the work pays, at once)
	double cap = 1.0;
	Blended blending;
	const double watts = world_.meta(col.top).stirring * col.share + bubbled / step_seconds_; // (Stage 1192: and its bubbles')
	if (watts > 0.0 && area_m2 > 0.0 && !world_.ideal(Ideal::Blended, col.top)) {
		double held = 0.0, kg = 0.0;
		for (size_t i = 0; i < n; ++i) {
			double d = 0.0;
			const double v = liquid(i) ? solution_m3(table, state(i), volume_kelvin(i)) : 0.0;
			if (v > 0.0 && liquid_density(table, state(i), kelvin(i), d)) {
				held += v;
				kg += d * v;
			}
		}
		const CellMeta &top = world_.meta(col.top);
		const double across = column_area(top, 0.5 * column_height(top, std::min(held, top.column_volume))) * col.share;
		blending.top = col.top;
		blending.watts = watts;
		blending.stirrer = world_.meta(col.top).stirring > 0.0 ? top.stirrer : 0.0; // (Stage 1192: bubbles alone, as wide as the column)
		blending.width = across > 0.0 ? 2.0 * std::sqrt(across / 3.14159265358979323846) : 0.0; // (the circle of that area's diameter)
		blending.density = held > 0.0 ? kg / held : 0.0;
		blending.seconds = blend_seconds(blending.watts, blending.stirrer, blending.width, blending.density);
		cap = blend_share(step_seconds_, blending.seconds);
	}
	// (Stage 1192) what the bubbles raise of its potential energy is theirs, no heat of its cells': their buoyancy's work is
	// the liquid they lifted as they formed, falling back as they leave, which its ledger holds neither way (unweighed, at
	// their share of the work; a stirrer pays its own share as ever)
	const double bubbles_from = weighs && bubbled > 0.0 ? column_potential(col, surface) : 0.0;
	const double bubbles_share = bubbled > 0.0 ? bubbled / (world_.meta(col.top).stirring * step_seconds_ * col.share + bubbled) : 0.0;
	// (Stage 1666, GAME_SPEC §6 Mixed by work) Two paths, not one share. What crosses a density step with the gas is its
	// drift (bubble_drift: the lower layer's liquid in the bubbles' wake, half their volume, Darwin's), an exchange of that
	// volume between the two, its potential energy paid from the bubbles' work and never more than it; the rest of their
	// work stirs the layers they rise through, and what that takes across a step goes by the step's own law
	// (bubbles_entrain, Deardorff, Willis and Stockton's), so a weak step still gives way as before and a strong one lets
	// little more than the drift across
	double drift_j = 0.0;
	for (const Eddy &crossed : eddy) {
		size_t i = n;
		for (size_t p = 0; p + 1 < n; ++p) {
			if (crossed.drift_m3 > 0.0 && crossed.over == who[p] && crossed.under == who[p + 1] && liquid(p) && liquid(p + 1)) {
				i = p;
				break;
			}
		}
		double up = 0.0, down = 0.0;
		const double vu = i < n ? solution_m3(table, state(i), volume_kelvin(i)) : 0.0, vl = i < n ? solution_m3(table, state(i + 1), volume_kelvin(i + 1)) : 0.0;
		if (i == n || !(vu > 0.0) || !(vl > 0.0) || !liquid_density(table, state(i), kelvin(i), up) || !liquid_density(table, state(i + 1), kelvin(i + 1), down)) {
			continue;
		}
		const Levels at = levels_of(world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, [this](CellId c, double t) { return column_m3(c, t); }, col.share);
		const double field = field_at(world_.meta(col.top), at.top[0] - 0.5 * (at.middle[i] + at.middle[i + 1]));
		const double whole = vu * vl / (vu + vl);
		double q = std::min(crossed.drift_m3, whole);
		double per_m3 = field * (down > up ? down - up : 0.0) * (at.middle[i] - at.middle[i + 1]);
		if (per_m3 > 0.0 && q > 0.0) {
			per_m3 = std::max(per_m3 + mixing_work(i, q, whole, vu, vl, up, down, field) / q, 0.0);
		}
		if (per_m3 > 0.0) {
			q = std::min(q, std::max(bubbled - drift_j, 0.0) / per_m3); // (the step gains no more than the bubbles' work)
		}
		if (!(q > 0.0)) {
			continue;
		}
		drift_j += per_m3 * q;
		const PhaseMask wet = phase_bit(Phase::Liquid) | phase_bit(Phase::Aqueous);
		const double tu = kelvin(i), tl = kelvin(i + 1);
		const auto share_of = [&](size_t from, double share) {
			std::vector<SpeciesAmount> amounts;
			const CellState &c = state(from);
			for (size_t sp = c.amount.first(); sp < c.amount.size(); sp = c.amount.after(sp)) {
				const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(sp) });
				const auto part = static_cast<int64_t>(static_cast<double>(c.amount[sp]) * share);
				if (c.amount[sp] > 0 && !d.wall && (wet & phase_bit(d.phase)) != 0 && part > 0) {
					amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(sp) }, Amount{ part } });
				}
			}
			return amounts;
		};
		const std::vector<SpeciesAmount> sinks = share_of(i, q / vu), rises = share_of(i + 1, q / vl);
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
	}
	const double stirred_j = bubbles_entrain(std::max(bubbled - drift_j, 0.0));
	if (blending.top.index >= 0) {
		blending.share = blend(MIXING_EFFICIENCY * world_.meta(col.top).stirring * step_seconds_ * col.share + stirred_j, cap); // (Stage 112: a side's share of it)
		blended_.push_back(blending);
	} else {
		mix(MIXING_EFFICIENCY * world_.meta(col.top).stirring * step_seconds_ * col.share + stirred_j, false); // (Stage 112: a side's share of it)
	}
	if (weighs && bubbled > 0.0) {
		unweighed += (bubbles_from - column_potential(col, surface)) * bubbles_share;
	}
	// (Stage 1192, GAME_SPEC §6 Mixed by work) A layer heated from below convects, its plumes entraining the layer over it
	// across their density step: the interface's buoyancy flux A times the floor's (Deardorff, Willis and Stockton 1980,
	// w_e / w* = A / Ri*, A = 0.25 in a two-layer tank, PENETRATIVE_ENTRAINMENT), mixed through the layer's height: its
	// potential energy rises by A / 2 g alpha Q h / c_p a second, Q the heat into the layer from outside the column (the
	// step's conducted heat through its other links), alpha its liquid's expansion, c_p its specific heat
	// The layer on the floor alone: a layer over another is warmed through its sides (the wall's heat, rising in a film on
	// the glass), not from below
	double convected = 0.0;
	size_t floor_layer = n;
	for (size_t i = n; i-- > 1;) {
		if (liquid(i)) {
			floor_layer = i;
			break;
		}
	}
	// (the law's own range: a tank in a uniform field. A spun tube's field grows along it, and there its mixing is not held
	// to any measurement: there the plumes stir nothing, as a centrifuge's gradients stand unstirred)
	const bool uniform = world_.meta(col.top).field_gradient == 0.0;
	for (size_t i = floor_layer; i < n && area_m2 > 0.0 && uniform; i = n) {
		if (!liquid(i) || !liquid(i - 1)) {
			continue;
		}
		// in_j the heat in, and carnot the most work it can do: each link's heat q across its temperatures, q (1 - T / T_other),
		// the layer's temperature times the entropy that link makes, so the plumes never raise more than the heat's own
		// flow pays for (T2: a layer barely warmer than its floor, in a strong field, stirs as much as that and no more)
		double in_j = 0.0, carnot = 0.0;
		for (const int32_t e : world_.edges_of(col.cells[i])) {
			const Edge &edge = world_.edges()[static_cast<size_t>(e)];
			const size_t at_e = static_cast<size_t>(e) * PROCESSES + static_cast<size_t>(Process::Heat);
			if (edge.column || at_e >= flows_.energy.size()) {
				continue;
			}
			const double q = static_cast<double>(flows_.energy[at_e]) * JOULE_PER_QUANTUM, q_in = edge.b == col.cells[i] ? q : -q;
			in_j += q_in;
			double other_k = 0.0;
			if (q_in != 0.0 && world_.temperature(edge.b == col.cells[i] ? edge.a : edge.b, other_k) && other_k > 0.0) {
				carnot += std::max(q_in * (1.0 - kelvin(i) / other_k), 0.0);
			}
		}
		double d = 0.0, warmer = 0.0;
		const Thermal &t = thermal(col.cells[i]);
		const double v = solution_m3(table, state(i), volume_kelvin(i));
		if (!(in_j > 0.0) || !t.defined || !(t.heat_capacity > 0.0) || !(v > 0.0) || !liquid_density(table, state(i), kelvin(i), d) || !liquid_density(table, state(i), kelvin(i) + 1.0, warmer) || !(warmer < d)) {
			continue;
		}
		const Levels at = levels_of(world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, [this](CellId c, double tk) { return column_m3(c, tk); }, col.share);
		const double alpha = (d - warmer) / d, cp = t.heat_capacity / (d * v); // 1/K, J/kg K (the layer's whole heat capacity over its liquid's mass)
		// it convects past Rayleigh's onset, its floor's flux F over a layer of height h: g alpha F h^4 / (k nu kappa) over
		// 1708 (Chandrasekhar 1961, between rigid plates; the solvent's conduction and diffusivities): a layer warmed
		// gently, or at the room's temperature, conducts its heat up and stirs nothing
		const SolventPoint w = solvent_at(table, kelvin(i));
		const double h = at.thick(i), flux = in_j / step_seconds_ / area_m2, g = field_at(world_.meta(col.top), at.top[0] - at.middle[i]);
		if (!(w.k > 0.0 && w.nu > 0.0 && w.alpha > 0.0) || !(g * alpha * flux * h * h * h * h / (w.k * w.nu * w.alpha) > RAYLEIGH_ONSET)) {
			continue;
		}
		convected += std::min(penetrative_power(in_j / step_seconds_, alpha, h, cp, g) * step_seconds_, carnot); // J this step
	}
	if (convected > 0.0) {
		// (as the bubbles': its plumes' work is the heat passing through it, a heat engine's the ledger holds no work of, so
		// what it raises is no heat taken from its cells, T2)
		const double from = weighs ? column_potential(col, surface) : 0.0;
		mix(convected, false);
		if (weighs) {
			unweighed += from - column_potential(col, surface);
		}
	}
	layers_by(LayeredBy::Merge); // (Stage 1041: what stirring blended)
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
			const Levels at = levels_of(world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, [this](CellId c, double t) { return column_m3(c, t); }, col.share);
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
					// (Stage 420) the field where the stream meets the denser layer
					const double buoyancy = field_at(world_.meta(col.top), at.top[0] - at.top[k]) * (d - mixture) / d * flux;
					reach = fountain_reach(momentum, buoyancy);
				}
				const double length = reach < 0.0 ? h : std::min(h, reach);
				// what it entrains of this layer, as far as the work pays to lift it to the top's middle
				// (Stage 420) the field halfway along the lift, from this layer's middle to the top's
				const double lift_field = field_at(world_.meta(col.top), at.top[0] - 0.5 * (at.middle[k] + at.middle[0]));
				double raises = lift_field * (d * between_h - between_mass + (d - top_density) * 0.5 * top_h);
				double lift = std::min(per_metre * length * step_seconds_, v);
				// (Stage 427, GAME_SPEC §10 Volumes that mix) what it lifts takes another volume mixed into the top (a strong
				// solution diluted shrinks): the top's surface falls or rises by it, its liquid's middle half of that, at
				// the entrained lift's share (nought where nothing mixes: the same bits)
				if (lift > 0.0) {
					const CellState &from = state(k), &into = state(0);
					CellState part = from, joined = into;
					for (size_t s = from.amount.first(); s < from.amount.size(); s = from.amount.after(s)) {
						part.amount[s] = static_cast<int64_t>(static_cast<double>(from.amount[s]) * (lift / v));
						joined.amount[s] += part.amount[s];
					}
					const double t = volume_kelvin(0);
					const double shrink = volume_of_mixing(table, joined, t) - volume_of_mixing(table, into, t) - volume_of_mixing(table, part, t);
					if (shrink != 0.0) {
						const double top_field = field_at(world_.meta(col.top), at.top[0] - at.middle[0]);
						raises += top_field * top_density * 0.5 * (top_h + lift / area_m2) * shrink / lift;
					}
				}
				const double per_m3 = std::max(raises, 0.0);
				if (per_m3 > 0.0) {
					lift = std::min(lift, budget / per_m3);
				}
				budget -= per_m3 * lift;
				// up the column edge by edge into the top, its enthalpy with it
				std::vector<SpeciesAmount> lifted;
				const CellState &c = state(k);
				for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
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
	layers_by(LayeredBy::Pour); // (Stage 1041: a pour's stream)
	// what is dissolved moves down its gradient between two layers that stay (Fick's law across the distance between
	// their middles); an ion with its field (Stage 63: Nernst and Planck's at no current, J_i = D_i (g_i - z_i c_i phi),
	// g_i its difference of concentration, c_i their mean, phi what carries no net charge), so a fast ion drags its
	// slow counter-ion and none runs ahead of it. A species moves no further than half the way to equal concentrations
	// (the ions together, by one factor); each direction's ions made whole by a carrier of the opposite charge that
	// moves both ways (what moves is neutral matter, `neutral_part`)
	// (Stage 99, GAME_SPEC §6) A layer that holds two liquids parts: its densest liquid into a layer of its own under
	// it, the layers under that a place down (where one is spare; one parting a column a step). What is dissolved goes
	// with the liquid that dissolves it; its solids and its gas stay (they sink, float and rise as ever).
	// (Stage 560, GAME_SPEC §6 "Drops") But the layer of drops parts in time: what its front and its merging have cleared of
	// the denser liquid goes to the layer under it, of the lighter to the layer over it (a new one where none is there)
	// (Stage 909) stirred, shaken or poured into fast, its layers are made again: no front stands in them. Its eddies blend
	// it meanwhile (Stage 697): what diffuses between its layers is their middles' law (a front made again each step would
	// exchange at sqrt(D / (pi dt)), the end the step's), and each front is made as it stops
	bool stirred_up = false;
	{
		const size_t top_at = static_cast<size_t>(col.top.index);
		const bool streamed = top_at < landed_m3_.size() && landed_m3_[top_at] > 0.0 && world_.meta(col.top).landing > 0.0;
		// (Stage 1357) a boil's bubbles blend its layers (Stage 1192) but make none of them again: each front they rise
		// through goes on ageing, wider as it boils (the user's play: made again each step, it stood a sharp step for as
		// long as the beaker boiled)
		stirred_up = world_.meta(col.top).stirring > 0.0 || shaken || streamed;
		if (stirred_up) {
			for (size_t i = 0; i < n; ++i) {
				if (who[i].was != Was::None) {
					fresh(i);
				}
			}
		}
	}
	size_t drops_at = n;
	if (world_.meta(col.top).drop > 0.0 && !shaken) {
		const CellMeta &top = world_.meta(col.top);
		TwoLiquids two;
		drops_at = parts_in_time ? cloudy(two) : n;
		bool done = drops_at == n;
		if (!done) {
			const Levels at = levels_of(world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, [this](CellId c, double t) { return column_m3(c, t); }, col.share);
			two.pair.field = field_at(top, at.top[0] - at.middle[drops_at]);
			done = !(two.pair.field > 0.0) || !(at.thick(drops_at) > 0.0);
			emulsion::Parted parted;
			if (!done) {
				emulsion::Batch batch;
				batch.light_m3 = two.light_m3;
				batch.dense_m3 = two.dense_m3;
				batch.area_m2 = (two.light_m3 + two.dense_m3) / at.thick(drops_at);
				batch.drop_m = top.drop;
				batch.share = top.drops;
				batch.grown_m = top.grown;
				batch.rising = !top.drops_sink;
				parted = emulsion::part(two.pair, batch, step_seconds_);
				done = parted.done;
			}
			if (!done) {
				const Refusal set = world_.set_drops(col.top, top.drop, top.drops, parted.grown_m, top.drops_sink);
				CHEM_ASSERT(set == Refusal::None, refusal_text(set));
				const double least = std::max(NO_FILM, column_breadth(col) * MOLECULE);
				if (parted.dense_m3 > 0.0) {
					const bool there = drops_at + 1 < n && liquid(drops_at + 1) && !apart(table, two.dense, state(drops_at + 1));
					if (there || (parted.dense_m3 > least && drops_at + 1 < n && empty(state(n - 1)))) {
						const std::vector<SpeciesAmount> amounts = part_of_it(drops_at, two.dense, parted.dense_m3 / two.dense_m3);
						if (!there) {
							down_a_place(drops_at);
						}
						send(drops_at, drops_at + 1, amounts);
					}
				}
				if (parted.light_m3 > 0.0) {
					const std::vector<SpeciesAmount> amounts = part_of_it(drops_at, two.light, parted.light_m3 / two.light_m3);
					if (drops_at > first && liquid(drops_at - 1) && !apart(table, two.light, state(drops_at - 1))) {
						send(drops_at, drops_at - 1, amounts);
					} else if (parted.light_m3 > least && drops_at + 1 < n && empty(state(n - 1))) {
						// a new layer over it: all of its liquid but what has cleared goes a place down
						down_a_place(drops_at);
						if (drops_at > 0) {
							// (whole, and what has cleared sent back up by itself: what is left of a layer after nearly all of it has
							// gone is the difference of two great energies and volumes, and under a pressure it need have no temperature)
							move(drops_at, drops_at + 1, PHASES_ALL, 1.0);
							send(drops_at + 1, drops_at, amounts);
						} else {
							std::vector<SpeciesAmount> rest;
							const CellState &c = state(drops_at);
							for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
								const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
								int64_t q = c.amount[s];
								for (const SpeciesAmount &m : amounts) {
									q -= static_cast<size_t>(m.species.index) == s ? m.amount.quanta : 0;
								}
								if (q > 0 && !d.wall && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
									rest.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
								}
							}
							send(drops_at, drops_at + 1, rest);
						}
						++drops_at;
					}
				}
			}
		}
		if (done) { // the last of it parts as any two liquids do
			const Refusal set = world_.set_drops(col.top, 0.0, 0.0, 0.0, false);
			CHEM_ASSERT(set == Refusal::None, refusal_text(set));
			drops_at = n;
		}
	}
	layers_by(LayeredBy::Parting); // (Stage 1041: drops parting in time)
	if (empty(state(n - 1)) && !shaken) {
		for (size_t i = first; i + 1 < n; ++i) {
			if (i == drops_at || !liquid(i) || liquid_kinds(table, state(i)) < 2) {
				continue;
			}
			const CellState whole = state(i);
			Liquids stands;
			// the densest goes
			const int densest = parting(table, whole, volume_kelvin(i), [&] { return column_breadth(col); }, stands);
			if (densest < 0) {
				continue;
			}
			std::vector<SpeciesAmount> amounts;
			double solvent = 0.0, solvent_there = 0.0; // of the liquids that dissolve: the cell's, and the densest liquid's
			for (int k = 0; k < stands.kinds; ++k) {
				const auto s = static_cast<size_t>(stands.species[static_cast<size_t>(k)]);
				const double share = stands.share[static_cast<size_t>(densest)][static_cast<size_t>(k)];
				const int64_t q = std::clamp<int64_t>(std::llround(share * static_cast<double>(whole.amount[s])), 0, whole.amount[s]);
				if (q > 0) {
					amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
				}
				if (table.species(SpeciesId{ static_cast<int32_t>(s) }).dissolves) {
					solvent += static_cast<double>(whole.amount[s]);
					solvent_there += static_cast<double>(q);
				}
			}
			// (Stage 256) what is dissolved goes as its solvent goes: by the share of the cell's solvent that goes with the
			// liquid (a molality is per all of a cell's solvent), so what stays of the solvent (its trace in the other
			// liquid) keeps its share and neither is left more concentrated (T2); all of it where it is all that goes.
			// (Stage 569) However small the share: a stream's churning lifts a little salt water into an oil, and less than the
			// trace of water the oil holds parts from it again; it left its salt there
			if (solvent_there > 0.0) {
				const double share = solvent_there / solvent;
				for (size_t s = whole.amount.first(); s < whole.amount.size(); s = whole.amount.after(s)) {
					if (whole.amount[s] > 0 && table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Aqueous) {
						const int64_t q = share >= 1.0 ? whole.amount[s] : std::llround(share * static_cast<double>(whole.amount[s]));
						amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
					}
				}
				neutral_part(table, amounts);
				std::erase_if(amounts, [](const SpeciesAmount &m) { return m.amount.quanta == 0; });
			}
			if (amounts.empty()) {
				continue;
			}
			// every layer under it down a place, then the densest liquid into the place that leaves
			for (size_t k = n - 1; k > i + 1; --k) {
				if (!empty(state(k - 1))) {
					move(k - 1, k, PHASES_ALL, 1.0);
				}
			}
			const Energy energy = carried_from(i, amounts, kelvin(i));
			const double m3 = moved_m3;
			const Refusal refused = transfer(col.up[i], col.cells[i], amounts, energy);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			moved_with(i, i + 1, m3);
			break;
		}
	}
	layers_by(LayeredBy::Parting); // (Stage 1041: two liquids parting)
	const double area = world_.meta(col.top).column_area;
	const double dt = step_seconds_;
	const size_t species_n = static_cast<size_t>(table.species_count());
	// (Stage 99, GAME_SPEC §6) Each liquid species crosses between two layers down its activity among the liquids alone:
	// D A / dz C (a_upper - a_lower) / max(gamma_upper, gamma_lower) dt, C the layers' mean molar concentration of liquid,
	// D Stokes and Einstein's for a sphere of its molar volume in the two layers' mean viscosity; no further than half the
	// way. Between layers that mix this is Fick's law on mole fractions; across a boundary the other liquid fills to its
	// saturation. Two layers of one liquid species (water over water) cross nothing of it: as before, to the bit.
	// (Stage 444) with the field's drift: B(-phi) a_upper - B(phi) a_lower, phi a liquid species' buoyant weight down the
	// gap over RT (`drift`), as what is dissolved
	const auto liquids_cross = [&](size_t i, double vu, double vl, double dz, double across, double t, std::vector<SpeciesAmount> &down, std::vector<SpeciesAmount> &up,
			const std::vector<double> &drift) {
		const CellState &u = state(i), &l = state(i + 1);
		int kinds = 0;
		for (size_t s = either_from(u.amount, l.amount, 0); s < species_n; s = either_from(u.amount, l.amount, s + 1)) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			kinds += d.phase == Phase::Liquid && !d.wall && (u.amount[s] > 0 || l.amount[s] > 0) ? 1 : 0;
		}
		if (kinds < 2) {
			return;
		}
		const CellState alone_u = liquids_alone(table, u), alone_l = liquids_alone(table, l);
		double total_u = 0.0, total_l = 0.0; // quanta of liquid
		for (size_t s = either_from(u.amount, l.amount, 0); s < species_n; s = either_from(u.amount, l.amount, s + 1)) {
			total_u += static_cast<double>(alone_u.amount[s]);
			total_l += static_cast<double>(alone_l.amount[s]);
		}
		if (!(total_u > 0.0) || !(total_l > 0.0)) {
			return;
		}
		const double eta = 0.5 * (cell_liquid_viscosity(table, u, t) + cell_liquid_viscosity(table, l, t));
		const double conc = 0.5 * (total_u / vu + total_l / vl) * MOL_PER_QUANTUM; // mol/m^3
		const double harmonic = total_u * total_l / (total_u + total_l) * MOL_PER_QUANTUM; // mol
		// a species' activity among a layer's liquids, and its gamma there (absent: a trace's, its dilute limit)
		const auto among = [&](const CellState &alone, double total, size_t s, double &a, double &gamma) {
			if (alone.amount[s] > 0) {
				a = activity(table, alone, SpeciesId{ static_cast<int32_t>(s) });
				gamma = a * total / static_cast<double>(alone.amount[s]);
				return;
			}
			CellState trial = alone;
			trial.amount[s] = std::max<int64_t>(1, std::llround(1e-12 * total));
			a = 0.0;
			gamma = activity(table, trial, SpeciesId{ static_cast<int32_t>(s) }) * (total + static_cast<double>(trial.amount[s])) / static_cast<double>(trial.amount[s]);
		};
		for (size_t s = either_from(u.amount, l.amount, 0); s < species_n; s = either_from(u.amount, l.amount, s + 1)) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (d.phase != Phase::Liquid || d.wall || (u.amount[s] <= 0 && l.amount[s] <= 0) || !(d.molar_volume > 0.0) || !(eta > 0.0)) {
				continue;
			}
			// (Stage 572) a liquid that is a dissolved species' own crosses by partners_cross, as either
			if (std::any_of(partners_.begin(), partners_.end(), [&](const Partner &p) { return p.liquid == static_cast<int32_t>(s); })) {
				continue;
			}
			double au = 0.0, al = 0.0, gu = 1.0, gl = 1.0;
			among(alone_u, total_u, s, au, gu);
			among(alone_l, total_l, s, al, gl);
			const double gamma = std::max(gu, gl);
			if (!(gamma > 0.0)) {
				continue;
			}
			constexpr double BOLTZMANN = 1.380649e-23, AVOGADRO = 6.02214076e23, PI = 3.14159265358979323846;
			const double radius = cbrt(3.0 * d.molar_volume / (4.0 * PI * AVOGADRO)); // (chem/math.hpp's: the core has no libm)
			const double diffuses = BOLTZMANN * t / (6.0 * PI * eta * radius); // m^2/s
			const double drive = bernoulli(-drift[s]) * au - bernoulli(drift[s]) * al;
			if (drive == 0.0) {
				continue;
			}
			double mol = diffuses * across / dz * conc * drive / gamma * dt; // downward
			const double most = 0.5 * std::fabs(drive) / gamma * harmonic;
			mol = std::clamp(mol, -most, most);
			const int64_t signed_q = carry_over(carry_key(Process::Column, col.up[i].index, static_cast<int32_t>(s)), mol / MOL_PER_QUANTUM);
			const int64_t q = std::min(signed_q < 0 ? -signed_q : signed_q, (signed_q > 0 ? u : l).amount[s]);
			if (q > 0) {
				(signed_q > 0 ? down : up).push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
			}
		}
	};
	// (Stage 572, GAME_SPEC §6 "Across a boundary") where X(aq) -> Y(l) is an equilibrium, Y crosses a boundary as
	// liquids_cross has a liquid cross, whichever of the two a layer holds it as: its activity there K a_X where the layer's
	// water holds X (K the reaction's, at the gap's temperature), Y's own among the layer's liquids where that is the more; what
	// a layer holds of it per unit of that activity the sum of the two, N_w / (K gamma_X) in its water (N_w its water as
	// kilograms of it) and N / gamma_Y among its liquids; D A / dz (B(-phi) a_upper - B(phi) a_lower) its concentration per
	// unit activity on the poorer side, a mol/s, D Stokes and Einstein's for Y; no further than half the way. What crosses is
	// the form its side holds more of: X from a water, Y from an oil, each layer's own equilibrium making the other of it
	const auto partners_cross = [&](size_t i, double vu, double vl, double dz, double across, double t, std::vector<SpeciesAmount> &down, std::vector<SpeciesAmount> &up,
			const std::vector<double> &drift) {
		const CellState &u = state(i), &l = state(i + 1);
		struct Side {
			double a = 0.0, per = 0.0; // Y's activity; quanta held per unit of it
		};
		for (const Partner &p : partners_) {
			const auto x = static_cast<size_t>(p.dissolved), y = static_cast<size_t>(p.liquid);
			if (u.amount[x] <= 0 && l.amount[x] <= 0 && u.amount[y] <= 0 && l.amount[y] <= 0) {
				continue;
			}
			const SpeciesDef &dx = table.species(SpeciesId{ p.dissolved }), &dy = table.species(SpeciesId{ p.liquid });
			const double eta = 0.5 * (cell_liquid_viscosity(table, u, t) + cell_liquid_viscosity(table, l, t));
			if (!(dy.molar_volume > 0.0) || !(eta > 0.0)) {
				continue;
			}
			const auto gibbs = [&](const SpeciesDef &d) { return d.hf + d.cp * (t - T0) - t * (d.s0 + d.cp * log(t / T0)); };
			const double k = exp(-(gibbs(dy) - gibbs(dx)) / (GAS_CONSTANT * t)); // a_Y = k a_X
			const auto side = [&](const CellState &c) {
				Side out;
				const CellMixtures mix = cell_mixtures(table, c);
				if (mix.solvent > 0.0) {
					const double kg = mix.solvent / excess::SOLVENT_MOL_PER_UNIT; // quanta of X at 1 mol/kg
					double gamma = 1.0;
					if (c.amount[x] > 0) {
						const double ax = activity(table, c, SpeciesId{ p.dissolved });
						gamma = ax > 0.0 ? ax * kg / static_cast<double>(c.amount[x]) : 1.0;
						out.a = k * ax;
						// (Stage 623) what the water holds of X bound (triiodide), given up as X's activity falls: S
						// in proportion to it, so S's quanta over Y's activity (k a_X)
						for (const int32_t h : p.holders) {
							out.per += ax > 0.0 ? static_cast<double>(c.amount[static_cast<size_t>(h)]) / (k * ax) : 0.0;
						}
					}
					out.per += kg / (k * gamma);
				}
				const CellState alone = liquids_alone(table, c);
				double total = 0.0;
				for (size_t s = alone.amount.first(); s < species_n; s = alone.amount.after(s)) {
					total += static_cast<double>(alone.amount[s]);
				}
				if (total > 0.0) {
					double gamma = 1.0;
					if (alone.amount[y] > 0) {
						const double ay = activity(table, alone, SpeciesId{ p.liquid });
						gamma = ay * total / static_cast<double>(alone.amount[y]);
						out.a = std::max(out.a, ay);
					} else {
						CellState trial = alone;
						trial.amount[y] = std::max<int64_t>(1, std::llround(1e-12 * total));
						gamma = activity(table, trial, SpeciesId{ p.liquid }) * (total + static_cast<double>(trial.amount[y])) / static_cast<double>(trial.amount[y]);
					}
					out.per += gamma > 0.0 ? total / gamma : 0.0;
				}
				return out;
			};
			const Side su = side(u), sl = side(l);
			if (!(su.per > 0.0) || !(sl.per > 0.0)) {
				continue;
			}
			const double drive = bernoulli(-drift[y]) * su.a - bernoulli(drift[y]) * sl.a;
			if (drive == 0.0) {
				continue;
			}
			constexpr double BOLTZMANN = 1.380649e-23, AVOGADRO = 6.02214076e23, PI = 3.14159265358979323846;
			const double radius = cbrt(3.0 * dy.molar_volume / (4.0 * PI * AVOGADRO));
			const double diffuses = BOLTZMANN * t / (6.0 * PI * eta * radius); // m^2/s
			const double conc = std::min(su.per / vu, sl.per / vl) * MOL_PER_QUANTUM; // mol/m^3 per unit activity
			double mol = diffuses * across / dz * conc * drive * dt; // downward
			const double most = 0.5 * std::fabs(drive) * su.per * sl.per / (su.per + sl.per) * MOL_PER_QUANTUM;
			mol = std::clamp(mol, -most, most);
			const int64_t signed_q = carry_over(carry_key(Process::Column, col.up[i].index, p.liquid), mol / MOL_PER_QUANTUM);
			const CellState &from = signed_q > 0 ? u : l;
			const size_t form = from.amount[x] >= from.amount[y] ? x : y;
			const int64_t q = std::min(signed_q < 0 ? -signed_q : signed_q, from.amount[form]);
			if (q > 0) {
				(signed_q > 0 ? down : up).push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(form) }, Amount{ q } });
			}
		}
	};
	// (Stage 452) the same crossing between layers that mix, linear in each liquid's amounts at the step's end: its activity
	// in a layer gamma_k N / N_k (N_k the layer's liquids, gamma_k as the step begins), so what goes down a second is
	// la N_upper - lb N_lower (mol/s, N in mol), la = D A / dz C B(-phi) gamma_u / (gamma N_u), lb the same of the lower
	const auto liquid_law = [&](const CellState &u, const CellState &l, double vu, double vl, double dz, double across, double t, double age, const std::vector<double> &drift,
			std::vector<double> &la, std::vector<double> &lb) {
		la.assign(species_n, 0.0);
		lb.assign(species_n, 0.0);
		int kinds = 0;
		for (size_t s = either_from(u.amount, l.amount, 0); s < species_n; s = either_from(u.amount, l.amount, s + 1)) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			kinds += d.phase == Phase::Liquid && !d.wall && (u.amount[s] > 0 || l.amount[s] > 0) ? 1 : 0;
		}
		if (kinds < 2) {
			return;
		}
		const CellState alone_u = liquids_alone(table, u), alone_l = liquids_alone(table, l);
		double total_u = 0.0, total_l = 0.0; // quanta of liquid
		for (size_t s = either_from(u.amount, l.amount, 0); s < species_n; s = either_from(u.amount, l.amount, s + 1)) {
			total_u += static_cast<double>(alone_u.amount[s]);
			total_l += static_cast<double>(alone_l.amount[s]);
		}
		if (!(total_u > 0.0) || !(total_l > 0.0)) {
			return;
		}
		const double eta = 0.5 * (cell_liquid_viscosity(table, u, t) + cell_liquid_viscosity(table, l, t));
		const double conc = 0.5 * (total_u / vu + total_l / vl) * MOL_PER_QUANTUM; // mol/m^3
		const auto among = [&](const CellState &alone, double total, size_t s) {
			if (alone.amount[s] > 0) {
				return activity(table, alone, SpeciesId{ static_cast<int32_t>(s) }) * total / static_cast<double>(alone.amount[s]);
			}
			CellState trial = alone;
			trial.amount[s] = std::max<int64_t>(1, std::llround(1e-12 * total));
			return activity(table, trial, SpeciesId{ static_cast<int32_t>(s) }) * (total + static_cast<double>(trial.amount[s])) / static_cast<double>(trial.amount[s]);
		};
		for (size_t s = either_from(u.amount, l.amount, 0); s < species_n; s = either_from(u.amount, l.amount, s + 1)) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (d.phase != Phase::Liquid || d.wall || (u.amount[s] <= 0 && l.amount[s] <= 0) || !(d.molar_volume > 0.0) || !(eta > 0.0)) {
				continue;
			}
			const double gu = among(alone_u, total_u, s), gl = among(alone_l, total_l, s);
			const double gamma = std::max(gu, gl);
			if (!(gamma > 0.0)) {
				continue;
			}
			constexpr double BOLTZMANN = 1.380649e-23, AVOGADRO = 6.02214076e23, PI = 3.14159265358979323846;
			const double radius = cbrt(3.0 * d.molar_volume / (4.0 * PI * AVOGADRO)); // (chem/math.hpp's: the core has no libm)
			const double diffuses = BOLTZMANN * t / (6.0 * PI * eta * radius); // m^2/s
			const double g = diffuses * across / front_path(diffuses, age, dt, dz) * conc / gamma; // (Stage 909: over its front's path)
			la[s] = g * bernoulli(-drift[s]) * gu / (total_u * MOL_PER_QUANTUM);
			lb[s] = g * bernoulli(drift[s]) * gl / (total_l * MOL_PER_QUANTUM);
		}
	};
	std::vector<double> flux(species_n);
	std::vector<char> scaled(species_n);
	std::vector<double> d_of(species_n); // (Stage 75) each species' diffusion at the interface's temperature, once
	// (Stage 270, M2 off) nothing crosses between its layers by diffusion
	const bool still = world_.ideal(Ideal::Diffusion, col.top);
	// (Stage 444, GAME_SPEC §6 "What is dissolved in a field") each layer's drift terms, read once a step where a gap needs
	// them; each gap's drift, a species each: (M - v rho) a dz / RT, its buoyant weight down the gap in the column's field
	// (M9 off: none), less the rise of its ln gamma down it (where both layers hold it)
	std::vector<DriftTerms> terms(n);
	std::vector<char> termed(n, 0);
	const auto terms_of = [&](size_t i, double v) -> const DriftTerms & {
		if (!termed[i]) {
			drift_terms(table, state(i), kelvin(i) > 0.0 ? kelvin(i) : T0, v, terms[i], { i > 0 ? &state(i - 1) : nullptr, i + 1 < n ? &state(i + 1) : nullptr });
			termed[i] = 1;
		}
		return terms[i];
	};
	// (Stage 444) M9 off: what diffuses weighs nothing in the column's ledger
	const bool unweighs = weighs && !sediments && !still && area > 0.0;
	const double diffusing_from = unweighs ? column_potential(col, surface) : 0.0;
	// (Stage 452, GAME_SPEC §6 "What is dissolved in a field") the column's exchange in one implicit step (backward Euler):
	// each gap's flux linear in the step's end amounts, its drift, each layer's volume and temperature and each gap's
	// geometry as the step begins; what is dissolved (the ions together with each gap's no-current field) and the liquids
	// that mix, each through the whole column at once. Its rest Stage 444's; its slowest mode at diffusion's pace at any
	// step (gap by gap, each capped half the way, it relaxed by some 1/n^2 a step). Across a boundary between liquids
	// that do not mix, the liquids' explicit crossing (Stage 99).
	// (Stage 909, GAME_SPEC §6 "A front between two layers") a link's front's age between the layers at places p and p + 1,
	// `plus` on where the two have stayed neighbours: none between two that came to face each other or where either was made
	// (a sharp step), SETTLED between two alike that stand apart (no step between them: a column's equal pours; their drift
	// over a fresh front's path would run as many times too fast)
	const auto link_of = [&](size_t p, double plus) {
		const Who &x = who[p], &y = who[p + 1];
		if (x.was == Was::None || y.was == Was::None || !liquid(p) || !liquid(p + 1)) {
			return 0.0;
		}
		if (contrast(table, state(p), kelvin(p), state(p + 1), kelvin(p + 1)) < MERGE_BELOW && !boundary(p)) {
			return SETTLED;
		}
		if (x.lo >= 0 && y.lo >= 0 && x.was != Was::Made && y.was != Was::Made && x.hi + 1 == y.lo) {
			return ages[static_cast<size_t>(x.hi)] + plus;
		}
		return 0.0;
	};
	sync();
	std::vector<double> gap_age(n - 1, 0.0); // each gap's front's age as its exchange is solved
	for (size_t p = 0; p + 1 < n; ++p) {
		gap_age[p] = stirred_up ? SETTLED : link_of(p, 0.0);
	}
	const std::vector<Who> at_solve = who;
	if (area > 0.0 && !still && n >= 2) {
		const Levels at = levels_of(world_, col.top, col.cells, [this](CellId c) { return column_kelvin(c); }, [this](CellId c, double t) { return column_m3(c, t); }, col.share);
		std::vector<double> volume(n, 0.0);
		for (size_t i = 0; i < n; ++i) {
			if (liquid(i)) {
				volume[i] = solution_m3(table, state(i), volume_kelvin(i));
				volume[i] = volume[i] > 0.0 ? volume[i] : 0.0;
			}
		}
		struct Opening {
			bool open = false, apart = false;
			double dz = 0.0, across = 0.0, t = 0.0;
			double age = -1.0; // (Stage 909) its front's
		};
		std::vector<Opening> gap(n - 1);
		std::vector<std::vector<double>> drifts(n - 1);
		std::vector<std::vector<SpeciesAmount>> downs(n - 1), ups(n - 1);
		std::vector<double> rho_of(n - 1, 0.0), weight_of(n - 1, 0.0), over_of(n - 1, 0.0);
		std::vector<double> densities(n, 0.0);
		for (size_t i = 0; i < n; ++i) {
			densities[i] = volume[i] > 0.0 ? density_of(i) : 0.0;
		}
		const std::vector<double> heads = mean_heads(world_.meta(col.top), at, densities);
		for (size_t i = 0; i + 1 < n; ++i) {
			if (!(volume[i] > 0.0) || !(volume[i + 1] > 0.0)) {
				continue;
			}
			Opening &o = gap[i];
			o.dz = at.middle[i] - at.middle[i + 1];
			o.across = at.across[i];
			o.age = gap_age[i];
			o.t = 0.5 * (kelvin(i) + kelvin(i + 1));
			if (!(o.dz > 0.0)) {
				continue;
			}
			o.open = true;
			// (Stage 99) what is dissolved does not cross a boundary (its partition between two liquids is Open); liquids
			// do, by their explicit crossing
			o.apart = boundary(i);
			const DriftTerms &tu = terms_of(i, volume[i]), &tl = terms_of(i + 1, volume[i + 1]);
			// the liquid's density over the gap: each layer's over its half
			const double hu = 0.5 * at.thick(i), hl = 0.5 * at.thick(i + 1);
			rho_of[i] = hu + hl > 0.0 ? (density_of(i) * hu + density_of(i + 1) * hl) / (hu + hl) : 0.0;
			// (Stage 420) the field at the depth between the two middles (exact for one linear in depth)
			weight_of[i] = sediments ? field_at(world_.meta(col.top), at.top[0] - 0.5 * (at.middle[i] + at.middle[i + 1])) * o.dz / (GAS_CONSTANT * o.t) : 0.0;
			over_of[i] = sediments ? 0.5 * (heads[i] + heads[i + 1]) / (GAS_CONSTANT * o.t) : 0.0;
			drift_down(table, state(i), state(i + 1), tu, tl, rho_of[i], weight_of[i], over_of[i], drifts[i]);
			if (o.apart) {
				liquids_cross(i, volume[i], volume[i + 1], o.dz, o.across, o.t, downs[i], ups[i], drifts[i]);
				partners_cross(i, volume[i], volume[i + 1], o.dz, o.across, o.t, downs[i], ups[i], drifts[i]);
			}
		}
		const auto amounts_of = [&](size_t s) {
			std::vector<double> out(n, 0.0);
			for (size_t i = 0; i < n; ++i) {
				out[i] = volume[i] > 0.0 ? static_cast<double>(state(i).amount[s]) * MOL_PER_QUANTUM : 0.0;
			}
			return out;
		};
		const auto held = [&](size_t s) {
			for (size_t i = 0; i < n; ++i) {
				if (volume[i] > 0.0 && state(i).amount[s] > 0) {
					return true;
				}
			}
			return false;
		};
		const auto held_after = [&](size_t s) { // (Stage 525) the first species any layer holds, at `s` or after it
			size_t next = species_n;
			for (size_t i = 0; i < n; ++i) {
				next = std::min(next, state(i).amount.from(s));
			}
			return next;
		};
		// the species that move, as the step begins: neutral species, ions (by their share of the column's conductance:
		// those that carry a thousandth or more of it solved together with each gap's field, the traces after, each alone
		// at that field), liquids
		std::vector<size_t> neutrals, ions_of, liquids;
		std::vector<double> conducts(species_n, 0.0);
		double conductance = 0.0;
		for (size_t s = held_after(0); s < species_n; s = held_after(s + 1)) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (def.wall || !held(s)) {
				continue;
			}
			if (def.phase == Phase::Liquid) {
				liquids.push_back(s);
			} else if (def.phase == Phase::Aqueous && def.charge == 0) {
				neutrals.push_back(s);
			} else if (def.phase == Phase::Aqueous) {
				for (size_t i = 0; i < n; ++i) {
					if (volume[i] > 0.0) {
						conducts[s] += static_cast<double>(def.charge * def.charge) * diffusion(table, SpeciesId{ static_cast<int32_t>(s) }, kelvin(i) > 0.0 ? kelvin(i) : T0) *
								static_cast<double>(state(i).amount[s]);
					}
				}
				conductance += conducts[s];
				ions_of.push_back(s);
			}
		}
		// (Stage 525) every species a solve moves, in the table's order: no other has a move in `moving`
		std::vector<size_t> movers(neutrals);
		movers.insert(movers.end(), ions_of.begin(), ions_of.end());
		movers.insert(movers.end(), liquids.begin(), liquids.end());
		std::sort(movers.begin(), movers.end());
		std::vector<size_t> major_of, minor_of;
		for (const size_t s : ions_of) {
			(conducts[s] >= TRACE_SHARE * conductance ? major_of : minor_of).push_back(s);
		}
		// one solve at the given cells' states, volumes and drifts (the start's, then the step's end as the last solve
		// left it): each gap's moves down, a species each (mol)
		std::vector<double> a(n - 1), b(n - 1), down;
		const auto solve = [&](const std::vector<const CellState *> &cells, const std::vector<double> &vol, const std::vector<std::vector<double>> &dr,
				std::vector<std::vector<double>> &moving) {
			moving.assign(n - 1, std::vector<double>(species_n, 0.0));
			const auto g_of = [&](size_t s, size_t i) {
				const Opening &o = gap[i];
				const double d = o.open && !o.apart ? diffusion(table, SpeciesId{ static_cast<int32_t>(s) }, o.t) : 0.0;
				return d > 0.0 ? d * o.across / front_path(d, o.age, dt, o.dz) : 0.0; // (Stage 909: over its front's path)
			};
			const auto alone = [&](size_t s, const std::vector<double> &start, double z, const std::vector<double> &field) {
				for (size_t i = 0; i + 1 < n; ++i) {
					const double g = g_of(s, i);
					const double x = g > 0.0 ? dr[i][s] - z * field[i] : 0.0;
					a[i] = g > 0.0 ? g * bernoulli(-x) / vol[i] : 0.0;
					b[i] = g > 0.0 ? g * bernoulli(x) / vol[i + 1] : 0.0;
				}
				if (linear_step(a, b, start, dt, down)) {
					for (size_t i = 0; i + 1 < n; ++i) {
						moving[i][s] = down[i];
					}
				}
			};
			std::vector<double> field(n - 1, 0.0);
			for (const size_t s : neutrals) {
				alone(s, amounts_of(s), 0.0, field);
			}
			std::vector<IonLaw> majors;
			for (const size_t s : major_of) {
				IonLaw law;
				law.z = table.species(SpeciesId{ static_cast<int32_t>(s) }).charge;
				law.g.assign(n - 1, 0.0);
				law.phi.assign(n - 1, 0.0);
				law.start = amounts_of(s);
				size_t filled = 0;
				for (size_t i = 0; i < n; ++i) {
					law.ref += law.start[i];
					filled += vol[i] > 0.0 ? 1 : 0;
				}
				law.ref = filled > 0 ? law.ref / static_cast<double>(filled) : 0.0;
				for (size_t i = 0; i + 1 < n; ++i) {
					law.g[i] = g_of(s, i);
					law.phi[i] = dr[i].empty() ? 0.0 : dr[i][s];
				}
				majors.push_back(std::move(law));
			}
			std::vector<size_t> after = minor_of;
			if (!majors.empty()) {
				// each gap's current's scale, and its field at the cells' states (Stage 444's root): Newton's start
				std::vector<double> ohm(n - 1, 0.0);
				for (size_t i = 0; i + 1 < n; ++i) {
					const Opening &o = gap[i];
					if (!o.open || o.apart) {
						continue;
					}
					for (const IonLaw &law : majors) {
						ohm[i] += law.z * law.z * law.g[i] * 0.5 * (law.start[i] / vol[i] + law.start[i + 1] / vol[i + 1]);
					}
					std::vector<SpeciesAmount> scratch_down, scratch_up;
					diffusion_moves(table, *cells[i], *cells[i + 1], vol[i], vol[i + 1], o.dz, o.across, o.t, dt, flux, scaled, d_of, scratch_down, scratch_up, o.age, 0.0, {}, &dr[i], &field[i]);
				}
				std::vector<std::vector<double>> ion_down;
				std::vector<double> solved = field;
				if (ions_step(majors, vol, ohm, dt, solved, ion_down)) {
					field = solved;
					for (size_t q = 0; q < majors.size(); ++q) {
						for (size_t i = 0; i + 1 < n; ++i) {
							moving[i][major_of[q]] = ion_down[q][i];
						}
					}
				} else {
					// not converged: each ion alone at the start's field (its current made neutral as it moves, Stage 351)
					after.insert(after.end(), major_of.begin(), major_of.end());
				}
			}
			for (const size_t s : after) {
				alone(s, amounts_of(s), table.species(SpeciesId{ static_cast<int32_t>(s) }).charge, field);
			}
			// the liquids that mix, each alone (Stage 99's crossing, its activities linear in its amounts at the gammas given)
			std::vector<std::vector<double>> la(n - 1), lb(n - 1);
			for (size_t i = 0; i + 1 < n; ++i) {
				if (gap[i].open && !gap[i].apart) {
					liquid_law(*cells[i], *cells[i + 1], vol[i], vol[i + 1], gap[i].dz, gap[i].across, gap[i].t, gap[i].age, dr[i], la[i], lb[i]);
				}
			}
			for (const size_t s : liquids) {
				bool any = false;
				for (size_t i = 0; i + 1 < n; ++i) {
					a[i] = la[i].empty() ? 0.0 : la[i][s];
					b[i] = lb[i].empty() ? 0.0 : lb[i][s];
					any = any || a[i] > 0.0 || b[i] > 0.0;
				}
				if (any && linear_step(a, b, amounts_of(s), dt, down)) {
					for (size_t i = 0; i + 1 < n; ++i) {
						moving[i][s] = down[i];
					}
				}
			}
		};
		std::vector<const CellState *> cells(n);
		for (size_t i = 0; i < n; ++i) {
			cells[i] = &state(i);
		}
		std::vector<std::vector<double>> moving;
		solve(cells, volume, drifts, moving);
		// (Stage 452) a step that moves far: solved again at the step's end as the last solve has it, its drift (ln gamma,
		// the partial volumes) and volumes read there, twice at most. Backward Euler is the second law's (T2) only with
		// the potentials at its end: a free energy convex in the amounts falls by at least what its end's gradient says.
		// A step that moves no species by a ten-thousandth of a cell's liquid and dissolved matter is solved once.
		std::vector<CellState> finals(n);
		std::vector<DriftTerms> end_terms(n);
		std::vector<double> end_volume(n, 0.0);
		std::vector<std::vector<double>> end_drifts(n - 1);
		std::vector<double> whole_of(n, 0.0); // each cell's liquid and dissolved matter (mol)
		for (size_t i = 0; i < n; ++i) {
			const SparseCounts &holds_here = state(i).amount;
			for (size_t s = holds_here.first(); s < species_n && volume[i] > 0.0; s = holds_here.after(s)) {
				const Phase ph = table.species(SpeciesId{ static_cast<int32_t>(s) }).phase;
				whole_of[i] += ph == Phase::Liquid || ph == Phase::Aqueous ? static_cast<double>(state(i).amount[s]) * MOL_PER_QUANTUM : 0.0;
			}
		}
		const auto change_of = [&](size_t i, size_t s) { return (i > 0 ? moving[i - 1][s] : 0.0) - (i + 1 < n ? moving[i][s] : 0.0); };
		for (int again = 0; again < 2; ++again) {
			bool far = false;
			for (size_t i = 0; i < n && !far; ++i) {
				for (size_t m = 0; m < movers.size() && volume[i] > 0.0 && !far; ++m) {
					far = std::fabs(change_of(i, movers[m])) > 1e-4 * whole_of[i];
				}
			}
			if (!far) {
				break;
			}
			for (size_t i = 0; i < n; ++i) {
				finals[i] = state(i);
				for (size_t m = 0; m < movers.size() && volume[i] > 0.0; ++m) {
					const size_t s = movers[m];
					const double change = change_of(i, s);
					if (change != 0.0) {
						finals[i].amount[s] = std::llround(std::max(0.0, static_cast<double>(state(i).amount[s]) * MOL_PER_QUANTUM + change) / MOL_PER_QUANTUM);
					}
				}
			}
			for (size_t i = 0; i < n; ++i) {
				cells[i] = &finals[i];
				if (volume[i] > 0.0) {
					end_volume[i] = solution_m3(table, finals[i], volume_kelvin(i));
					end_volume[i] = end_volume[i] > 0.0 ? end_volume[i] : volume[i];
					drift_terms(table, finals[i], kelvin(i) > 0.0 ? kelvin(i) : T0, end_volume[i], end_terms[i], { i > 0 ? &finals[i - 1] : nullptr, i + 1 < n ? &finals[i + 1] : nullptr });
				}
			}
			for (size_t i = 0; i + 1 < n; ++i) {
				if (gap[i].open) {
					drift_down(table, finals[i], finals[i + 1], end_terms[i], end_terms[i + 1], rho_of[i], weight_of[i], over_of[i], end_drifts[i]);
				}
			}
			solve(cells, end_volume, end_drifts, moving);
		}
		// in whole quanta (what is under one carried), each direction neutral
		for (size_t i = 0; i + 1 < n; ++i) {
			if (!gap[i].open) {
				continue;
			}
			const int32_t interface = col.up[i].index;
			for (const size_t s : movers) {
				if (moving[i][s] == 0.0) {
					continue;
				}
				const int64_t signed_q = carry_over(carry_key(Process::Column, interface, static_cast<int32_t>(s)), moving[i][s] / MOL_PER_QUANTUM);
				const int64_t q = signed_q < 0 ? -signed_q : signed_q;
				if (q > 0) {
					(signed_q > 0 ? downs[i] : ups[i]).push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
				}
			}
			neutral_moves(table, state(i), state(i + 1), downs[i], ups[i]);
		}
		// applied in the flow's order: what goes down top to bottom, then what goes up bottom to top (a cell that passes on
		// what it is given in the step is given it first); each held to what its giver holds then
		const auto apply = [&](size_t from, size_t to, size_t i, std::vector<SpeciesAmount> &moves) {
			bool held_back = false;
			for (SpeciesAmount &m : moves) {
				const int64_t has = state(from).amount[static_cast<size_t>(m.species.index)];
				if (m.amount.quanta > has) {
					m.amount.quanta = has;
					held_back = true;
				}
			}
			if (held_back) {
				neutral_part(table, moves);
			}
			std::erase_if(moves, [](const SpeciesAmount &m) { return m.amount.quanta <= 0; });
			if (moves.empty()) {
				return;
			}
			const Energy energy = carried_from(from, moves, kelvin(from));
			const double m3 = moved_m3;
			const Refusal refused = transfer(col.up[i], col.cells[from], moves, energy);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			moved_with(from, to, m3);
		};
		for (size_t i = 0; i + 1 < n; ++i) {
			apply(i, i + 1, i, downs[i]);
		}
		for (size_t i = n - 1; i-- > 0;) {
			apply(i + 1, i, i, ups[i]);
		}
	}
	unweighed += unweighs ? diffusing_from - column_potential(col, surface) : 0.0;
	layers_by(LayeredBy::Front); // (Stage 1041: what diffused: a layer gone whole, never one made)
	// (Stage 909) a steep step between two layers is no longer split (Stage 47, 63): its front is held on their link,
	// `front_path`; (Stage 1041) nor a layer its field orders (Stages 444, 508): it is one cell with its profile
	close_up(); // (Stage 532: a layer of a few quanta that diffused away whole)
	layers_by(LayeredBy::Merge); // (Stage 1041)
	// (Stage 909) each link's front a step older where the two layers it was solved between still face each other; what
	// came to face each other since, as link_of has it
	sync();
	for (size_t p = 0; p + 1 < n; ++p) {
		double now = stirred_up ? 0.0 : link_of(p, dt);
		if (!stirred_up && who[p].was != Was::None && who[p + 1].was != Was::None && liquid(p) && liquid(p + 1)) {
			for (size_t q = 0; q + 1 < n; ++q) {
				if (at_solve[q] == who[p] && at_solve[q + 1] == who[p + 1]) {
					now = gap_age[q] + dt;
					break;
				}
			}
		}
		// (Stage 1380) where the gas crossed between these two this step, the front widens at its dispersion too: its age
		// grows by what a front at the dissolved matter's mean D takes to widen by 2 K dt (as a landing's, Stage 704)
		for (const Eddy &gap_eddy : eddy) {
			if (gap_eddy.k > 0.0 && now > 0.0 && now < SETTLED && gap_eddy.over == who[p] && gap_eddy.under == who[p + 1] && liquid(p) && liquid(p + 1)) {
				const double mean_k = 0.5 * (kelvin(p) + kelvin(p + 1));
				double d_sum = 0.0, d_count = 0.0;
				for (const size_t layer : { p, p + 1 }) {
					const CellState &layer_state = state(layer);
					for (size_t sp = layer_state.amount.first(); sp < layer_state.amount.size(); sp = layer_state.amount.after(sp)) {
						if (layer_state.amount[sp] > 0 && table.species(SpeciesId{ static_cast<int32_t>(sp) }).phase == Phase::Aqueous) {
							d_sum += diffusion(table, SpeciesId{ static_cast<int32_t>(sp) }, mean_k) * static_cast<double>(layer_state.amount[sp]);
							d_count += static_cast<double>(layer_state.amount[sp]);
						}
					}
				}
				if (d_sum > 0.0 && d_count > 0.0) {
					now = std::min(now + dt * gap_eddy.k / (d_sum / d_count), SETTLED);
					thickened_.push_back(Thickened{ col.up[p], now - dt }); // (FP1: grown by its step from this)
				}
				break;
			}
		}
		const Edge &e = world_.edges()[static_cast<size_t>(col.up[p].index)];
		// (Stage 1045) with it what has reacted in it, where it is the front the step began with
		const bool kept = now > 0.0 && now < SETTLED && who[p].hi >= 0 && static_cast<size_t>(who[p].hi) < fronts.size() && who[p + 1].lo == who[p].hi + 1;
		std::vector<FrontUse> front = kept ? fronts[static_cast<size_t>(who[p].hi)] : std::vector<FrontUse>{};
		if (e.column && (now != e.age || front != e.front)) {
			const Refusal set = world_.set_age(col.up[p], now, std::move(front));
			CHEM_ASSERT(set == Refusal::None, refusal_text(set));
		}
	}
	// (Stage 426) what it moved, by its potential energy, on gravity's edges: before it is sized or its top resized
	if (weighs) {
		weigh_column(col, weight_before, warmth, surface, revisions, unweighed);
	}
	if (stirs_it && world_.meta(col.top).mixed_ticks != ends) {
		world_.set_mixed(col.top, ends);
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
		const Fill f = fill_of(table, state(i), volume_kelvin(i), &world_.open_meta());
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

std::vector<int32_t> Simulation::sized_tops() const {
	std::vector<int32_t> tops;
	if (columns_version_ != world_.topology_version() || sized_.size() != columns_.size()) {
		return tops; // (its columns found again at the next step: none sized yet)
	}
	for (size_t k = 0; k < columns_.size(); ++k) {
		const Column &col = columns_[k];
		bool same = !sized_[k].empty() && sized_[k].size() == col.cells.size();
		for (size_t i = 0; same && i < col.cells.size(); ++i) {
			same = sized_[k][i] == world_.revision(col.cells[i]);
		}
		if (same) {
			tops.push_back(col.top.index);
		}
	}
	return tops;
}

void Simulation::restore_sized(const std::vector<int32_t> &tops) {
	find_columns();
	sized_.assign(columns_.size(), {});
	for (size_t k = 0; k < columns_.size(); ++k) {
		if (std::find(tops.begin(), tops.end(), columns_[k].top.index) != tops.end()) {
			for (const CellId c : columns_[k].cells) {
				sized_[k].push_back(world_.revision(c));
			}
		}
	}
}

void Simulation::size_vessels() {
	find_columns();
	for (const Column &col : columns_) {
		if (!held_off(Process::Work, col)) { // (Stage 266)
			size_vessel(col);
		}
	}
}

bool Simulation::held_off(Process p, const Column &col) const {
	const std::span<const Edge> edges = world_.edges();
	return std::any_of(col.cells.begin(), col.cells.end(), [&](CellId c) { return world_.held_off(p, c); }) ||
		std::any_of(col.up.begin(), col.up.end(), [&](EdgeId e) { return world_.held_off(p, edges[static_cast<size_t>(e.index)]); });
}

bool Simulation::held_off(Process p, const Sides &sd) const {
	const std::span<const Edge> edges = world_.edges();
	return held_off(p, columns_[sd.left]) || held_off(p, columns_[sd.right]) ||
		std::any_of(sd.edge.begin(), sd.edge.end(), [&](int32_t e) { return e >= 0 && world_.held_off(p, edges[static_cast<size_t>(e)]); });
}

bool Simulation::held_off(Process p, const Mouths &mo) const {
	const std::span<const Edge> edges = world_.edges();
	return held_off(p, columns_[mo.inner]) || held_off(p, columns_[mo.outer]) ||
		std::any_of(mo.edge.begin(), mo.edge.end(), [&](int32_t e) { return e >= 0 && world_.held_off(p, edges[static_cast<size_t>(e)]); });
}

bool Simulation::held_off(Process p, const Tube &tube) const {
	const std::span<const Edge> edges = world_.edges();
	const auto edge_off = [&](EdgeId e) { return e.index >= 0 && world_.held_off(p, edges[static_cast<size_t>(e.index)]); };
	return std::any_of(tube.cells.begin(), tube.cells.end(), [&](CellId c) { return world_.held_off(p, c); }) ||
		std::any_of(tube.runs.begin(), tube.runs.end(), edge_off) || edge_off(tube.end_a) || edge_off(tube.end_b);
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
			const AtPressure at = at_pressure(table, world_.snapshot_cell(col.cells[i]), part.energy, part.volume, pressure, world_.room_pressure());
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
	double lo = now.defined && now.pressure > LEAST ? now.pressure : world_.room_pressure(), hi = lo;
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
	const double over = pressure - world_.room_pressure();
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
// (ACROSS_AT_MOST: membrane.hpp, Stage 900)
constexpr double PI = 3.14159265358979323846;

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
	double lo = -1.0, hi = 1.0;
	for (int i = 0; i < 60; ++i) {
		const double middle = 0.5 * (lo + hi);
		(disc_left(middle) < share ? lo : hi) = middle;
	}
	return 0.5 * (lo + hi);
}

double split_chord(double area, double share) {
	static thread_local double kept_share = -1.0, kept_chord = 0.0; // (one split's share asked again and again)
	if (share != kept_share) {
		const double u = split_offset(share);
		kept_chord = 2.0 * std::sqrt(std::max(1.0 - u * u, 0.0));
		kept_share = share;
	}
	return area > 0.0 ? kept_chord * std::sqrt(area / PI) : 0.0;
}

bool Simulation::is_split(CellId top) {
	find_columns();
	return std::any_of(sides_.begin(), sides_.end(), [&](const Sides &s) { return s.top == top; });
}

std::vector<SpeciesAmount> Simulation::part_of(CellId cell, double part, PhaseMask phases) const {
	const SpeciesTable &table = world_.species();
	const CellState &c = world_.snapshot_cell(cell);
	std::vector<SpeciesAmount> out;
	for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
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

// (Stage 1041, GAME_SPEC §18 CC1) a column's count of layer cells: those under its top that hold anything (a split vessel's,
// both its sides')
int32_t Simulation::layer_cells(CellId top) {
	int32_t k = 0;
	for (const Column &col : columns_) {
		if (col.top == top) {
			for (size_t i = 1; i < col.cells.size(); ++i) {
				k += empty(world_.snapshot_cell(col.cells[i])) ? 0 : 1;
			}
		}
	}
	return k;
}

int32_t Simulation::layer_count(CellId top) {
	find_columns();
	return layer_cells(top);
}

void Simulation::layers_changed(CellId top, int32_t before, LayeredBy why) {
	find_columns();
	note_layers(top, before, why);
}

// and a change of it from `before`, by `why`, recorded for CC1: the count now
int32_t Simulation::note_layers(CellId top, int32_t before, LayeredBy why) {
	const int32_t now = layer_cells(top);
	if (now != before) {
		layered_.push_back(Layered{ top, before, now, why });
	}
	return now;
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
	// (Stage 909) the fronts go down with their layers; the place made faces both its neighbours as at a sharp step
	std::vector<double> was(n - 1);
	std::vector<std::vector<FrontUse>> used(n - 1); // (Stage 1045)
	for (size_t k = 0; k + 1 < n; ++k) {
		was[k] = world_.edges()[static_cast<size_t>(col.up[k].index)].age;
		used[k] = world_.edges()[static_cast<size_t>(col.up[k].index)].front;
	}
	for (size_t k = 0; k + 1 < n; ++k) {
		const double now = k + 1 == at || k == at ? 0.0 : k > at ? was[k - 1] : was[k];
		std::vector<FrontUse> front = k + 1 == at || k == at ? std::vector<FrontUse>{} : k > at ? used[k - 1] : used[k];
		if ((now != was[k] || front != used[k]) && world_.edges()[static_cast<size_t>(col.up[k].index)].column) {
			const Refusal set = world_.set_age(col.up[k], now, std::move(front));
			CHEM_ASSERT(set == Refusal::None, refusal_text(set));
		}
	}
	return true;
}

void Simulation::share_out(const Sides &sd) {
	const SpeciesTable &table = world_.species();
	const Column &l = columns_[sd.left], &r = columns_[sd.right];
	if (l.cells.size() < 2 || r.cells.size() < 2) {
		return;
	}
	const CellMeta &top = world_.meta(sd.top);
	const CellState &x = world_.snapshot_cell(sd.top);
	const double kelvin = column_kelvin(sd.top);
	// its liquid past the film it keeps, and all its solids (they sink into each side's liquid as they would)
	double layers = 0.0;
	for (const Column *c : { &l, &r }) {
		for (size_t i = 1; i < c->cells.size(); ++i) {
			layers += solution_m3(table, world_.snapshot_cell(c->cells[i]), column_kelvin(c->cells[i]));
		}
	}
	const double own = solution_m3(table, x, kelvin);
	const double level = height_of(top, layers + own);
	const double film = std::min(FILM * area_at(top, level), FILM_SHARE * (layers + own));
	const double part = own > film ? (own - film) / own : 0.0;
	std::vector<SpeciesAmount> left, right;
	for (size_t s = x.amount.first(); s < x.amount.size(); s = x.amount.after(s)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (x.amount[s] <= 0 || d.wall || d.phase == Phase::Gas) {
			continue;
		}
		const auto q = d.phase == Phase::Solid ? x.amount[s] : static_cast<int64_t>(static_cast<double>(x.amount[s]) * part);
		const auto to_left = static_cast<int64_t>(static_cast<double>(q) * l.share);
		if (to_left > 0) {
			left.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ to_left } });
		}
		if (q - to_left > 0) {
			right.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q - to_left } });
		}
	}
	if (left.empty() && right.empty()) {
		return;
	}
	// the left's made neutral first, the right's what is left of the whole, so that every quantum goes one way
	neutral_part(table, left);
	std::erase_if(left, [](const SpeciesAmount &m) { return m.amount.quanta == 0; });
	pass(l.up[0], sd.top, left);
	pass(r.up[0], sd.top, right);
}

// (Stage 112) the two sides may be one: what stands at each height on the one alike what stands there on the other.
// Their densities: the heights at which they differ by more than a twentieth of the vessel's range of density (or
// ALIKE_KG_M3) no more than two of the thinnest layers; and what they hold: their contrast at each height, over the
// depth, less than a steep step's (a gradient resolved into thin layers on each side lines up as a whole, not layer by
// layer; two solutions of one density and other colours never)
bool Simulation::alike_sides(const Sides &sd) {
	const SpeciesTable &table = world_.species();
	const Column *side[2] = { &columns_[sd.left], &columns_[sd.right] };
	const auto kelvin_of = [this](CellId c) { return column_kelvin(c); };
	struct Piece {
		double bottom, top, rho;
		CellId cell;
	};
	std::vector<Piece> pieces[2];
	double least = 1e30, most = 0.0;
	for (int k = 0; k < 2; ++k) {
		const Column &col = *side[k];
		const Levels lv = levels_of(world_, sd.top, col.cells, kelvin_of, [this](CellId c, double t) { return column_m3(c, t); }, col.share);
		for (size_t i = 1; i < col.cells.size(); ++i) {
			const CellState &x = world_.snapshot_cell(col.cells[i]);
			double rho = 0.0;
			if (!holds(table, x, Phase::Liquid) || !liquid_density(table, x, column_kelvin(col.cells[i]), rho) || !(lv.top[i] > lv.bottom[i])) {
				continue;
			}
			pieces[k].push_back(Piece{ lv.bottom[i], lv.top[i], rho, col.cells[i] });
			least = std::min(least, rho);
			most = std::max(most, rho);
		}
	}
	if (pieces[0].empty() || pieces[1].empty()) {
		return true; // (a side with no liquid: nothing to hold apart)
	}
	std::vector<double> cuts;
	for (const auto &ps : pieces) {
		for (const Piece &p : ps) {
			cuts.push_back(p.bottom);
			cuts.push_back(p.top);
		}
	}
	std::sort(cuts.begin(), cuts.end());
	const auto piece_at = [&](int k, double z) -> const Piece * {
		for (const Piece &p : pieces[k]) {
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
	return unlike < 2.0 * THINNEST && depth > 0.0 && differ / depth < SPLIT_ABOVE;
}

void Simulation::link_sides(CellId top) {
	find_columns();
	const auto sd = std::find_if(sides_.begin(), sides_.end(), [&](const Sides &s) { return s.top == top; });
	if (sd == sides_.end()) {
		return;
	}
	const std::vector<CellId> left = columns_[sd->left].cells, right = columns_[sd->right].cells;
	const double share = columns_[sd->left].share;
	const bool held = world_.meta(left[1]).held;
	const CellMeta::Divider divider = world_.meta(left[1]).divider;
	const std::vector<int32_t> edge = sd->edge;
	// each layer its column's share, side and hold (one grown under it since: its head's)
	for (size_t i = 1; i < left.size(); ++i) {
		if (world_.meta(left[i]).share != share || world_.meta(left[i]).side != 0 || world_.meta(left[i]).held != held) {
			world_.set_side(left[i], share, 0, held);
		}
	}
	for (size_t j = 1; j < right.size(); ++j) {
		if (world_.meta(right[j]).share != 1.0 - share || world_.meta(right[j]).side != 1 || world_.meta(right[j]).held != held) {
			world_.set_side(right[j], 1.0 - share, 1, held);
		}
	}
	for (const std::vector<CellId> *side : { &left, &right }) {
		for (size_t i = 1; i < side->size(); ++i) {
			if (!(world_.meta((*side)[i]).divider == divider)) {
				world_.set_divider((*side)[i], divider);
			}
		}
	}
	for (size_t i = 1; i < left.size(); ++i) {
		for (size_t j = 1; j < right.size(); ++j) {
			if (edge[i * right.size() + j] < 0) {
				const Refusal made = world_.connect_side(left[i], right[j]);
				CHEM_ASSERT(made == Refusal::None, refusal_text(made));
			}
		}
	}
	find_columns();
}

void Simulation::link_mouths(CellId top) {
	find_columns();
	const auto mo = std::find_if(mouths_.begin(), mouths_.end(), [&](const Mouths &m) { return m.top == top; });
	if (mo == mouths_.end()) {
		return;
	}
	const std::vector<CellId> in = columns_[mo->inner].cells, out = columns_[mo->outer].cells;
	const std::vector<int32_t> edge = mo->edge;
	for (size_t i = 0; i < in.size(); ++i) {
		for (size_t j = 0; j < out.size(); ++j) {
			if (edge[i * out.size() + j] < 0) {
				const Refusal made = world_.connect_mouth(in[i], out[j]);
				CHEM_ASSERT(made == Refusal::None, refusal_text(made));
			}
		}
	}
	find_columns();
}

Refusal Simulation::tie_mouth(CellId inner_top, CellId outer_top, double height, double area, const CellMeta::Divider &membrane) {
	if (in_step_) {
		return Refusal::MidStep;
	}
	if (inner_top.index < 0 || inner_top.index >= world_.cell_count() || outer_top.index < 0 || outer_top.index >= world_.cell_count()) {
		return Refusal::UnknownCell;
	}
	if (inner_top != outer_top && (is_split(inner_top) || is_split(outer_top))) {
		return Refusal::BadValue;
	}
	const Refusal set = world_.set_mouth(inner_top, outer_top, height, area, membrane);
	if (set != Refusal::None) {
		return set;
	}
	link_mouths(inner_top);
	return Refusal::None;
}

Refusal Simulation::untie_mouth(CellId inner_top) {
	if (in_step_) {
		return Refusal::MidStep;
	}
	const Refusal untied = world_.untie_mouth(inner_top);
	find_columns();
	return untied;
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
	const std::span<const int32_t> heads = world_.cells_of(CellRole::Column);
	if (m.mouth.into >= 0 || std::any_of(heads.begin(), heads.end(), [&](int32_t c) { return world_.meta(CellId{ c }).mouth.into == top.index; })) {
		return Refusal::BadValue; // (Stage 900: a vessel linked by a mouth stands whole)
	}
	const auto own = std::find_if(columns_.begin(), columns_.end(), [&](const Column &c) { return c.top == top; });
	if (own == columns_.end() || is_split(top)) {
		return Refusal::BadValue;
	}
	const int32_t layers = layer_cells(top); // (Stage 1041, CC1)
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
		world_.set_side(under, 1.0 - share, 1, held);
	}
	for (size_t i = 1; i < left.size(); ++i) {
		world_.set_side(left[i], share, 0, held);
	}
	link_sides(top);
	const auto sd = std::find_if(sides_.begin(), sides_.end(), [&](const Sides &s) { return s.top == top; });
	CHEM_ASSERT(sd != sides_.end(), "a split vessel has two sides");
	const Column &l = columns_[sd->left], &r = columns_[sd->right];
	const size_t nr = r.cells.size();
	// each layer gives the one beside it the right's share of all it holds
	for (size_t i = 1; i < l.cells.size() && i < nr; ++i) {
		std::vector<SpeciesAmount> amounts = part_of(l.cells[i], 1.0 - share, PHASES_LIQUID | phase_bit(Phase::Solid)); // (its bubbles rise on its side)
		pass(EdgeId{ sd->edge[i * nr + i] }, l.cells[i], amounts);
	}
	// (Stage 909) the right's fronts as the left's: each side holds the vessel's layering
	for (size_t i = 0; i + 1 < l.cells.size() && i + 1 < nr; ++i) {
		const double age = world_.edges()[static_cast<size_t>(l.up[i].index)].age;
		if (world_.edges()[static_cast<size_t>(r.up[i].index)].column && world_.edges()[static_cast<size_t>(r.up[i].index)].age != age) {
			const Refusal set = world_.set_age(r.up[i], age, world_.edges()[static_cast<size_t>(l.up[i].index)].front); // (Stage 1045: a front's use is an area's, each side's the same)
			CHEM_ASSERT(set == Refusal::None, refusal_text(set));
		}
	}
	// the top's liquid (the vessel's uppermost layer) into a place at the top of each side, past the film it keeps
	if (!empty(world_.snapshot_cell(l.cells[1])) || !empty(world_.snapshot_cell(r.cells[1]))) {
		make_room(l, 1);
		make_room(r, 1);
	}
	share_out(*sd);
	find_columns();
	note_layers(top, layers, LayeredBy::Divided); // (Stage 1041, CC1)
	return Refusal::None;
}

Refusal Simulation::hold_sides(CellId top, bool held) {
	find_columns();
	const auto sd = std::find_if(sides_.begin(), sides_.end(), [&](const Sides &s) { return s.top == top; });
	if (sd == sides_.end()) {
		return Refusal::BadValue;
	}
	world_.set_side(columns_[sd->left].cells[1], columns_[sd->left].share, 0, held);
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
	const CellId head = columns_[sd->left].cells[1];
	const Refusal set = world_.set_divider(head, divider);
	if (set != Refusal::None) {
		return set;
	}
	world_.set_side(head, columns_[sd->left].share, 0, divider.thickness > 0.0); // (held while it stands; lifted, held no more)
	link_sides(top); // (every layer as its head)
	return Refusal::None;
}

Refusal Simulation::join_vessel(CellId top) {
	if (!is_split(top)) {
		return Refusal::BadValue;
	}
	if (std::find(joining_.begin(), joining_.end(), top) == joining_.end()) {
		joining_.push_back(top);
	}
	return Refusal::None;
}

void Simulation::join_sides(const Sides &sd) {
	const SpeciesTable &table = world_.species();
	const Column &l = columns_[sd.left], &r = columns_[sd.right];
	const size_t nr = r.cells.size();
	const auto kelvin_of = [this](CellId c) { return column_kelvin(c); };
	const Levels la = levels_of(world_, sd.top, l.cells, kelvin_of, [this](CellId c, double t) { return column_m3(c, t); }, l.share), lb = levels_of(world_, sd.top, r.cells, kelvin_of, [this](CellId c, double t) { return column_m3(c, t); }, r.share);
	size_t highest = 0, lowest = 0; // the left's layers that hold anything
	for (size_t i = 1; i < l.cells.size(); ++i) {
		if (!empty(world_.snapshot_cell(l.cells[i]))) {
			highest = highest == 0 ? i : highest;
			lowest = i;
		}
	}
	// each of the right's layers into the left's at its middle's height (over the left's: its topmost; under: its lowest)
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
		// its bubbles up its own side into the top first (a side edge is no gas path), then all the rest across
		const std::vector<SpeciesAmount> gas = part_of(r.cells[j], 1.0, phase_bit(Phase::Gas));
		if (!gas.empty()) {
			const Energy carried = enthalpy_carried(table, gas, column_kelvin(r.cells[j]));
			for (size_t k = j; k >= 1; --k) {
				const Refusal refused = transfer(r.up[k - 1], r.cells[k], gas, carried);
				CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			}
		}
		std::vector<SpeciesAmount> all = part_of(r.cells[j], 1.0, PHASES_ALL);
		pass(EdgeId{ sd.edge[into * nr + j] }, r.cells[j], all);
	}
}

void Simulation::close_joined() {
	if (joining_.empty()) {
		return;
	}
	find_columns();
	for (const CellId top : joining_) {
		const auto sd = std::find_if(sides_.begin(), sides_.end(), [&](const Sides &s) { return s.top == top; });
		if (sd == sides_.end()) {
			continue;
		}
		const std::vector<CellId> left = columns_[sd->left].cells;
		const CellId head = columns_[sd->right].cells[1];
		const Refusal closed = world_.unsplit(head);
			CHEM_ASSERT(closed == Refusal::None, refusal_text(closed));
		if (closed == Refusal::None) {
			for (size_t i = 1; i < left.size(); ++i) {
				world_.set_side(left[i], 0.0, 0);
			}
		}
		find_columns();
	}
	joining_.clear();
}

void Simulation::sideways() {
	find_columns();
	const SpeciesTable &table = world_.species();
	const double dt = step_seconds_;
	const size_t species_n = static_cast<size_t>(table.species_count());
	std::vector<double> flux(species_n), d_of(species_n), drift(species_n); // (Stage 444: drift)
	std::vector<char> scaled(species_n);
	const auto kelvin_of = [this](CellId c) { return column_kelvin(c); };
	for (const Sides &sd : sides_) {
		if (held_off(Process::Column, sd)) {
			continue; // (Stage 266)
		}
		const Column &l = columns_[sd.left], &r = columns_[sd.right];
		const Column *side[2] = { &l, &r };
		const CellMeta &top = world_.meta(sd.top);
		const size_t nr = r.cells.size();
		const bool joining = std::find(joining_.begin(), joining_.end(), sd.top) != joining_.end(); // (only sized)
		const CellMeta::Divider &divider = world_.meta(l.cells[1]).divider; // (Stage 112: no liquid runs across it)
		const bool parted = divider.thickness > 0.0;
		const auto edge_of = [&](size_t i, size_t j) { return EdgeId{ sd.edge[i * nr + j] }; }; // the left's i, the right's j
		const auto cell = [&](int k, size_t i) { return side[k]->cells[i]; };
		const auto state = [&](int k, size_t i) -> const CellState & { return world_.snapshot_cell(cell(k, i)); };
		const auto kelvin = [&](int k, size_t i) { return column_kelvin(cell(k, i)); };
		const auto liquid = [&](int k, size_t i) { return holds(table, state(k, i), Phase::Liquid); };
		const auto volume = [&](int k, size_t i) { return column_m3(cell(k, i), kelvin(k, i)); };
		const auto density = [&](int k, size_t i) { return column_density(cell(k, i), kelvin(k, i)); };
		// from side k's layer i to the other's layer j: `part` of its liquid with what is dissolved in it
		const auto across = [&](int k, size_t i, size_t j, std::vector<SpeciesAmount> &amounts) { pass(k == 0 ? edge_of(i, j) : edge_of(j, i), cell(k, i), amounts); };
		struct Summary {
			double v = 0.0, kg = 0.0;
			size_t high = 0, low = 0; // its topmost and lowest liquid layers (0: none)
		};
		const auto summary = [&](int k) {
			Summary out;
			for (size_t i = 1; i < side[k]->cells.size(); ++i) {
				if (liquid(k, i)) {
					const double v = volume(k, i);
					out.v += v;
					out.kg += density(k, i) * v;
					out.high = out.high == 0 ? i : out.high;
					out.low = i;
				}
			}
			return out;
		};
		// (Stage 909) side k's layer j as it stands at its top: what is dissolved there through the front under it, two uniform
		// media meeting `age` ago (each species' far value c_j + (c_j - c_b) s / (h_j - s - s h_j / h_b), s = sqrt(D age / pi)),
		// no further than a profile straight between the two middles puts it (a front long aged)
		const auto top_face = [&](int k, size_t j) {
			CellState face = state(k, j);
			const Column &c = *side[k];
			if (j + 1 >= c.cells.size() || !liquid(k, j + 1) || liquids_apart(table, state(k, j), state(k, j + 1))) {
				return face;
			}
			const Levels lv = levels_of(world_, sd.top, c.cells, kelvin_of, [this](CellId x, double t) { return column_m3(x, t); }, c.share);
			const double hj = lv.thick(j), hb = lv.thick(j + 1), dz = lv.middle[j] - lv.middle[j + 1];
			const double vj = volume(k, j), vb = volume(k, j + 1), age = world_.edges()[static_cast<size_t>(c.up[j].index)].age;
			if (!(hj > 0.0) || !(hb > 0.0) || !(dz > 0.0) || !(vj > 0.0) || !(vb > 0.0)) {
				return face;
			}
			const CellState &upper = state(k, j), &lower = state(k, j + 1);
			const double t = 0.5 * (kelvin(k, j) + kelvin(k, j + 1)), most = 0.5 * hj / dz;
			for (size_t x = either_from(upper.amount, lower.amount, 0); x < species_n; x = either_from(upper.amount, lower.amount, x + 1)) {
				const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(x) });
				if (def.phase != Phase::Aqueous) {
					continue;
				}
				const double sd_ = std::sqrt(std::max(diffusion(table, SpeciesId{ static_cast<int32_t>(x) }, t), 0.0) * age / 3.14159265358979323846);
				const double under = hj - sd_ - sd_ * hj / hb;
				const double phi = under > 0.0 ? std::min(sd_ / under, most) : most;
				const double cj = static_cast<double>(upper.amount[x]) / vj, cb = static_cast<double>(lower.amount[x]) / vb;
				face.amount[x] = std::llround(std::max(cj + (cj - cb) * phi, 0.0) * vj);
			}
			return face;
		};
		// (Stage 909) the front under side k's layer j thickened by a parcel's thickness: its age what a front that much wider
		// takes, at the parcel's dissolved matter's mean D
		const auto thicken = [&](int k, size_t j, const std::vector<SpeciesAmount> &parcel, double t) {
			const Column &c = *side[k];
			const EdgeId e = c.up[j];
			if (!world_.edges()[static_cast<size_t>(e.index)].column) {
				return;
			}
			CellState p;
			p.amount.assign(species_n, 0);
			double dn = 0.0, n = 0.0;
			for (const SpeciesAmount &m : parcel) {
				p.amount[static_cast<size_t>(m.species.index)] += m.amount.quanta;
				if (table.species(m.species).phase == Phase::Aqueous) {
					dn += diffusion(table, m.species, t) * static_cast<double>(m.amount.quanta);
					n += static_cast<double>(m.amount.quanta);
				}
			}
			const double hj = volume(k, j) > 0.0 ? levels_of(world_, sd.top, c.cells, kelvin_of, [this](CellId x, double tk) { return column_m3(x, tk); }, c.share).thick(j) : 0.0;
			const double across_m2 = hj > 0.0 ? volume(k, j) / hj : 0.0, d = n > 0.0 ? dn / n : 0.0;
			const double thick = across_m2 > 0.0 ? solution_m3(table, p, t > 0.0 ? t : T0) / across_m2 : 0.0;
			if (!(thick > 0.0) || !(d > 0.0)) {
				return;
			}
			const double was = world_.edges()[static_cast<size_t>(e.index)].age, root = std::sqrt(was) + thick / std::sqrt(3.14159265358979323846 * d);
			const Refusal set = world_.set_age(e, root * root);
			CHEM_ASSERT(set == Refusal::None, refusal_text(set));
			thickened_.push_back(Thickened{ e, root * root });
		};
		// (Stage 704) what runs across from side k's layer i lands on the other side at the height its density belongs at: merged
		// into a layer alike it, else a layer of its own between the lighter over it and the denser under it (`where`, where
		// given: each side's layers' places, those under a layer made moved a place)
		const auto land = [&](int k, size_t i, std::vector<SpeciesAmount> &parcel, std::vector<size_t> *where) {
			const int to = 1 - k;
			const Column &into = *side[to];
			std::vector<size_t> none;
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
				// (Stage 909, GAME_SPEC §6 "A front between two layers") lighter than the topmost layer: judged against its top, its
				// far face from the front under it (read through that front's profile), not its mean. Alike it, or no lighter, it
				// mixes into it; lighter than it, a layer of its own over it. Either way the front under it stands (a front's age is
				// never made again by a landing: one made again each step exchanges at sqrt(D / (pi dt)))
				if (denser == high) {
					const CellState face = top_face(to, high);
					double rho_face = 0.0, rho_from = 0.0; // (both by one law: the parcel's and its face's)
					if (contrast(table, from_state, from_k, face, kelvin(to, high)) < MERGE_BELOW ||
							(liquid_density(table, face, kelvin(to, high), rho_face) && liquid_density(table, from_state, from_k, rho_from) && rho_from >= rho_face)) {
						across(k, i, high, parcel);
						return;
					}
				} else if (above > 0 && denser == above + 1 && !liquids_apart(table, state(to, above), state(to, denser))) {
					// between two layers a front joins: into the nearer by density, the front between them the thicker by the
					// parcel's thickness (its age grown by what a front of that thickness takes)
					const size_t nearer = rho_in - density(to, above) <= density(to, denser) - rho_in ? above : denser;
					thicken(to, above, parcel, from_k);
					across(k, i, nearer, parcel);
					return;
				}
				size_t at = denser > 0 ? denser : low + 1;
				if (at >= into.cells.size()) {
					at = low; // (no place under it: it mixes into the lowest)
				} else if (!empty(state(to, at))) {
					if (make_room(into, at)) {
						for (size_t &w : where != nullptr ? where[to] : none) {
							w += w >= at ? 1 : 0; // (those from `at` down a place)
						}
					} else {
						at = denser > 0 ? denser : low; // (no room: it mixes into the nearest)
					}
				}
				across(k, i, at, parcel);
		};
		// the two surfaces at one level: what stands higher runs across from its topmost liquid, landing where its density
		// belongs (Stage 704: it went into the other's topmost, a dense solution mixed through the water there; Stage 785: a
		// membrane's levels free, its water crossing by its potential, below)
		const bool osmotic = divider.membrane() && !world_.ideal(Ideal::Osmosis, sd.top);
		if (!joining && !osmotic) {
			const Summary a = summary(0), b = summary(1);
			const double ha = height_of(top, a.v / l.share), hb = height_of(top, b.v / r.share);
			const int from = ha > hb ? 0 : 1;
			const Summary &f = from == 0 ? a : b;
			const double dv = from == 0 ? a.v * r.share - b.v * l.share : b.v * l.share - a.v * r.share;
			if (std::fabs(ha - hb) > LEVEL_WITHIN && f.high > 0 && dv > 0.0) {
				std::vector<SpeciesAmount> amounts = part_of(cell(from, f.high), std::min(dv / volume(from, f.high), ACROSS_AT_MOST), PHASES_LIQUID);
				land(from, f.high, amounts, nullptr);
			}
		}
		// The exchange by height: at each height the liquid runs across by the difference of the two sides' pressures
		// there (each side's weight of liquid over that height), less the one offset that leaves no net flow (the two
		// surfaces at one level), at c sqrt(|dp| / rho) a slice of the partition; c such that two even halves carry
		// Rotunno et al.'s flux across their lock (each layer half the depth at 0.4746 sqrt(g' H): c = 0.4746 3 / sqrt 2).
		// What runs across lands at the height its density belongs at on the other side: merged into a layer alike it,
		// else a layer of its own between the lighter over it and the denser under it. So a difference across relaxes
		// until the two sides' layers stand at the same heights, and the two are then one.
		if (!joining && !parted) {
			struct Piece {
				double bottom, top, rho;
				size_t at;
			};
			const auto pieces_of = [&](int k) {
				std::vector<Piece> out;
				const Levels lv = levels_of(world_, sd.top, side[k]->cells, kelvin_of, [this](CellId c, double t) { return column_m3(c, t); }, side[k]->share);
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
				// each side's piece at a height, and its pressure there over the room's
				const auto piece_at = [&](int k, double z) -> const Piece * {
					for (const Piece &p : pieces[k]) {
						if (z >= p.bottom && z < p.top) {
							return &p;
						}
					}
					return nullptr;
				};
				// (Stage 420) the vessel's field, a(d) = a0 + w2 d under the higher surface: the head over z is the
				// integral of rho a down to it, a0 sum(rho dh) and, where the field grows with depth, w2 sum(rho dh d_mid)
				const CellMeta &held = world_.meta(sd.top);
				const double level = std::max(surface[0], surface[1]);
				const auto pressure = [&](int k, double z) {
					double p = 0.0, deeper = 0.0;
					for (const Piece &q : pieces[k]) {
						const double hi = std::min(q.top, surface[k]), lo = std::max(q.bottom, z), dh = std::max(hi - lo, 0.0);
						p += q.rho * dh;
						if (held.field_gradient != 0.0 && dh > 0.0) {
							deeper += q.rho * dh * (level - 0.5 * (hi + lo));
						}
					}
					return held.field_gradient != 0.0 ? held.field * p + held.field_gradient * deeper : held.field * p;
				};
				struct Slice {
					double dp, width; // Pa (the left's over the right's), m^2 (its height times the partition's length there)
					const Piece *of[2];
				};
				std::vector<Slice> slices;
				double rho_sum = 0.0, rho_n = 0.0, lo = 0.0, hi = 0.0;
				for (size_t s = 0; s + 1 < cuts.size(); ++s) {
					const double z = 0.5 * (cuts[s] + cuts[s + 1]);
					const Piece *a = piece_at(0, z), *b = piece_at(1, z);
					if (a == nullptr || b == nullptr) {
						continue;
					}
					const double dp = pressure(0, z) - pressure(1, z);
					slices.push_back(Slice{ dp, (cuts[s + 1] - cuts[s]) * split_chord(area_at(top, z), l.share), { a, b } });
					rho_sum += a->rho + b->rho;
					rho_n += 2.0;
					lo = slices.size() == 1 ? dp : std::min(lo, dp);
					hi = slices.size() == 1 ? dp : std::max(hi, dp);
				}
				const double rho = rho_n > 0.0 ? rho_sum / rho_n : 0.0;
				const double c = LOCK_FRONT * 3.0 / std::sqrt(2.0);
				const auto speed = [&](double dp) { return dp >= 0.0 ? c * std::sqrt(dp / rho) : -c * std::sqrt(-dp / rho); };
				const auto net = [&](double offset) {
					double q = 0.0;
					for (const Slice &sl : slices) {
						q += speed(sl.dp - offset) * sl.width;
					}
					return q;
				};
				if (rho > 0.0 && hi - lo > OVERTURN_BELOW * rho * field_at(held, 0.5 * depth) * depth) {
					// the offset that leaves no net flow (the flow falls as the offset rises)
					double a = lo, b = hi;
					for (int it = 0; it < 80; ++it) {
						const double m = 0.5 * (a + b);
						(net(m) > 0.0 ? a : b) = m;
					}
					const double offset = 0.5 * (a + b);
					// what each piece gives across this step, m^3 (the left's from those that run right, the right's left)
					std::vector<double> gives[2] = { std::vector<double>(l.cells.size(), 0.0), std::vector<double>(nr, 0.0) };
					for (const Slice &sl : slices) {
						const double q = speed(sl.dp - offset) * sl.width * dt;
						const int from = q > 0.0 ? 0 : 1;
						gives[from][sl.of[from]->at] += std::fabs(q);
					}
					// each side's layers where they are now (a layer made in the other moves those under it a place)
					std::vector<size_t> where[2];
					for (int k = 0; k < 2; ++k) {
						where[k].resize(side[k]->cells.size());
						for (size_t i = 0; i < where[k].size(); ++i) {
							where[k][i] = i;
						}
					}
					// what arrives on the other side from side k's layer i: at the height its density belongs at there
					const auto intrude = [&](int k, size_t i, double part) {
						std::vector<SpeciesAmount> parcel = part_of(cell(k, i), part, PHASES_LIQUID);
						if (parcel.empty()) {
							return;
						}
						land(k, i, parcel, where);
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
		// (Stage 785, GAME_SPEC §6 "A membrane") water crosses a membrane by its chemical potential: at each height,
		// Kedem and Katchalsky's J_v = L_p (dP - sigma dPi) as an affinity, L_p (dp + (RT / V_w) d ln a_w), dp the two
		// sides' heads there and a_w each side's layer's own (Pitzer's), a crossing solute's share of it at its reflection.
		// (Stage 1463) Each side's osmotic pressure is its own solutes', each at its own reflection (sum sigma_i dPi_i,
		// `membrane::driving`), so against a leaky solute the water may run up its own potential (negative osmosis): what
		// it carries of that solute, down the solute's, pays for it (Spiegler and Kedem's, `membrane::drag`), and the
		// entropy made is never below nought (T2). At most half the way to one potential in a step (the heads' stiffness, rho a
		// over each side's area, and the activities', RT / V_w^2 their osmotic moles over their water's square), never
		// past the receiving side's room, nor more of a layer's water than ACROSS_AT_MOST
		if (!joining && osmotic) {
			const SpeciesId water = table.find("water");
			const CellMeta &held = world_.meta(sd.top);
			if (water.index >= 0) {
				struct Face {
					double bottom, top;
					size_t at;
				};
				std::vector<Face> faces[2];
				double surface[2] = { 0.0, 0.0 };
				membrane::Sums sums(species_n); // (Stage 900: the crossing's pieces, membrane.cpp)
				const double *held_mol = sums.held_mol, *osmotic_mol = sums.osmotic_mol, *liquid_m3 = sums.liquid_m3;
				std::vector<double> ln_a[2];
				for (int k = 0; k < 2; ++k) {
					const Levels lv = levels_of(world_, sd.top, side[k]->cells, kelvin_of, [this](CellId c, double t) { return column_m3(c, t); }, side[k]->share);
					ln_a[k].assign(side[k]->cells.size(), 0.0);
					for (size_t i = 1; i < side[k]->cells.size(); ++i) {
						if (!liquid(k, i) || !(lv.top[i] > lv.bottom[i])) {
							continue;
						}
						if (!membrane::gather(table, state(k, i), water, volume(k, i), k, sums, ln_a[k][i])) {
							continue;
						}
						faces[k].push_back(Face{ lv.bottom[i], lv.top[i], i });
						surface[k] = std::max(surface[k], lv.top[i]);
					}
				}
				if (!faces[0].empty() && !faces[1].empty() && held_mol[0] > 0.0 && held_mol[1] > 0.0) {
					const double kelvin_mean = 0.5 * (kelvin(0, faces[0].front().at) + kelvin(1, faces[1].front().at));
					const double v_w = molar_volume_at(table, table.species(water), kelvin_mean);
					const double rt_v = GAS_CONSTANT * kelvin_mean / v_w;
					const membrane::Driving driving = membrane::driving(table, divider, sums);
					const double level = std::max(surface[0], surface[1]);
					const auto pressure = [&](int k, double z) { // side k's head over z, its own surface's
						double p = 0.0, deeper = 0.0;
						for (const Face &f : faces[k]) {
							const double hi = std::min(f.top, surface[k]), lo = std::max(f.bottom, z), dh = std::max(hi - lo, 0.0);
							const double rho = density(k, f.at);
							p += rho * dh;
							if (held.field_gradient != 0.0 && dh > 0.0) {
								deeper += rho * dh * (level - 0.5 * (hi + lo));
							}
						}
						return held.field_gradient != 0.0 ? held.field * p + held.field_gradient * deeper : held.field * p;
					};
					const auto face_at = [&](int k, double z) -> const Face * {
						for (const Face &f : faces[k]) {
							if (z >= f.bottom && z < f.top) {
								return &f;
							}
						}
						return nullptr;
					};
					const double depth = std::min(surface[0], surface[1]);
					std::vector<double> cuts{ 0.0, depth };
					for (const std::vector<Face> &fs : faces) {
						for (const Face &f : fs) {
							for (const double z : { f.bottom, f.top }) {
								if (z > 0.0 && z < depth) {
									cuts.push_back(z);
								}
							}
						}
					}
					std::sort(cuts.begin(), cuts.end());
					cuts.erase(std::unique(cuts.begin(), cuts.end()), cuts.end());
					struct Flow {
						size_t from_at, to_at;
						int from;
						double m3; // this step's
						double m2; // (Stage 1463) the faces' overlap it crosses
					};
					std::vector<Flow> flows;
					double net = 0.0, drive_area = 0.0, area = 0.0; // m^3 left to right; Pa m^2; m^2
					for (size_t s = 0; s + 1 < cuts.size(); ++s) {
						const double z = 0.5 * (cuts[s] + cuts[s + 1]);
						const Face *a = face_at(0, z), *b = face_at(1, z);
						if (a == nullptr || b == nullptr) {
							continue;
						}
						const double width = (cuts[s + 1] - cuts[s]) * split_chord(area_at(top, z), l.share);
						const double drive = membrane_drive(pressure(0, z) - pressure(1, z), ln_a[0][a->at], ln_a[1][b->at], kelvin_mean, v_w, driving.share[0], driving.share[1]); // the left's water's over the right's
						const double q = membrane::flow(divider, drive, width, dt);
						if (q != 0.0) {
							flows.push_back(Flow{ q > 0.0 ? a->at : b->at, q > 0.0 ? b->at : a->at, q > 0.0 ? 0 : 1, std::fabs(q), width });
						}
						net += q;
						drive_area += drive * width;
						area += width;
					}
					if (!flows.empty() && area > 0.0) {
						// half the way to one potential: the drive falls by `stiff` a cubic metre carried left to right
						double stiff = 0.0;
						for (int k = 0; k < 2; ++k) {
							const double across_m2 = surface[k] > 0.0 ? liquid_m3[k] / surface[k] : 0.0;
							stiff += membrane::stiffness(held.field, density(0, faces[0].front().at) + density(1, faces[1].front().at), across_m2, rt_v, driving.share[k], osmotic_mol[k], held_mol[k], v_w);
						}
						const double drive_mean = drive_area / area;
						double scale = membrane::half_way(net, drive_mean, stiff);
						// never past the receiving side's room (its share of the vessel's whole)
						const double whole = top.column_volume;
						for (int k = 0; k < 2; ++k) {
							const double room = side[k]->share * whole - liquid_m3[k], in = k == 1 ? net : -net;
							if (whole > 0.0) {
								scale = membrane::room_cap(scale, in, room);
							}
						}
						for (const Flow &f : flows) {
							const CellState &c = state(f.from, f.from_at);
							const int64_t q = membrane::water_quanta(c, water, f.m3 * scale, v_w);
							if (q > 0) {
								std::vector<SpeciesAmount> amounts{ SpeciesAmount{ water, Amount{ q } } };
								// (Stage 882) what crosses is carried with it at 1 - its reflection
								const int to = 1 - f.from;
								const double v_from = volume(f.from, f.from_at), v_to = volume(to, f.to_at), carried_m3 = static_cast<double>(q) * MOL_PER_QUANTUM * v_w;
								membrane::drag(table, divider, c, state(to, f.to_at), v_from, v_to, carried_m3, f.m2 * dt, kelvin_mean, amounts);
								across(f.from, f.from_at, f.to_at, amounts);
							}
						}
					}
				}
			}
		}
		// what lies beside each other across the overlap of their heights, at the half-widths' distance
		std::vector<EdgeId> faced; // (Stage 112: the side edges whose two layers face each other with liquid)
		const Levels la = levels_of(world_, sd.top, l.cells, kelvin_of, [this](CellId c, double t) { return column_m3(c, t); }, l.share), lb = levels_of(world_, sd.top, r.cells, kelvin_of, [this](CellId c, double t) { return column_m3(c, t); }, r.share);
		// stirred: its turbulence, u = (epsilon w)^(1/3) across the vessel's width w (Kolmogorov's), exchanges what
		// faces across as far as the two are one
		const Summary sa = summary(0), sb = summary(1);
		const double stir = !parted && sa.kg + sb.kg > 0.0 && top.stirring > 0.0 ? cbrt(top.stirring / (sa.kg + sb.kg) * split_chord(area_at(top, 0.0), l.share)) : 0.0;
		for (size_t i = 1; i < l.cells.size() && !joining; ++i) {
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
				const double whole = area_at(top, 0.5 * (lo + hi)), chord = split_chord(whole, l.share);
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
				// across the gradient between them, of its age (a divider's slab in series: its thickness at D over its
				// formation factor, a path that much longer); its age a step on, the two facing each other
				const EdgeId e = edge_of(i, j);
				const double age = world_.edges()[static_cast<size_t>(e.index)].age;
				if (!world_.ideal(Ideal::Diffusion, sd.top)) { // (Stage 270, M2 off: none across its sides)
					activity_drift(table, state(0, i), kelvin(0, i), volume(0, i), state(1, j), kelvin(1, j), volume(1, j), drift); // (Stage 444)
					diffusion_moves(table, state(0, i), state(1, j), volume(0, i), volume(1, j), whole / (2.0 * chord), (hi - lo) * chord, 0.5 * (kelvin(0, i) + kelvin(1, j)), dt,
							flux, scaled, d_of, to_right, to_left, age, divider.thickness * divider.formation,
							[this, e](size_t s, double quanta) { return carry_over(carry_key(Process::Column, e.index, static_cast<int32_t>(s)), quanta); }, &drift);
				}
				if (osmotic && !divider.solutes.empty() && !world_.ideal(Ideal::Diffusion, sd.top)) {
					// (Stage 882) a solute of the membrane's own list crosses at its own permeability, J = P_s dc over the
					// faces' overlap, at most half the way to one concentration a step, not by its D over the slab
					membrane::own_solutes(divider, state(0, i), state(1, j), vi, vj, hi - lo, chord, dt, to_right, to_left);
				}
				membrane::hold(table, divider, to_right, to_left); // (Stage 785) a membrane holds back what is heavier than its cut-off
				across(0, i, j, to_right);
				across(1, j, i, to_left);
				faced.push_back(e);
			}
		}
		// each gradient a step older where its two layers faced each other; one between two that do not is none (two that
		// come to face each other meet as at a sharp step)
		// (Stage 119: sorted, and searched by halves, not end to end: a split vessel of many layers faced its layers'
		// every pair, and a step's search went as their square)
		const auto by_index = [](EdgeId a, EdgeId b) { return a.index < b.index; };
		std::sort(faced.begin(), faced.end(), by_index);
		for (size_t at = 0; at < sd.edge.size(); ++at) {
			if (sd.edge[at] < 0) {
				continue;
			}
			const EdgeId e{ sd.edge[at] };
			const double was = world_.edges()[static_cast<size_t>(e.index)].age;
			const double now = std::binary_search(faced.begin(), faced.end(), e, by_index) ? was + dt : 0.0;
			if (now != was) {
				const Refusal set = world_.set_age(e, now);
				CHEM_ASSERT(set == Refusal::None, refusal_text(set));
			}
		}
		// the top is the size both sides' layers leave it
		double below = 0.0;
		for (const Column *c : side) {
			for (size_t i = 1; i < c->cells.size(); ++i) {
				const Fill f = fill_of(table, world_.snapshot_cell(c->cells[i]), column_kelvin(c->cells[i]), &world_.open_meta());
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

// (Stage 900, GAME_SPEC §6 "A membrane between two vessels") A vessel whose mouth is a membrane set in another's liquid:
// the inner's lowest wet cell and the outer's at the mouth's height face each other across it (the outer dry there:
// nothing). Water crosses by Kedem and Katchalsky's drive as between a split vessel's sides, its dp the inner's head over
// its own floor (the membrane) less the outer's over the mouth's height, each to its own surface in its own top's field,
// with each top's own pressure over the room's where it is sealed; its stiffness each column's by its own area at its
// surface; at most half the way to one potential, never past either's room. What is dissolved crosses the membrane's
// slab, its own listed solutes at their own permeability, the heavy held (membrane.cpp's pieces, as sideways has them).
// Both columns weighed in the outer's frame (the inner's floor the mouth's height over the outer's).
void Simulation::across_mouths() {
	find_columns();
	const SpeciesTable &table = world_.species();
	const SpeciesId water = table.find("water");
	if (water.index < 0 || mouths_.empty()) {
		return;
	}
	const double dt = step_seconds_;
	const size_t species_n = static_cast<size_t>(table.species_count());
	std::vector<double> flux(species_n), d_of(species_n), drift(species_n);
	std::vector<char> scaled(species_n);
	const bool weighs = world_.thermal() && world_.gravity_cell().index >= 0;
	const std::vector<Mouths> mouths = mouths_; // (what crosses changes no topology)
	for (const Mouths &mo : mouths) {
		if (held_off(Process::Column, mo)) {
			continue; // (K0)
		}
		const Column &in = columns_[mo.inner], &out = columns_[mo.outer];
		const Column *col[2] = { &in, &out };
		const CellMeta::Mouth mouth = world_.meta(in.top).mouth;
		const CellMeta::Divider &divider = mouth.membrane;
		const size_t no = out.cells.size();
		const std::vector<Wet> wet[2] = { wet_spans(in), wet_spans(out) };
		// the pair facing at the mouth: the inner's lowest wet cell, the outer's whose span holds the mouth's height
		const Wet *face[2] = { nullptr, nullptr };
		double surface[2] = { 0.0, 0.0 }, liquid_m3[2] = { 0.0, 0.0 };
		for (int k = 0; k < 2; ++k) {
			for (const Wet &w : wet[k]) {
				surface[k] = std::max(surface[k], w.top);
				liquid_m3[k] += column_m3(w.cell, column_kelvin(w.cell));
				if (k == 0 ? (face[0] == nullptr || w.bottom < face[0]->bottom) : (w.bottom <= mouth.height && mouth.height < w.top)) {
					face[k] = &w;
				}
			}
		}
		EdgeId e{};
		if (face[0] != nullptr && face[1] != nullptr) {
			const auto i = static_cast<size_t>(std::find(in.cells.begin(), in.cells.end(), face[0]->cell) - in.cells.begin());
			const auto j = static_cast<size_t>(std::find(out.cells.begin(), out.cells.end(), face[1]->cell) - out.cells.begin());
			e = i < in.cells.size() && j < no ? EdgeId{ mo.edge[i * no + j] } : EdgeId{};
		}
		bool faced = false;
		if (e.index >= 0) {
			const CellId cell[2] = { face[0]->cell, face[1]->cell };
			const double kelvin[2] = { column_kelvin(cell[0]), column_kelvin(cell[1]) };
			const auto volume = [&](int k) { return column_m3(cell[k], kelvin[k]); };
			const auto state = [&](int k) -> const CellState & { return world_.snapshot_cell(cell[k]); };
			membrane::Sums sums(species_n);
			double ln_a[2] = { 0.0, 0.0 };
			if (membrane::gather(table, state(0), water, volume(0), 0, sums, ln_a[0]) && membrane::gather(table, state(1), water, volume(1), 1, sums, ln_a[1]) &&
					sums.held_mol[0] > 0.0 && sums.held_mol[1] > 0.0) {
				faced = true;
				double before[2] = { 0.0, 0.0 }, warmth[2] = { 0.0, 0.0 }, weighed_surface[2] = { -1.0, -1.0 };
				std::vector<uint64_t> revisions[2];
				if (weighs) {
					for (int k = 0; k < 2; ++k) {
						before[k] = column_potential(*col[k], weighed_surface[k]);
						if (k == 0 && mouth.height != 0.0) {
							before[k] += raised_potential(in, mouth.height);
						}
						warmth[k] = column_warmth(*col[k]);
						for (const CellId c : col[k]->cells) {
							revisions[k].push_back(world_.matter_revision(c));
						}
					}
				}
				const bool osmotic = !world_.ideal(Ideal::Osmosis, in.top);
				const double kelvin_mean = 0.5 * (kelvin[0] + kelvin[1]);
				const double v_w = molar_volume_at(table, table.species(water), kelvin_mean);
				const double rt_v = GAS_CONSTANT * kelvin_mean / v_w;
				const membrane::Driving driving = osmotic ? membrane::driving(table, divider, sums) : membrane::Driving{ { 0.0, 0.0 } }; // (the knob M13 off: by dp alone)
				// each column's head over `from` to its own surface, in its own top's field, and its top's pressure over
				// the room's where it is sealed
				const auto head = [&](int k, double from) {
					const CellMeta &m = world_.meta(col[k]->top);
					double p = 0.0, deeper = 0.0;
					for (const Wet &w : wet[k]) {
						const double hi = std::min(w.top, surface[k]), lo = std::max(w.bottom, from), dh = std::max(hi - lo, 0.0);
						if (dh > 0.0) {
							const double rho = column_density(w.cell, column_kelvin(w.cell));
							p += rho * dh;
							deeper += rho * dh * (surface[k] - 0.5 * (hi + lo));
						}
					}
					const double gas = m.sealed ? thermal(col[k]->top).pressure - world_.room_pressure() : 0.0;
					return (m.field_gradient != 0.0 ? m.field * p + m.field_gradient * deeper : m.field * p) + gas;
				};
				const double drive = membrane_drive(head(0, 0.0) - head(1, mouth.height), ln_a[0], ln_a[1], kelvin_mean, v_w, driving.share[0], driving.share[1]); // the inner's water's over the outer's
				const double q = membrane::flow(divider, drive, mouth.area, dt); // m^3, the inner's to the outer's
				if (q != 0.0) {
					double stiff = 0.0;
					for (int k = 0; k < 2; ++k) {
						const CellMeta &m = world_.meta(col[k]->top);
						const double across_m2 = area_at(m, surface[k]);
						const double rho = column_density(cell[k], kelvin[k]);
						stiff += membrane::stiffness(m.field, rho + rho, across_m2, rt_v, driving.share[k], sums.osmotic_mol[k], sums.held_mol[k], v_w);
					}
					double scale = membrane::half_way(q, drive, stiff);
					for (int k = 0; k < 2; ++k) {
						const double whole = world_.meta(col[k]->top).column_volume;
						if (whole > 0.0) {
							scale = membrane::room_cap(scale, k == 1 ? q : -q, whole - liquid_m3[k]);
						}
					}
					const int from = q > 0.0 ? 0 : 1, to = 1 - from;
					const int64_t n = osmotic ? membrane::water_quanta(state(from), water, std::fabs(q) * scale, v_w) : 0;
					if (!osmotic && volume(from) > 0.0) {
						// (the knob M13 off: no reflection, a porous divider's limit) the solution runs across whole, by its heads
						std::vector<SpeciesAmount> amounts = part_of(cell[from], std::min(std::fabs(q) * scale / volume(from), ACROSS_AT_MOST), PHASES_LIQUID);
						pass(e, cell[from], amounts);
					}
					if (n > 0) {
						std::vector<SpeciesAmount> amounts{ SpeciesAmount{ water, Amount{ n } } };
						const double carried_m3 = static_cast<double>(n) * MOL_PER_QUANTUM * v_w;
						membrane::drag(table, divider, state(from), state(to), volume(from), volume(to), carried_m3, mouth.area * dt, kelvin_mean, amounts);
						pass(e, cell[from], amounts);
					}
				}
				// what is dissolved: across the membrane's slab at its D, of its gradient's age; its own listed solutes at
				// their own permeability; the heavy held
				std::vector<SpeciesAmount> to_out, to_in;
				const double va = volume(0), vb = volume(1);
				if (!world_.ideal(Ideal::Diffusion, in.top) && va > 0.0 && vb > 0.0) {
					const double age = world_.edges()[static_cast<size_t>(e.index)].age;
					const double dz = 0.5 * ((face[0]->top - face[0]->bottom) + (face[1]->top - face[1]->bottom));
					activity_drift(table, state(0), kelvin[0], va, state(1), kelvin[1], vb, drift);
					diffusion_moves(table, state(0), state(1), va, vb, dz, mouth.area, kelvin_mean, dt, flux, scaled, d_of, to_out, to_in, age, divider.thickness * divider.formation,
							[this, e](size_t sp, double quanta) { return carry_over(carry_key(Process::Column, e.index, static_cast<int32_t>(sp)), quanta); }, &drift);
					if (osmotic && !divider.solutes.empty()) {
						membrane::own_solutes(divider, state(0), state(1), va, vb, 1.0, mouth.area, dt, to_out, to_in);
					}
				}
				membrane::hold(table, divider, to_out, to_in);
				pass(e, cell[0], to_out);
				pass(e, cell[1], to_in);
				if (weighs) {
					weigh_column(in, before[0], warmth[0], weighed_surface[0], revisions[0], 0.0, mouth.height);
					weigh_column(out, before[1], warmth[1], weighed_surface[1], revisions[1]);
				}
			}
		}
		// each gradient a step older where its two cells faced each other; any other none
		for (const int32_t x : mo.edge) {
			if (x < 0) {
				continue;
			}
			const double was = world_.edges()[static_cast<size_t>(x)].age;
			const double now = faced && x == e.index ? was + dt : 0.0;
			if (now != was) {
				const Refusal set = world_.set_age(EdgeId{ x }, now);
				CHEM_ASSERT(set == Refusal::None, refusal_text(set));
			}
		}
	}
}

// (Stage 95) the same measure for a tube's slugs
bool slugs_alike(const SpeciesTable &table, const CellState &a, double kelvin_a, const CellState &b, double kelvin_b) {
	return contrast(table, a, kelvin_a, b, kelvin_b) < MERGE_BELOW;
}

bool slugs_unlike(const SpeciesTable &table, const CellState &a, double kelvin_a, const CellState &b, double kelvin_b) {
	return contrast(table, a, kelvin_a, b, kelvin_b) > SPLIT_ABOVE;
}

// (Stage 697, GAME_SPEC §6 Blending) Grenville and Nienow's blend time, its power written out (no speed, no power number)
double blend_seconds(double watts, double stirrer_m, double width_m, double density) {
	if (!(watts > 0.0) || !(width_m > 0.0) || !(density > 0.0)) {
		return std::numeric_limits<double>::infinity();
	}
	const double d = stirrer_m > 0.0 ? stirrer_m : width_m;
	return builtin_flow().blend * width_m * width_m * cbrt(density / (watts * d));
}

double blend_share(double seconds, double theta) {
	if (!(seconds > 0.0)) {
		return 0.0;
	}
	if (!(theta < std::numeric_limits<double>::infinity())) {
		return 0.0;
	}
	// 1 - (1 - h)^(t / theta), as -expm1(t / theta ln(1 - h)): exact for a short step
	return -expm1(seconds / theta * log(1.0 - builtin_flow().blend_homogeneity));
}

double axial_dispersion(double gas_m_s, double column_m) {
	if (!(gas_m_s > 0.0) || !(column_m > 0.0)) {
		return 0.0;
	}
	const std::array<double, 3> &k = builtin_flow().dispersion;
	const double fr = gas_m_s / std::sqrt(STANDARD_GRAVITY * column_m);
	return gas_m_s * column_m * (1.0 + k[1] * chem::pow(fr, k[2])) / (k[0] * fr);
}

std::vector<Simulation::Wet> Simulation::wet_spans(const Column &col) {
	std::vector<Wet> out;
	const SpeciesTable &table = world_.species();
	double floor = 0.0; // (the top's own liquid stands on its layers')
	if (col.cells.size() > 1) {
		std::vector<double> bottom, top;
		column_spans(col, bottom, top);
		for (size_t i = 1; i < col.cells.size(); ++i) {
			if (column_m3(col.cells[i], thermal(col.cells[i]).temperature) > 0.0 && top[i] > bottom[i]) {
				out.push_back(Wet{ col.cells[i], bottom[i], top[i] });
				floor = std::max(floor, top[i]);
			}
		}
	}
	const CellMeta &m = world_.meta(col.top);
	const double kelvin = thermal(col.top).temperature;
	const double area = column_area(m, floor) * col.share;
	if (area > 0.0 && column_m3(col.top, kelvin) > 0.0) {
		const Fill f = fill_of(table, world_.snapshot_cell(col.top), kelvin, &m);
		if (f.defined && f.condensed > 0.0) {
			out.push_back(Wet{ col.top, floor, floor + f.condensed / area });
		}
	}
	return out;
}

// (Stage 110, GAME_SPEC §6) each tube's end whose port lies in a layer with liquid, its end slug holding liquid too:
// an edge between them that lets only what is dissolved through, made once (a vessel split in two sides is passed by:
// its port's side is not known here)
void Simulation::touch_ports() {
	ports_.clear();
	const SpeciesTable &table = world_.species();
	const std::span<const Tube> tubes = world_.tubes();
	if (tubes.empty()) {
		return;
	}
	find_columns();
	for (size_t t = 0; t < tubes.size(); ++t) {
		const Tube &tube = tubes[t];
		if (tube.off || tube.cells.empty()) {
			continue;
		}
		for (const bool end_b : { false, true }) {
			const EdgeId end = end_b ? tube.end_b : tube.end_a;
			if (end.index < 0) {
				continue;
			}
			const Edge e = world_.edges()[static_cast<size_t>(end.index)]; // (a copy: an edge made below may move them)
			// its end slug: the first from that end that holds a span (an end's own cell is kept free, Stage 95)
			CellId slug;
			for (size_t k = 0; k < tube.cells.size() && slug.index < 0; ++k) {
				const CellId c = tube.cells[end_b ? tube.cells.size() - 1 - k : k];
				slug = world_.meta(c).volume > 0.0 ? c : slug;
			}
			if (slug.index < 0 || !e.open || e.frozen || !(e.port_b < PORT_TOP) || !(column_m3(slug, thermal(slug).temperature) > 0.0)) {
				continue;
			}
			const CellId vessel = e.a == (end_b ? tube.cells.back() : tube.cells.front()) ? e.b : e.a;
			const uint8_t side = end_b ? tube.side_b : tube.side_a; // (Stage 139: in a split vessel, its side's layers)
			for (const Column &col : columns_) {
				if (!(col.top == vessel) || (col.share < 1.0 && col.side != side)) {
					continue;
				}
				for (const Wet &wet : wet_spans(col)) {
					if (!(e.port_b >= wet.bottom && e.port_b < wet.top)) {
						continue;
					}
					const CellId layer = wet.cell;
					EdgeId edge;
					const auto &edges = world_.edges();
					for (const int32_t k : world_.edges_of(slug)) { // (Stage 267: the slug's own, in order)
						const Edge &x = edges[static_cast<size_t>(k)];
						if (x.open && x.phases == phase_bit(Phase::Aqueous) && ((x.a == slug && x.b == layer) || (x.b == slug && x.a == layer))) {
							edge = EdgeId{ k };
							break;
						}
					}
					if (edge.index < 0 && world_.connect(slug, layer, phase_bit(Phase::Aqueous), &edge) != Refusal::None) {
						continue;
					}
					ports_.push_back(Port{ static_cast<int>(t), end_b, slug, layer, edge });
				}
			}
		}
	}
	(void)table;
}

void Simulation::cross_tubes() {
	touch_ports();
	const SpeciesTable &table = world_.species();
	const std::span<const Tube> tubes = world_.tubes();
	if (tubes.empty()) {
		return;
	}
	const Process was = process_;
	process_ = Process::Column;
	const double dt = step_seconds();
	const size_t n = static_cast<size_t>(table.species_count());
	std::vector<double> flux(n), d_of(n), drift(n); // (Stage 444: drift)
	std::vector<char> scaled(n);
	std::vector<SpeciesAmount> ab, ba;
	std::vector<EdgeId> crossed;
	// across `edge` from a to b: each at its liquid's volume, `dz` between their middles through `across`; the edge's
	// gradient's age
	const auto cross = [&](EdgeId edge, CellId a, CellId b, double dz, double across) {
		if (world_.held_off(Process::Column, world_.edges()[static_cast<size_t>(edge.index)])) {
			return; // (Stage 266)
		}
		const double ka = thermal(a).temperature, kb = thermal(b).temperature;
		const double va = column_m3(a, ka), vb = column_m3(b, kb);
		if (!(va > 0.0) || !(vb > 0.0) || !(dz > 0.0) || !(across > 0.0)) {
			return;
		}
		// (Stage 256) what is dissolved moves only between two solutions: a liquid that holds no solvent (mercury's slug
		// beside a gas's film of water) takes none (X2), as a column's immiscible boundary passes none
		if (!(mixtures(a).solvent > 0.0) || !(mixtures(b).solvent > 0.0)) {
			return;
		}
		const double age = world_.edges()[static_cast<size_t>(edge.index)].age;
		activity_drift(table, world_.snapshot_cell(a), ka, va, world_.snapshot_cell(b), kb, vb, drift); // (Stage 444)
		diffusion_moves(table, world_.snapshot_cell(a), world_.snapshot_cell(b), va, vb, dz, across, 0.5 * (ka + kb), dt, flux, scaled, d_of, ab, ba, age, 0.0,
				[this, edge](size_t sp, double quanta) { return carry_over(carry_key(Process::Column, edge.index, static_cast<int32_t>(sp)), quanta); }, &drift);
		if (!ab.empty()) {
			const Refusal r = transfer(edge, a, ab, enthalpy_carried(table, world_.snapshot_cell(a), ab, ka));
			CHEM_ASSERT(r == Refusal::None, refusal_text(r));
		}
		if (!ba.empty()) {
			const Refusal r = transfer(edge, b, ba, enthalpy_carried(table, world_.snapshot_cell(b), ba, kb));
			CHEM_ASSERT(r == Refusal::None, refusal_text(r));
		}
		crossed.push_back(edge);
	};
	// each port: the slug's half its length in the tube, the layer's the mouth's own reach, the bore's radius
	for (const Port &p : ports_) {
		const Tube &tube = tubes[static_cast<size_t>(p.tube)];
		const double section = tube.section(), length = world_.meta(p.slug).volume / section;
		cross(p.edge, p.slug, p.layer, 0.5 * length + 0.5 * tube.bore, section);
	}
	// along each tube's runs between two slugs of liquid, their middles apart
	for (const Tube &tube : tubes) {
		if (tube.off) {
			continue;
		}
		const double section = tube.section();
		for (size_t i = 0; i + 1 < tube.cells.size() && i < tube.runs.size(); ++i) {
			const CellId a = tube.cells[i], b = tube.cells[i + 1];
			const Edge &e = world_.edges()[static_cast<size_t>(tube.runs[i].index)];
			if (!e.open || e.frozen || !(world_.meta(a).volume > 0.0) || !(world_.meta(b).volume > 0.0)) {
				continue;
			}
			cross(tube.runs[i], a, b, 0.5 * (world_.meta(a).volume + world_.meta(b).volume) / section, section);
		}
	}
	// each gradient a step older where its two faced each other with liquid; a port's or a run's that did not, none
	std::sort(crossed.begin(), crossed.end(), [](EdgeId x, EdgeId y) { return x.index < y.index; });
	const auto age_of = [&](EdgeId e) {
		const double was = world_.edges()[static_cast<size_t>(e.index)].age;
		const double now = std::binary_search(crossed.begin(), crossed.end(), e, [](EdgeId x, EdgeId y) { return x.index < y.index; }) ? std::max(was, 0.0) + dt : 0.0;
		if (now != was) {
			const Refusal r = world_.set_age(e, now);
			CHEM_ASSERT(r == Refusal::None, refusal_text(r));
		}
	};
	for (const Port &p : ports_) {
		age_of(p.edge);
	}
	for (const Tube &tube : tubes) {
		if (!tube.off) {
			for (const EdgeId run : tube.runs) {
				if (run.index >= 0 && world_.edges()[static_cast<size_t>(run.index)].open) {
					age_of(run);
				}
			}
		}
	}
	process_ = was;
}

bool drops_in(const SpeciesTable &table, const CellState &cell, double kelvin, double field, DropsIn &out, bool soap) {
	TwoLiquids two;
	if (!as_two(table, cell, kelvin, field, two, soap)) {
		return false;
	}
	out = DropsIn{ two.pair, two.light_m3, two.dense_m3, std::move(two.light), std::move(two.dense) };
	return true;
}

} // namespace chem
