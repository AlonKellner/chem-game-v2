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
	// its suspension's zones (a divided vessel's are of both its sides: none drawn by them)
	const Zones z = chains.size() <= 1 ? zones_of(x, all) : Zones{};
	std::vector<double> liquid(cells.size(), 0.0);
	double liquids = 0.0;
	for (size_t i = 0; i < cells.size(); ++i) {
		const CellState &c = world().snapshot_cell(cells[i]);
		liquid[i] = liquid_m3(c, kelvin(cells[i]) > 0.0 ? kelvin(cells[i]) : all.kelvin);
		liquids += liquid[i];
	}
	if (!(liquids > 0.0)) {
		why = refuse("holds_no_liquid_draw", "\"{id}\" holds no liquid to draw", { { "id", x.id } });
		return false;
	}
	// which solids sink (as sinking_of: of many grains, heavier than the liquid)
	std::vector<bool> sinking(all.state.amount.size(), false);
	for (size_t s = 0; s < all.state.amount.size() && z.solids > 0.0; ++s) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		sinking[s] = all.state.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && def.molar_volume > 0.0 && !lump_of(all.state, s) &&
				static_cast<double>(table().molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-9 / def.molar_volume > all.density;
	}
	// the bulk from the floor up (m^3): its bed's solids at their share, its cloud's at theirs, liquid over them
	const double solids = z.solids > 0.0 ? z.solids : 0.0, bulk = liquids + solids;
	const double bed = std::clamp(z.bed, 0.0, bulk), top = std::clamp(std::max(z.top, bed), bed, bulk);
	const double in_bed = bed > 0.0 ? std::clamp((solids - z.held) / bed, 0.0, 0.999) : 0.0;
	const double in_cloud = top > bed ? std::clamp(z.held / (top - bed), 0.0, 0.999) : 0.0;
	const auto solids_under = [&](double v) { return in_bed * std::min(v, bed) + in_cloud * std::clamp(v - bed, 0.0, top - bed); };
	const auto liquid_under = [&](double v) { return v - solids_under(v); };
	const auto bulk_under = [&](double l) { // (liquid_under's inverse)
		const double l_bed = bed * (1.0 - in_bed), l_cloud = l_bed + (top - bed) * (1.0 - in_cloud);
		return l <= l_bed ? l / (1.0 - in_bed) : l <= l_cloud ? bed + (l - l_bed) / (1.0 - in_cloud) : top + (l - l_cloud);
	};
	const auto height_cm = [&](double v) { return g->level(v * 1e6); };
	// each layer's span of the liquid from the floor
	std::vector<double> from(cells.size(), 0.0);
	for (size_t i = 1; i < cells.size(); ++i) {
		from[i] = from[i - 1] + liquid[i - 1];
	}
	const double tip = std::clamp(g->volume_below(g->floor + at_m * 100.0) * 1e-6, 0.0, bulk);
	const double kelvin_x = all.kelvin > 0.0 ? all.kelvin : T0;
	// what a slab of `length` (m^3 of the bulk) about the tip takes, and its volume once drawn
	const auto take = [&](double length, std::vector<Drawn> &d, bool &whole) {
		d.clear();
		const double a = std::clamp(tip - 0.5 * length, 0.0, std::max(bulk - length, 0.0)), b = std::min(a + length, bulk);
		whole = a <= 0.0 && b >= bulk;
		const double la = liquid_under(a), lb = liquid_under(b);
		CellState sample;
		sample.amount.assign(all.state.amount.size(), 0);
		double solid_m3 = 0.0;
		const double solid_share = whole ? 1.0 : solids > 0.0 ? (solids_under(b) - solids_under(a)) / solids : 0.0;
		for (size_t i = 0; i < cells.size(); ++i) {
			const CellState &c = world().snapshot_cell(cells[i]);
			Drawn took{ cells[i], {}, false };
			const double o0 = std::max(la, from[i]), o1 = std::min(lb, from[i] + liquid[i]);
			const bool layer_whole = whole || (o0 <= from[i] && o1 >= from[i] + liquid[i]);
			const double share = layer_whole ? 1.0 : liquid[i] > 0.0 && o1 > o0 ? (o1 - o0) / liquid[i] : 0.0;
			// the layer's heights in the glass, and its thickness in its column (what its profile runs over)
			const double y0 = height_cm(bulk_under(from[i])), y1 = height_cm(bulk_under(from[i] + liquid[i]));
			const double thick = share > 0.0 && !layer_whole ? sim->layer_thickness(cells[i]) : 0.0;
			bool all_of = true;
			for (size_t s = 0; s < c.amount.size(); ++s) {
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
						double sum = 0.0;
						for (int k = 0; k < PROFILE_PARTS; ++k) {
							const double y = height_cm(bulk_under(o0 + (o1 - o0) * (k + 0.5) / PROFILE_PARTS));
							const double over = y1 > y0 ? (y - y0) / (y1 - y0) * thick : 0.5 * thick;
							sum += sim->profile(cells[i], SpeciesId{ static_cast<int32_t>(s) }, std::clamp(over, 0.0, thick));
						}
						mean = sum / PROFILE_PARTS;
					}
					want = static_cast<double>(c.amount[s]) * share * mean;
				} else if (s < sinking.size() && sinking[s]) {
					want = static_cast<double>(c.amount[s]) * solid_share;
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
			if (!took.amounts.empty()) {
				d.push_back(std::move(took));
			}
		}
		return liquid_m3(sample, kelvin_x) + solid_m3;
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
		const std::string fails = draw::check_DR1(table(), held, taken, whole, sinking);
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
		refused = world().transfer(edge, took.cell, took.amounts, took.all ? Energy{ c.energy } : enthalpy_carried(table(), took.amounts, kelvin(took.cell)));
		CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		world().disconnect(edge);
	}
	mid_step = true;
}

} // namespace lab
