// A refractometer and a density meter (Stage 474, T-SEP-4; GAME_SPEC §13 refractometer, density meter): a sample drawn
// into its own cell, and emptied from it
#include "lab_impl.hpp"
#include "kinds.hpp"
#include "lab/reasons.hpp"

#include <cmath>

namespace lab {

auto Lab::Impl::move_all(CellId from, CellId to) -> void {
	const CellState &c = world().snapshot_cell(from);
	std::vector<SpeciesAmount> amounts;
	for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
		if (c.amount[s] > 0) {
			amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ c.amount[s] } });
		}
	}
	if (amounts.empty()) {
		return;
	}
	EdgeId edge;
	Refusal refused = world().connect(from, to, HANDLED, &edge);
	CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
	refused = world().transfer(edge, from, amounts, Energy{ c.energy }); // (an empty cell holds no energy, T3)
	CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
	world().disconnect(edge);
	mid_step = true;
}

// `sample` (GAME_SPEC §13 refractometer, density meter)
bool Lab::Impl::cmd_sample(const json &c, std::string &why) {
	int at = -1, from = -1;
	if (!instrument(c, nullptr, at, why) || !item(c, "from", Kind::Vessel, from, why)) {
		return false;
	}
	Item &meter = items[static_cast<size_t>(at)];
	const Item &source = items[static_cast<size_t>(from)];
	if (!on_bench(meter, why) || !on_bench(source, why)) {
		return false;
	}
	if (sealed(source)) {
		why = refuse("sealed_open_first", "\"{id}\" is sealed: open it first", { { "id", source.id } });
		return false;
	}
	double at_m = 1.0e3; // (none: from its top)
	if (c.contains("at_mm")) {
		const double at_mm = number(c, "at_mm", -1.0);
		if (!(at_mm >= 0.0 && std::isfinite(at_mm))) {
			why = refuse("at_mm_height_over_floor", "\"at_mm\" is a height over the vessel's inside floor, mm, nought or more");
			return false;
		}
		at_m = at_mm * 1e-3;
	}
	// a refractometer's drops; a density meter's pump: its U-tube's sample, what it held pushed out first onto the tray
	const double ml = meter.kind == Kind::Refractometer ? instruments::refractometer().drops * instruments::refractometer().drop_ml : instruments::density_meter().sample_ml;
	Draw drawn;
	if (!draw_at(source, ml * 1e-6, at_m, drawn, why)) {
		return false;
	}
	if (meter.kind == Kind::DensityMeter) {
		const int tray = find("tray");
		if (tray >= 0) {
			move_all(meter.cell, items[static_cast<size_t>(tray)].cell);
		}
	}
	touched.resize(items.size(), 0);
	touched[static_cast<size_t>(from)] = touched[static_cast<size_t>(at)] = 1;
	move_drawn(drawn, meter);
	meter.sampled_from = source.id;
	return true;
}

// `empty` (GAME_SPEC §13 refractometer, density meter)
bool Lab::Impl::cmd_empty(const json &c, std::string &why) {
	int at = -1;
	if (!instrument(c, nullptr, at, why)) {
		return false;
	}
	const Item &meter = items[static_cast<size_t>(at)];
	const CellState &held = world().snapshot_cell(meter.cell);
	if (std::all_of(held.amount.begin(), held.amount.end(), [](int64_t q) { return q <= 0; })) {
		why = refuse("holds_no_sample", "\"{id}\" holds no sample", { { "id", meter.id } });
		return false;
	}
	CellId into;
	if (c.contains("into")) {
		int to = -1;
		if (!item(c, "into", Kind::Vessel, to, why) || !on_bench(items[static_cast<size_t>(to)], why)) {
			return false;
		}
		if (sealed(items[static_cast<size_t>(to)])) {
			why = refuse("sealed_open_first", "\"{id}\" is sealed: open it first", { { "id", items[static_cast<size_t>(to)].id } });
			return false;
		}
		into = items[static_cast<size_t>(to)].cell;
		touched.resize(items.size(), 0);
		touched[static_cast<size_t>(to)] = 1;
	} else {
		const int tray = find("tray"); // (wiped off, or pushed out, onto the bench's tray)
		if (tray < 0) {
			why = refuse("no_tray_empty_into", "there is no tray to empty it onto: name a vessel \"into\"");
			return false;
		}
		into = items[static_cast<size_t>(tray)].cell;
	}
	move_all(meter.cell, into);
	items[static_cast<size_t>(at)].sampled_from.clear();
	return true;
}

} // namespace lab
