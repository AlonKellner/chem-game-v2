// (Stage 802, GAME_SPEC §11 "Bumping") a liquid with no nucleus held from boiling in its bulk, superheating, then
// boiling at once: its floor's cavities flooded (boiled, cooled, its air gone), no fresh solid in it, not stirred
#include "lab_impl.hpp"
#include "lab/thrown.hpp"
#include "lab/bubbles.hpp"


namespace lab {

using namespace chem;

namespace {
constexpr double WARN_BELOW_K = 3.0; // (warned this far under its boil, heated: a warning's lead, not a law)
constexpr double HELD_FROM_K = 1.0; // (held from this far under its boil: its settling would pin it there before it passed)
constexpr double HOT_K = 2.0; // (warned as it stands this far over its boil, held)
constexpr double WATER_CP = 75.3; // J/(mol K), liquid water's heat capacity (the table's, near its boil)
} // namespace

auto Lab::Impl::sites_now(const Item &x) const -> bool {
	return x.stirred || x.solids_fresh || x.air() >= bubbles::bump_air_sites() || x.floor_nucleating;
}

auto Lab::Impl::bump_liquids() -> void {
	const SpeciesTable &t = table();
	const uint16_t settle = process_bit(Process::Settle);
	for (size_t i = 0; i < items.size(); ++i) {
		Item &x = items[i];
		const glass::Vessel *g = x.kind == Kind::Vessel && !x.retired && !x.burst && x.cell.index >= 0 && !x.glassware.empty() && syringe_of(x) == nullptr && thermometer_of(x) == nullptr ? glass::find(x.glassware, x.nominal_ml) : nullptr;
		if (g == nullptr) {
			continue;
		}
		const CellMeta &meta = world().meta(x.cell);
		const CellState &cell = world().snapshot_cell(x.cell);
		// its water's air: what comes in brings its own (taken as aired: a pour's source is not followed), what leaves takes
		// its share; boiling strips it at once (Battino: at its boil water holds a hundred-thousandth of the air the steam
		// over it carries)
		const double water = static_cast<double>(cell.amount[static_cast<size_t>(builtin::water.index)]) * MOL_PER_QUANTUM;
		if (water < x.water_was && x.water_was > 0.0) {
			x.degassed_mol *= water / x.water_was;
		}
		x.degassed_mol = std::min(x.degassed_mol, water);
		x.water_was = water;
		// its solids: brought since it last boiled and cooled, their pores hold air (a fresh boiling chip's)
		double solid = 0.0;
		for (size_t k = cell.amount.first(); k < cell.amount.size(); k = cell.amount.after(k)) {
			if (cell.amount[k] > 0 && t.species(SpeciesId{ static_cast<int32_t>(k) }).phase == Phase::Solid) {
				solid += static_cast<double>(cell.amount[k]) * MOL_PER_QUANTUM;
			}
		}
		if (solid > x.solid_was * (1.0 + 1e-9) + 1e-12) {
			x.solids_fresh = true;
		}
		x.solid_was = solid;
		double kelvin = 0.0;
		bubbles::Floor f;
		const bool held = (meta.off & settle) != 0 && x.bump_held;
		const bool hot = sim->temperature(x.cell, kelvin) && kelvin > 333.15;
		bool hold = false;
		if (hot && water > 0.0 && meta.rigid && !meta.sealed && !meta.frozen && layers_of(x).empty() && floor_now(x, kelvin, f)) {
			const bubbles::Bubbles b = bubbles::boil(f);
			if (b.boiling && f.bulk_c > b.saturation_top_c - HELD_FROM_K) {
				// (its bulk at its boil, its steam leaving it: a bubble that collapses in a cooler bulk gives its air back)
				x.degassed_mol = water;
				x.boiled_since = true;
			} else if (x.boiled_since && !(b.floor_c > b.saturation_floor_c)) {
				// its boil over: its floor no longer over its own boiling point, the steam in its cavities and in its solids'
				// pores condenses, and liquid with no air in it floods them (a boiling chip once used and cooled is spent)
				x.boiled_since = false;
				x.solids_fresh = false;
			}
			// (its boiling point read only while its floor takes heat: else as it was last read; a flame turned off under a
			// liquid held over its boil leaves it held, cooling at its surface, not bursting)
			x.boil_c = b.saturation_top_c > 0.0 ? b.saturation_top_c : x.boil_c;
			const double over_k = x.boil_c > 0.0 ? f.bulk_c - x.boil_c : -1.0e9;
			const bool sites = sites_now(x);
			// (held only as it comes up to its boil: one over it already as it comes to be held, a sealed vessel opened hot or
			// its pressure let down, boils off its excess at once as the kernel has it, a flash)
			hold = !sites && over_k > -HELD_FROM_K && over_k < bubbles::bump_held_k() && (x.bump_held || over_k <= 0.0);
			const std::string reads = text_of("%.1f", chem::ticks_seconds(world().ticks()));
			if (held && !hold && over_k > 1e-3) {
				// the burst: its superheat boils at once in its next step (its settling let go: energy kept, the steam the heat
				// its superheat holds), the steam lifting its liquid as it leaves over as long as its bubbles take to grow
				// through it from the heat about them (the kernel boils it at once: its swell is what is seen)
				const double steam_cm3 = water * WATER_CP * over_k * bubbles::steam_per_joule(f.bulk_c, &t) * 1e6;
				const double steam_mol = steam_cm3 * 1e-6 * 101325.0 / (GAS_CONSTANT * kelvin);
				const Fill fill = this->fill(x);
				const double liquid_cm3 = fill.defined ? fill.condensed * 1e6 : 0.0;
				const double depth_cm = std::max(g->level(liquid_cm3) - g->floor, 0.1);
				const double rise_s = depth_cm * 1e-2 / std::max(bubbles::drift(2.0 * g->radius_inside(g->floor + 0.5 * depth_cm) * 1e-2, f.bulk_c, &t), 1e-3);
				const double jakob = liquid_cm3 > 0.0 ? steam_cm3 / liquid_cm3 : 0.0; // (rho c dT over rho_v L: its steam's volume over its own)
				const double burst_s = std::max(bubbles::burst_s(depth_cm * 1e-2, jakob), rise_s);
				const Swell s = swell_walk(*g, liquid_cm3, steam_cm3 / burst_s, liquid_cm3, f.bulk_c);
				x.swell_s = burst_s;
				// (Stage 839) what it lifts past its brim is thrown out of its mouth where its bubble fills its bore: grown to
				// half its depth (burst_s), one as wide as its liquid is deep, in a vessel no wider, is a slug (Taylor's): it
				// pushes the liquid over it up and out of its mouth as a piston would, at the steam's volume a second over the
				// mouth's round, spreading as it leaves at a jet's slope, half each side, for as long as the burst. In a wider
				// vessel the steam rises past the liquid: what it lifts past its brim runs down its outside (Stage 768's way)
				const double bore_cm = 2.0 * g->radius_inside(g->floor + 0.5 * depth_cm);
				const double mouth_cm = g->radius_inside(g->height), mouth_cm2 = PI * mouth_cm * mouth_cm;
				const double rises_cm_s = depth_cm >= bore_cm && mouth_cm2 > 0.0 ? steam_cm3 / burst_s / mouth_cm2 : 0.0;
				const double slope = bubbles::jet_spread();
				x.throw_up_cm_s = rises_cm_s / std::sqrt(1.0 + slope * slope);
				x.throw_side_cm_s = rises_cm_s * slope / std::sqrt(1.0 + slope * slope);
				x.throw_from_cm = g->height + lift_cm(i);
				x.throw_until = rises_cm_s > 0.0 ? world().ticks() + static_cast<int64_t>(burst_s * TICKS_PER_SECOND) : -1;
				if (rises_cm_s > 0.0 && x.throw_cell.index < 0) {
					Refusal why = Refusal::None;
					CellMeta thrown_meta = world().open_meta();
					thrown_meta.passing = true;
					x.throw_cell = world().add_cell(x.id + "~thrown", thrown_meta, &why);
					CHEM_ASSERT(why == Refusal::None, refusal_text(why));
				}
				x.swell = std::max(x.swell, s.swell_cm3 * 1e-6);
				x.swell_ratio = std::max(x.swell_ratio, liquid_cm3 > 0.0 ? s.swell_cm3 / liquid_cm3 : 0.0);
				events.push_back(Event{ static_cast<int64_t>(world().step()), world().ticks(), "bumped", x.id });
				// (told once: with nothing to start its bubbles it bumps again as often as its heat brings it back over, a
				// chug a few seconds apart on a strong flame, as a liquid without chips does)
				if (++x.bumps == 2) {
					note(Notice::Warning, x.id, "the " + x.id + " bumps again and again: nothing in it starts its bubbles (a stirrer, or a boiling chip once it has cooled, keeps it boiling smoothly)");
				}
				if (x.bumps == 1) {
					note(Notice::Danger, x.id, x.id + " bumped at " + reads + text_of(" s: %.1f K over its boiling point, it boiled at once, about %.1f g of steam", over_k, steam_mol * 18.015) + (s.over_cm3 > 0.5 ? text_of(", lifting about %.0f mL over its brim", s.over_cm3) : std::string()));
				}
			}
			if (hold && over_k >= HOT_K && !x.bump_hot && x.bumps == 0) {
				x.bump_hot = true;
				note(Notice::Warning, x.id, "the " + x.id + text_of(" stands %.1f K over its boiling point, not boiling: it may bump", over_k));
			} else if (!hold) {
				x.bump_hot = false;
			}
			if (!sites && !x.bump_warned && over_k > -WARN_BELOW_K && over_k <= 0.0) {
				x.bump_warned = true;
				note(Notice::Warning, x.id, "the " + x.id + " has boiled before and has nothing to start its bubbles (no fresh boiling chip, not stirred): it may bump once it boils (a boiling chip added before it boils, or a stirrer, keeps it boiling smoothly)");
			}
		}
		if (!hot) {
			x.bump_warned = false;
			x.bumps = 0;
		}
		// its cell's settling held while its liquid stands over its boil with no nucleus, let go the step it may boil
		const uint16_t want = hold ? static_cast<uint16_t>(meta.off | settle) : (x.bump_held ? static_cast<uint16_t>(meta.off & ~settle) : meta.off);
		if (want != meta.off) {
			world().set_off(x.cell, want);
		}
		x.bump_held = hold;
	}
}

} // namespace lab
