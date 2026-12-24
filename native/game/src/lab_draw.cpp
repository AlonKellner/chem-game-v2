// A draw by height (Stage 474, T-SEP-4; GAME_SPEC §13 `fill` at a height, §18 DR1)
#include "lab_impl.hpp"

#include <algorithm>

#include "chem/math.hpp"
#include "lab/draw.hpp"
#include "lab/flocs.hpp"
#include "lab/reasons.hpp"

namespace lab {

namespace {

// (Stage 316) a solid of fewer grains than flocs::SETTLING_GRAINS lies whole: a lump is not drawn
bool lump_of(const CellState &c, size_t s) {
	return !(s < c.particles.size() && c.particles[s] >= flocs::SETTLING_GRAINS);
}

// the profile's mean over a part of a layer: sixteen equal volumes of it, each at its middle's height
constexpr int PROFILE_PARTS = 16;
// the slab's length found again at most this many times, to the volume asked within a billionth of it
constexpr int SIZE_ROUNDS = 8;

} // namespace

auto Lab::Impl::draw_at(const Item &x, double m3, double at_m, Draw &out, std::string &why) -> bool {
	out = Draw{};
	const glass::Vessel *g = x.glassware.empty() ? nullptr : glass::find(x.glassware, x.nominal_ml);
	if (g == nullptr) {
		why = refuse("has_no_inside_draw_by_height", "\"{id}\" has no inside to draw from by height", { { "id", x.id } });
		return false;
	}
	// its column from its foot up: the layers of its first side's chain, then its top
	std::vector<CellId> cells;
	const std::vector<std::vector<CellId>> chains = chains_of(x);
	if (!chains.empty()) {
		cells.assign(chains.front().rbegin(), chains.front().rend());
	}
	cells.push_back(x.cell);
	const Whole all = whole_of(x);
	// a solution's volume as `fill` to a mark has it: its liquids and what is dissolved, each at its molar volume at the
	// temperature, and their volume of mixing (Stage 427)
	const auto solution_m3 = [&](const CellState &c, double k) { return draw::solution_m3(table(), c, k); };
	std::vector<double> liquid(cells.size(), 0.0);
	double liquids = 0.0;
	for (size_t i = 0; i < cells.size(); ++i) {
		liquid[i] = solution_m3(world().snapshot_cell(cells[i]), volume_kelvin(cells[i]));
		liquids += liquid[i];
	}
	if (!(liquids > 0.0)) {
		why = refuse("holds_no_liquid_draw", "\"{id}\" holds no liquid to draw", { { "id", x.id } });
		return false;
	}
	// (Stage 485) its suspension's two sets, sinking and rising, each at its band (a divided vessel's are of both its
	// sides: none drawn by them); which solids are of each (as sinking_of: of many grains, heavier, or lighter, than the
	// liquid of the set's region), and the bulk from the floor up (m^3): each set's bed at its share and its cloud at
	// its share, a sinking set's over its band, a rising set's under it, liquid about them
	struct Spans {
		double solids = 0.0, bed0 = 0.0, bed1 = 0.0, cloud0 = 0.0, cloud1 = 0.0, in_bed = 0.0, in_cloud = 0.0;
		double under(double v) const {
			return in_bed * std::clamp(v - bed0, 0.0, bed1 - bed0) + in_cloud * std::clamp(v - cloud0, 0.0, cloud1 - cloud0);
		}
	};
	std::vector<int> set_of_species(all.state.amount.size(), -1);
	Spans spans[2];
	Zones zones[2]; // (Stage 513: and its cloud's sizes, where it is of several)
	double solids = 0.0;
	for (int r = 0; r < 2 && chains.size() <= 1; ++r) {
		Set set;
		Whole region;
		const Zones z = zoned(x, all, r == 1, set, region);
		if (!(z.solids > 0.0)) {
			continue;
		}
		for (size_t s = all.state.amount.first(); s < all.state.amount.size(); s = all.state.amount.after(s)) {
			const SpeciesId id{ static_cast<int32_t>(s) };
			const SpeciesDef &def = table().species(id);
			if (set_of_species[s] < 0 && all.state.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && def.molar_volume > 0.0 && !lump_of(all.state, s) &&
					buoyant(static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume, region.density, r == 1) > 0.0) {
				set_of_species[s] = r;
			}
		}
		zones[r] = z;
		Spans &p = spans[r];
		p.solids = z.solids;
		solids += z.solids;
		const double bed = std::clamp(z.bed, 0.0, z.bulk), top = std::clamp(std::max(z.top, bed), bed, z.bulk);
		p.in_bed = bed > 0.0 ? std::clamp((z.solids - z.held) / bed, 0.0, 0.999) : 0.0;
		p.in_cloud = top > bed ? std::clamp(z.held / (top - bed), 0.0, 0.999) : 0.0;
		p.bed0 = r == 1 ? z.bulk - bed : z.beyond;
		p.bed1 = r == 1 ? z.bulk : z.beyond + bed;
		p.cloud0 = r == 1 ? z.bulk - top : z.beyond + bed;
		p.cloud1 = r == 1 ? z.bulk - bed : z.beyond + top;
	}
	// (Stage 508) its lumps (beads, ice): none drawn, but each takes its room in the column where it rests, its bulk about
	// its mark (half of it liquid), so the liquid over it stands that much higher than its own volume
	struct Lump {
		size_t species = 0;
		double m3 = 0.0, from = 0.0, to = 0.0;
	};
	std::vector<Lump> lying;
	for (size_t s = all.state.amount.first(); s < all.state.amount.size() && chains.size() <= 1; s = all.state.amount.after(s)) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (all.state.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && def.molar_volume > 0.0 && lump_of(all.state, s)) {
			lying.push_back(Lump{ s, static_cast<double>(all.state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume, 0.0, 0.0 });
			solids += lying.back().m3;
		}
	}
	const double bulk = liquids + solids;
	// (Stage 513) what of a set stands under `v` (m^3 of the bulk from the floor): of all its solids, or of one (`of`)
	const auto set_under = [&](int r, double v, int of) {
		const Spans &p = spans[r];
		const Zones &z = zones[r];
		if (z.parts.empty()) {
			return p.under(v);
		}
		double cloud = 0.0, held = 0.0;
		for (const Sized &part : z.parts) {
			if (of < 0 || part.species == static_cast<size_t>(of)) {
				cloud += r == 1 ? z.between(part, z.bulk - v, z.bulk) : z.between(part, 0.0, v - z.beyond);
				held += part.m3;
			}
		}
		const double bed = p.bed1 - p.bed0, in = bed > 0.0 ? std::clamp(v - p.bed0, 0.0, bed) / bed : 0.0;
		const double all_of = of < 0 ? z.solids : static_cast<double>(all.state.amount[static_cast<size_t>(of)]) * MOL_PER_QUANTUM * table().species(SpeciesId{ of }).molar_volume;
		return in * std::max(all_of - held, 0.0) + cloud;
	};
	if (!lying.empty()) {
		const std::vector<double> rests = rests_of(x);
		for (Lump &p : lying) {
			const double takes = std::min(2.0 * p.m3, bulk), mark = rests[p.species] * 1e-6;
			p.from = std::clamp(mark - 0.5 * takes, 0.0, bulk - takes);
			p.to = p.from + takes;
		}
	}
	const auto solids_under = [&](double v) {
		double under = set_under(0, v, -1) + set_under(1, v, -1);
		for (const Lump &p : lying) {
			under += p.m3 * std::clamp((v - p.from) / (p.to - p.from), 0.0, 1.0);
		}
		return under;
	};
	const auto liquid_under = [&](double v) { return lying.empty() ? v - solids_under(v) : std::clamp(v - solids_under(v), 0.0, liquids); };
	// each layer's span of the liquid from the floor
	std::vector<double> from(cells.size(), 0.0);
	for (size_t i = 1; i < cells.size(); ++i) {
		from[i] = from[i - 1] + liquid[i - 1];
	}
	const double tip = std::clamp(g->volume_below(g->floor + at_m * 100.0) * 1e-6, 0.0, bulk);
	const double kelvin_x = volume_kelvin(x.cell);
	// what a slab of `length` (m^3 of the bulk) about the tip takes, and its volume once drawn
	const auto take = [&](double length, std::vector<Drawn> &d, bool &whole) {
		d.clear();
		const double a = std::clamp(tip - 0.5 * length, 0.0, std::max(bulk - length, 0.0)), b = std::min(a + length, bulk);
		whole = a <= 0.0 && b >= bulk;
		const double la = liquid_under(a), lb = liquid_under(b);
		CellState sample;
		sample.amount.assign(all.state.amount.size(), 0);
		double solid_m3 = 0.0;
		double solid_share[2];
		std::vector<chem::SizeShare> sizes; // (Stage 513)
		for (int r = 0; r < 2 && !whole; ++r) {
			const double bed = spans[r].bed1 - spans[r].bed0, in = std::max(std::min(b, spans[r].bed1) - std::max(a, spans[r].bed0), 0.0);
			sizes_at(zones[r], all, r == 1 ? zones[r].bulk - b : a - zones[r].beyond, r == 1 ? zones[r].bulk - a : b - zones[r].beyond, bed > 0.0 ? in / bed : 0.0, sizes);
		}
		for (int r = 0; r < 2; ++r) {
			solid_share[r] = whole ? 1.0 : spans[r].solids > 0.0 ? (set_under(r, b, -1) - set_under(r, a, -1)) / spans[r].solids : 0.0;
		}
		for (size_t i = 0; i < cells.size(); ++i) {
			const CellState &c = world().snapshot_cell(cells[i]);
			Drawn took{ cells[i], {}, false };
			const double o0 = std::max(la, from[i]), o1 = std::min(lb, from[i] + liquid[i]);
			const bool layer_whole = whole || (o0 <= from[i] && o1 >= from[i] + liquid[i]);
			const double share = layer_whole ? 1.0 : liquid[i] > 0.0 && o1 > o0 ? (o1 - o0) / liquid[i] : 0.0;
			// its thickness in its column (what its profile runs over), and where in it a volume stands: by the vessel's own
			// shape (Stage 1041: a round foot holds less under a height than an even section)
			const double thick = share > 0.0 && !layer_whole ? sim->layer_thickness(cells[i]) : 0.0;
			const double base = g->level(from[i] * 1e6), span = g->level((from[i] + liquid[i]) * 1e6) - base;
			const auto over_of = [&](double v) { return span > 0.0 ? (g->level(v * 1e6) - base) / span * thick : (v - from[i]) / liquid[i] * thick; };
			bool all_of = true;
			for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
				const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
				if (c.amount[s] <= 0) {
					continue;
				}
				if (def.wall) {
					all_of = false; // (a vessel's own: left)
					continue;
				}
				double want = 0.0;
				if (def.phase == Phase::Liquid || def.phase == Phase::Aqueous) {
					double mean = 1.0;
					if (!layer_whole && share > 0.0 && thick > 0.0) {
						// (Stage 1041) over the layer's own mean by volume, by the same rule: a profile's mean is 1 by height,
						// and a round or conical foot holds less low down, so its parts by volume hold the layer's amount
						double sum = 0.0, whole_sum = 0.0;
						for (int k = 0; k < PROFILE_PARTS; ++k) {
							const SpeciesId id{ static_cast<int32_t>(s) };
							sum += sim->profile(cells[i], id, std::clamp(over_of(o0 + (o1 - o0) * (k + 0.5) / PROFILE_PARTS), 0.0, thick));
							whole_sum += sim->profile(cells[i], id, std::clamp(over_of(from[i] + liquid[i] * (k + 0.5) / PROFILE_PARTS), 0.0, thick));
						}
						mean = whole_sum > 0.0 ? sum / whole_sum : 1.0;
					}
					want = static_cast<double>(c.amount[s]) * share * mean;
				} else if (s < set_of_species.size() && set_of_species[s] >= 0) {
					const int r = set_of_species[s];
					double of = solid_share[r];
					if (!whole && !zones[r].parts.empty()) { // (Stage 513: each solid by where it stands)
						const double m3 = static_cast<double>(all.state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
						of = std::clamp((set_under(r, b, static_cast<int>(s)) - set_under(r, a, static_cast<int>(s))) / m3, 0.0, 1.0);
					}
					want = static_cast<double>(c.amount[s]) * of;
					solid_m3 += want * MOL_PER_QUANTUM * def.molar_volume;
				} else {
					all_of = false; // (its gas, a lump: left)
					continue;
				}
				const int64_t q = std::min<int64_t>(std::llround(want), c.amount[s]);
				all_of = all_of && q == c.amount[s];
				if (q > 0) {
					took.amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
					if (def.phase != Phase::Solid) {
						sample.amount[s] += q;
					}
				}
			}
			took.all = all_of;
			took.sizes = sizes;
			if (!took.amounts.empty()) {
				d.push_back(std::move(took));
			}
		}
		return solution_m3(sample, kelvin_x) + solid_m3;
	};
	// the whole: as much as it holds
	bool whole = false;
	const double most = take(bulk, out.taken, whole);
	if (m3 > most * (1.0 + 1e-12)) {
		why = refuse("does_not_hold_enough_draw", "\"{id}\" does not hold enough to draw that much", { { "id", x.id } });
		return false;
	}
	// (each slab drawn holds about its own length: the length found again in proportion, to a billionth)
	double length = std::min(m3, bulk), got = 0.0;
	for (int round = 0; round < SIZE_ROUNDS; ++round) {
		got = take(length, out.taken, whole);
		if (whole || !(got > 0.0) || std::fabs(got - m3) <= 1e-9 * m3) {
			break;
		}
		length = std::min(length * m3 / got, bulk);
	}
	out.whole = whole;
	out.m3 = got;
	if (check) {
		std::vector<draw::Held> held;
		for (const CellId c : cells) {
			held.push_back(draw::Held{ c.index, world().snapshot_cell(c).amount });
		}
		std::vector<draw::Taken> taken;
		for (const Drawn &d : out.taken) {
			taken.push_back(draw::Taken{ d.cell.index, d.amounts });
		}
		std::vector<bool> suspended(set_of_species.size(), false);
		for (size_t s = 0; s < set_of_species.size(); ++s) {
			suspended[s] = set_of_species[s] >= 0;
		}
		const std::string fails = draw::check_DR1(table(), held, taken, whole, suspended);
		CHEM_ASSERT(fails.empty(), fails.c_str());
		if (!fails.empty()) {
			why = fails;
			return false;
		}
	}
	return true;
}

auto Lab::Impl::move_drawn(const Draw &d, const Item &to) -> void {
	// from each cell along an edge of a hand's, made for it and taken away after (a puddle's way, Stage 265); a cell
	// left with nothing gives all its energy (an empty cell holds none, T3)
	for (const Drawn &took : d.taken) {
		EdgeId edge;
		Refusal refused = world().connect(took.cell, to.cell, HANDLED, &edge);
		CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		const CellState &c = world().snapshot_cell(took.cell);
		refused = world().transfer(edge, took.cell, took.amounts, took.all ? Energy{ c.energy } : enthalpy_carried(table(), took.amounts, kelvin(took.cell)), took.sizes);
		CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		world().disconnect(edge);
	}
	mid_step = true;
}

} // namespace lab
