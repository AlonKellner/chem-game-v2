// amounts, pours, stirring, swirls, landings, surfaces, flames, thermometers (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13)
#include "lab_impl.hpp"
#include "chem/grades.hpp"
#include "chem/conduit.hpp"
#include "chem/math.hpp"

#include <cstdio>
#include <functional>
#include <cstdlib>
#include <limits>
#include "lab/bubbles.hpp"
#include "lab/draw.hpp"
#include "lab/shimmer.hpp"
#include "lab/flocs.hpp"
#include "lab/reasons.hpp"
#include "lab/smooth.hpp"

namespace lab {

auto Lab::Impl::liquid_m3(const CellState &state, double kelvin) const -> double {
	double volume = 0.0;
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (state.amount[s] > 0 && def.phase == Phase::Liquid && !def.wall) {
			volume += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
		}
	}
	return volume != 0.0 ? chem::cell_liquid_volume(table(), state, kelvin, false) : 0.0; // (Stage 108: each liquid by its own)
}

auto Lab::Impl::start_pour(int thing, int over, bool inverted, std::string &why) -> bool {
	Item &x = items[static_cast<size_t>(thing)];
	const Item &t = items[static_cast<size_t>(over)];
	if (thing == over) {
		why = refuse("vessel_not_poured_into_itself", "a vessel is not poured into itself");
		return false;
	}
	if (refuse_tied(x, why) || refuse_tied(t, why)) { // (Stage 900)
		return false;
	}
	const bool away = t.kind == Kind::WaterTap && t.sink.index >= 0 && !inverted; // (Stage 1844) into a tap's sink: away, down its drain
	if (x.kind != Kind::Vessel || (t.kind != Kind::Vessel && !away) || glass::find(x.glassware, x.nominal_ml) == nullptr) {
		why = refuse("vessel_made_glassware_pours_into_vessel", "a vessel made as glassware pours, into a vessel");
		return false;
	}
	// (from the bench, or straight from Storage, as a burner or a balloon is used: Stage 61; Stage 468: never from inside a
	// centrifuge)
	if (!on_bench(t, why) || (x.place == Place::Held && !on_bench(x, why))) {
		return false;
	}
	if (x.holds >= 0 || x.drains_to >= 0) {
		why = refuse("has_under_take_away_first", "\"{id}\" has \"{id2}\" on it or under it: take it away first", { { "id", x.id }, { "id2", items[static_cast<size_t>(x.holds >= 0 ? x.holds : x.drains_to)].id } });
		return false;
	}
	// (Stage 71) a bath with a tube in it, or a tube in a bath; (Stage 1803) unless a HAND holds it, which holds what
	// stands in it as well: a cup with a thermometer in it is poured from the hand as it is in a real lab (the Judge, 2179)
	if ((has_standing(thing) && !x.in_hand) || x.stands_in >= 0) {
		why = refuse("refused_3", "\"{id}\" {id2}", { { "id", x.id }, { "id2", (x.stands_in >= 0 ? "stands in \"" + items[static_cast<size_t>(x.stands_in)].id + "\": take it out first" : "has a vessel standing in it: take that out first") } });
		return false;
	}
	for (const Item &b : items) {
		if (inverted && (b.kind == Kind::Burner || stands_under(b.kind)) && b.under == thing) { // a held pour lifts it a moment; upside down it would stand there
			why = refuse("stands_over_take_away_first", "\"{id}\" stands over \"{id2}\": take it away first", { { "id", x.id }, { "id2", b.id } });
			return false;
		}
	}
	if (t.pours_into == thing) {
		why = refuse("pouring_into", "\"{id}\" is pouring into \"{id2}\"", { { "id", t.id }, { "id2", x.id } });
		return false;
	}
	if (sealed(t) || (sealed(x) && !x.screwed)) { // nothing pours in or out of what is sealed (Stage 28)
		why = refuse("sealed_open_first", "\"{id}\" is sealed: open it first", { { "id", (sealed(t) ? t.id : x.id) } });
		return false;
	}
	if (!end_pour(static_cast<size_t>(thing), why) || !boundary(why)) {
		return false;
	}
	if (x.screwed) { // a capped bottle tipped over another: its cap off first (upside down, the cap is the orifice)
		world().connect(x.cell, gas_around(x), PHASES_GAS, &x.mouth);
		x.screwed = false;
	}
	EdgeId edge;
	if (world().connect_drain(x.cell, poured_cell(t), &edge) != Refusal::None) {
		why = refuse("cannot_pour_into", "\"{id}\" cannot pour into \"{id2}\"", { { "id", x.id }, { "id2", t.id } });
		return false;
	}
	drain_set(world().set_drain(edge, 0.0, 0.0)); // (joined in a step under way it is shut already: World::connect_drain)
	x.pours_into = over;
	x.pour = edge;
	x.inverted = inverted;
	x.tilt = x.cap = 0.0;
	x.plan_ml_s = x.plan_keep_m3 = -1.0;
	x.plan_ended = false;
	x.forced_m3 = x.planned_m3 = 0.0;
	x.runs = false;
	// (Stage 174) nothing stands out over its lip (it is in it still); what has left it is aloft, and lands
	x.owed_m3 = x.drips_m3_s = x.streams_m3_s = 0.0;
	x.owed_began = -1;
	forget(x.id, "cap"); // the cap it has now is another control (Stage 28)
	warn_pour_shock(x, t); // (Stage 714) warned, never refused
	return true;
}

auto Lab::Impl::end_pour(size_t u, std::string &why) -> bool {
	Item &x = items[u];
	if (x.pours_into < 0) {
		return true;
	}
	if (!boundary(why)) {
		return false;
	}
	world().disconnect(x.pour);
	x.pours_into = -1;
	x.landed = 0;
	x.pour = EdgeId{};
	x.inverted = false;
	x.tilt = x.cap = 0.0;
	x.plan_ml_s = x.plan_keep_m3 = -1.0;
	x.plan_ended = false;
	x.forced_m3 = x.planned_m3 = 0.0;
	x.runs = false;
	// (Stage 174) nothing stands out over its lip (it is in it still); what has left it is aloft, and lands
	x.owed_m3 = x.drips_m3_s = x.streams_m3_s = 0.0;
	x.owed_began = -1;
	forget(x.id, "cap");
	return true;
}

auto Lab::Impl::end_pours(int thing, std::string &why) -> bool {
	for (size_t u = 0; u < items.size(); ++u) {
		if (items[u].pours_into >= 0 && (static_cast<int>(u) == thing || items[u].pours_into == thing) && !end_pour(u, why)) {
			return false;
		}
	}
	return true;
}

auto Lab::Impl::solid_m3(const CellState &state) const -> double {
	double volume = 0.0;
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (state.amount[s] > 0 && def.phase == Phase::Solid && !def.wall) {
			volume += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
		}
	}
	return volume;
}

auto Lab::Impl::liquid_g(const CellState &state) const -> double {
	double g = 0.0;
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table().species(id);
		if (state.amount[s] > 0 && !def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous)) {
			g += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(table().molar_mass_ug(id)) * 1e-6;
		}
	}
	return g;
}

auto Lab::Impl::lying_in(const Item &x, double &mixture, double &sediment) const -> void {
	const Fill held = fill(x);
	const double condensed = held.defined ? held.condensed * 1e6 : 0.0, solid = solid_m3(x) * 1e6;
	sediment = x.off_m3 > 0.0 ? sediment_m3(x, solid * 1e-6) * 1e6 : (1.0 - x.suspended) * solid;
	mixture = liquid_m3(x) > 0.0 ? std::max(condensed - sediment, 0.0) : 0.0;
}

auto Lab::Impl::sediment_m3(const Item &x, double solid_m3) const -> double {
	if (!(x.off_m3 > 0.0)) {
		return (1.0 - x.suspended) * solid_m3;
	}
	double m3 = 0.0;
	for (const Item::Stratum &d : x.strata) {
		m3 += d.m3;
	}
	return m3;
}

auto Lab::Impl::drop_across(const Item &x, double depth_m) const -> double {
	// (Stage 773) the bed's own liquid's weight over its depth, and a suction flask's pump under a frit it stands on
	const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
	const double sucked = g != nullptr && g->frit_area > 0.0 && x.drains_to >= 0 && x.place == Place::On ? g->suction_bar * 1e5 : 0.0;
	return sucked + chem::liquid_density(table(), world().snapshot_cell(x.cell)) * chem::STANDARD_GRAVITY * depth_m;
}

auto Lab::Impl::swirl_of(const Item &x) const -> contents::Swirl {
	const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
	if (g == nullptr || !(x.swirl > 0.0)) {
		return contents::Swirl{};
	}
	double mixture = 0.0, sediment = 0.0;
	lying_in(x, mixture, sediment);
	return contents::swirl(*g, turn_of(x), mixture, sediment, liquid_g(x), x.swirl);
}

auto Lab::Impl::vortex(const Item &x) const -> double {
	const double share = free_vortex(x);
	return share > 0.0 ? std::min(share, brim_cap(x, share)) : 0.0;
}

auto Lab::Impl::free_vortex(const Item &x) const -> double {
	if (!(x.swirl > 0.0)) {
		return 0.0;
	}
	// (Stage 1906, SM1) `swirl_for` is the last step's: a flask filled to its mark by a command was drawn, until its next step,
	// with the vortex of the half it had held. Within a step it is the finer of the two (a part in two hundred)
	double mixture = 0.0, sediment = 0.0;
	lying_in(x, mixture, sediment);
	if (!(x.share_energy > 0.0) || std::fabs(mixture - x.share_cm3) > 2e-2 * x.share_cm3 || std::fabs(x.swirl - x.share_energy) > 1e-2 * x.share_energy || x.swirl_for != x.share_for || !(std::fabs(x.suspended - x.share_held_up) <= 1e-3)) {
		x.share = swirl_of(x).share;
		x.share_energy = x.swirl;
		x.share_for = x.swirl_for;
		x.share_held_up = x.suspended;
		x.share_cm3 = mixture;
	}
	return x.share < 1.0 ? std::min(1.0, x.share * chem::portable::cbrt(x.swirl / x.share_energy)) : 1.0;
}

// (Stage 1464, GAME_SPEC §6 A stir near the brim) the user's: "the stir should happen, but be constrained to some margin
// from the brim, so a cup almost full could not get the full power of a stir ... a gentle stir, which doesn't change the
// liquid surface geometry". A bar turned slower makes its vortex's dip and its rim's rise shallower together, both as its
// speed squared (a free surface's omega^2 r^2 / 2 g), and gives as its speed cubed. So near the brim its vortex hangs no
// deeper than its free one does in the share of the room left (over a margin of its liquid's capillary length, sqrt(sigma
// / rho g), 2.7 mm of water) to the rise its free one makes, and the bar gives the free power times that depth's share
// to the one and a half. Never less than a vortex one capillary length deep would take: the floor, a bar that still mixes
// though its surface's tension holds it flat (the game's choice, §20). A cup with room is stirred as before.
// (The drawn vortex widens as it deepens, so it lifts its rim as its share cubed, under the law's: §20)
namespace {
// (Stage 1464) the share a cup near its brim allows: the depth law's, and no more than keeps its rim the margin under the
// lip (asked only where the depth law's rim does not already keep it: the rim rises with the share)
double brim_fits(const glass::Vessel &g, double turn, double mixture, double sediment, double headroom, double deep_ratio, double margin) {
	if (!(headroom > 0.0)) {
		return 0.0;
	}
	const double deep = contents::depth_share(g, turn, mixture, sediment, headroom * deep_ratio);
	const contents::Lying l = contents::lying(g, turn, mixture, sediment, deep, 1);
	if (!l.liquid || l.liquid_level - l.lip_level <= -margin) {
		return deep;
	}
	return std::min(deep, contents::rim_share(g, turn, mixture, sediment, margin));
}
} // namespace

auto Lab::Impl::brim_of(Item &x) const -> void {
	x.brim_near = false;
	x.brim_margin_cm = x.brim_deep = 0.0;
	x.brim_power = 1.0;
	x.cap_cm3 = -1.0;
	const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
	if (g == nullptr || x.cell.index < 0) {
		return;
	}
	double mixture = 0.0, sediment = 0.0;
	lying_in(x, mixture, sediment);
	const double mass = liquid_g(x), turn = turn_of(x);
	if (!(mixture > 0.0) || !(mass > 0.0)) {
		return;
	}
	const surface::Liquid of = surface::of(table(), layered(x) ? whole(x) : world().snapshot_cell(x.cell), kelvin(x));
	const double margin = std::isfinite(of.length) && of.length > 0.0 ? of.length : 0.0;
	// what the bar would turn it to with room enough, and whether a vortex's rise could come near the margin: the whole
	// one's, within what the liquid's level rises by before this is asked again (a part in a hundred of its volume over its
	// surface). (The whole one: what is drawn is its turning's as last worked out, which a vessel filling or a bar spinning
	// up may hold over the free one's of the moment)
	const contents::Swirl most = contents::swirl(*g, turn, mixture, sediment, mass, 0.0);
	const double free = contents::swirl(*g, turn, mixture, sediment, mass, std::min(STIR_WATTS * SWIRL_SECONDS, most.most)).share;
	const contents::Lying still = contents::lying(*g, turn, mixture, sediment, 0.0, 1);
	const contents::Lying turning = contents::lying(*g, turn, mixture, sediment, free, 1);
	const double rises = still.surface_area > 0.0 ? 1e-2 * mixture / still.surface_area : 0.0;
	const double headroom = still.lip_level - margin - still.liquid_level, rise = turning.liquid_level - still.liquid_level;
	const double deep = turning.vortex.height;
	const double whole = contents::lying(*g, turn, mixture, sediment, 1.0, 1).liquid_level - still.liquid_level;
	if (!still.liquid || !(free > 0.0) || !(deep > 0.0)) {
		return;
	}
	if (!(headroom > 0.0) && turn != 0.0) {
		// (a cup tipped to pour, its liquid at the lip: no vortex drawn over its margin, but its swirl spends itself as it
		// did, at the full power)
		x.brim_near = true;
		x.brim_margin_cm = margin;
		x.brim_deep = 1.0;
		return;
	}
	if (!(headroom > 0.0)) {
		// (at or over its margin already, upright, a cup filled to its brim or past it as a pour spills: no vortex, and the
		// floor's power; its rise is nought there, for what lies is cut at the lip. A cup tipped to pour: above)
		x.brim_near = true;
		x.brim_margin_cm = margin;
		x.brim_deep = 1.0;
		x.brim_power = chem::portable::pow(std::min(1.0, margin / deep), 1.5);
		return;
	}
	if (!(rise > 0.0) || !(whole > headroom - rises)) {
		return;
	}
	// how deep it hangs a centimetre it lifts its rim: its free vortex's, or where that would stand over the lip (what lies
	// holds no more than its glass: its rise is cut there) the largest that does not (the drawn vortex widens as it
	// deepens, so a smaller one hangs deeper for its rise: the law's line through it lies over the drawn rises under it,
	// and its rim keeps the margin)
	double ref_deep = deep, ref_rise = rise;
	if (!(turning.liquid_level < turning.lip_level)) {
		double lo = 0.0, hi = free;
		for (int pass = 0; pass < 11; ++pass) {
			const double mid = 0.5 * (lo + hi);
			const contents::Lying l = contents::lying(*g, turn, mixture, sediment, mid, 1);
			(l.liquid_level < l.lip_level ? lo : hi) = mid;
		}
		const contents::Lying under = contents::lying(*g, turn, mixture, sediment, lo, 1);
		ref_deep = under.vortex.height;
		ref_rise = under.liquid_level - still.liquid_level;
	}
	if (!(ref_deep > 0.0) || !(ref_rise > 0.0)) {
		return;
	}
	x.brim_near = true;
	x.brim_margin_cm = margin;
	x.brim_deep = ref_deep / ref_rise;
	// (and its rim no nearer the lip than the margin, where the drawn vortex's own rise outruns the law's: near its whole
	// share, the level a vortex lifts runs up faster than its depth grows)
	// (where the free vortex, at the halvings' next step over it, keeps the law and the margin, the halvings would find
	// the fit there or over it, and the power is the full one, to the bit: one look in place of their twenty-two)
	const double over = std::ceil(free * contents::BRIM_HALVINGS) / contents::BRIM_HALVINGS;
	const contents::Lying l = contents::lying(*g, turn, mixture, sediment, std::min(over, 1.0), 1);
	if (!(l.vortex.height > headroom * x.brim_deep) && !(l.liquid && l.liquid_level - l.lip_level > -margin)) {
		return;
	}
	const double fits = brim_fits(*g, turn, mixture, sediment, headroom, x.brim_deep, margin);
	const double hangs = fits > 0.0 ? contents::lying(*g, turn, mixture, sediment, fits, 1).vortex.height : 0.0;
	x.brim_power = chem::portable::pow(std::min(1.0, std::max(hangs, margin) / deep), 1.5);
}

auto Lab::Impl::brim_cap(const Item &x, double asked) const -> double {
	if (!x.brim_near) {
		return 1.0;
	}
	double mixture = 0.0, sediment = 0.0;
	lying_in(x, mixture, sediment);
	const double turn = turn_of(x);
	// (as it fills, every picture: its vortex shallows smoothly. Worked out at the nearest step of a ten-thousandth of its
	// capacity to the brim, a level some ten microns, so the share is what it holds' alone, whenever it is asked; the
	// capacity worked out once, the glass looked up only when the share is)
	if (x.brim_cm3 < 0.0) {
		const glass::Vessel *v = glass::find(x.glassware, x.nominal_ml);
		x.brim_cm3 = v != nullptr ? v->capacity() : 0.0;
	}
	const double step = 1e-4 * x.brim_cm3;
	const double held = mixture + sediment, at = step > 0.0 ? std::round(held / step) : 0.0;
	// (kept: the halvings' cap, or a share known to fit, which answers any share asked under it)
	if (at == x.cap_cm3 && turn == x.cap_turn && (x.cap_exact || asked <= x.cap_share)) {
		return x.cap_exact ? x.cap_share : 1.0;
	}
	{
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		double share = 1.0;
		if (g != nullptr && held > 0.0) {
			const double by = at * step / held; // (what it holds, at the step)
			mixture *= by;
			sediment *= by;
			const contents::Lying still = contents::lying(*g, turn, mixture, sediment, 0.0, 1);
			const double headroom = still.lip_level - x.brim_margin_cm - still.liquid_level;
			// (what is drawn is the less of the share asked and the cap: where the share asked, at the halvings' next
			// step over it, keeps both the depth law and the margin, the halvings would find the cap there or over it,
			// and what is drawn is the share asked, to the bit: one look in place of their twenty-two. A bar in a cup
			// near its brim with room yet, its stir at full power, is all asked so)
			if (headroom > 0.0 && asked < 1.0) {
				const double over = std::ceil(std::max(asked, 0.0) * contents::BRIM_HALVINGS) / contents::BRIM_HALVINGS;
				const contents::Lying l = contents::lying(*g, turn, mixture, sediment, over, 1);
				if (!(l.vortex.height > headroom * x.brim_deep) && !(l.liquid && l.liquid_level - l.lip_level > -x.brim_margin_cm)) {
					x.cap_share = over;
					x.cap_exact = false;
					x.cap_cm3 = at;
					x.cap_turn = turn;
					return 1.0;
				}
			}
			share = brim_fits(*g, turn, mixture, sediment, headroom, x.brim_deep, x.brim_margin_cm);
		}
		x.cap_share = share;
		x.cap_exact = true;
		x.cap_cm3 = at;
		x.cap_turn = turn;
	}
	return x.cap_share;
}

auto Lab::Impl::vortex(const Item &x, double extra_cm3) const -> double {
	const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
	const double now = vortex(x);
	if (!(extra_cm3 > 0.0) || g == nullptr || !(x.swirl > 0.0) || !(now > 0.0) || !(now < 1.0)) {
		return now;
	}
	// (as vortex(x) has it, by the ratio of the share with that much more on its floor to the share as it is: the two
	// alike as what is drawn going comes to nought)
	double mixture = 0.0, sediment = 0.0;
	lying_in(x, mixture, sediment);
	const double as_is = contents::swirl(*g, turn_of(x), mixture, sediment, liquid_g(x), x.swirl).share;
	const double more = contents::swirl(*g, turn_of(x), std::max(mixture - extra_cm3, 0.0), sediment + extra_cm3, liquid_g(x), x.swirl).share;
	return as_is > 0.0 ? std::min(1.0, now * more / as_is) : now;
}

// (Stage 701, GAME_SPEC §11 A heap that goes) a heap on its floor that melts or dissolves is drawn going, its height falling
// by no more than SM1's reach a picture (as Stage 693's lift): what of it a picture still draws past what is real is the
// picture's alone (going_ml, its solids as last drawn for their colour, its strata as last drawn where none is left), and
// the vortex hangs over it as it is drawn. A heap that grows is drawn as it is
auto Lab::Impl::going_into(const Item &x, ItemView &v) const -> void {
	Item::Going &g = x.going;
	if (g.stamp != stamp) {
		g.stamp = stamp;
		g.was_ml = g.last_ml;
		g.was_rest_ml = g.rest_ml;
		g.was_mass_g = g.mass_g;
		g.was_solid_g = g.solid_g;
		g.was_solid_ml = g.solid_ml;
	}
	const double real = v.liquid_ml > 0.0 || v.solid_ml > 0.0 ? std::max(v.sediment_ml(), 0.0) : 0.0;
	// (what went stayed in it, as a liquid or a solute: a heap poured or tipped out is gone at once, where it lands; its
	// gases aside, which leave as they will)
	double mass = 0.0, solid = 0.0;
	for (const SubstanceView &s : v.contents) {
		mass += s.wall || s.phase == 'g' ? 0.0 : s.g;
		solid += s.phase == 's' && !s.wall ? s.g : 0.0;
	}
	const bool poured = g.was_solid_g - solid > 0.0 && g.was_mass_g - mass >= 0.5 * (g.was_solid_g - solid);
	g.mass_g = mass;
	g.solid_g = solid;
	g.solid_ml = v.solid_ml;
	// (a sludge looser than a heap: level, its height its bulk over the floor; as the scene's bulk, to a thousandth in its log)
	const bool level = v.bed_share > 0.0 && v.bed_share < contents::PACKING && std::round(1000.0 * chem::portable::log(contents::PACKING / v.bed_share)) > 0.0;
	// (only what left its solids is drawn going, never more than the picture before drew going and what went since: a heap
	// stirred up into its liquid is drawn as it is held up)
	const double went = std::max(g.was_solid_ml - v.solid_ml, 0.0) + g.was_rest_ml;
	double drawn = real;
	if (!level && !poured && went > 0.0 && real < g.was_ml && g.solids_ml > 0.0) {
		const double cm = SmoothMeasure{}.reach_px / glass::fit_px_per_cm(cols, rows);
		drawn = std::min(std::max(real, contents::heap_least(g.was_ml / contents::PACKING, contents::REPOSE * v.heaps(), cm) * contents::PACKING), real + went);
	}
	g.last_ml = drawn;
	const double rest = drawn - real;
	g.rest_ml = rest > 1e-9 ? rest : 0.0;
	if (rest > 1e-9) {
		v.going_ml = rest;
		for (const SubstanceView &s : g.solids) {
			SubstanceView out = s;
			const double k = rest / g.solids_ml;
			out.ml *= k;
			out.g *= k;
			out.mol *= k;
			out.particles = static_cast<int64_t>(static_cast<double>(out.particles) * k);
			v.going.push_back(std::move(out));
		}
		if (v.strata.empty() && !(v.off_ml > 0.0)) { // (with something afloat its sediment is its strata's: none added)
			double cm3 = 0.0;
			for (const ItemView::Stratum &d : g.strata) {
				cm3 += d.cm3;
			}
			for (const ItemView::Stratum &d : g.strata) {
				ItemView::Stratum out = d;
				const double k = cm3 > 0.0 ? rest / cm3 : 0.0;
				out.cm3 *= k;
				for (auto &[species, of] : out.solids) {
					of *= k;
				}
				for (double &n : out.grains) {
					n *= k;
				}
				v.strata.push_back(std::move(out));
			}
		}
		if (v.vortex > 0.0) {
			v.vortex = vortex(x, rest);
		}
	}
	if (real > 0.0) {
		// (what goes is what left its solids since the picture before, each as much as went of it; where none went, all)
		std::vector<SubstanceView> now, lost;
		double now_ml = 0.0, lost_ml = 0.0;
		for (const SubstanceView &s : v.contents) {
			if (s.phase == 's' && !s.wall && s.ml > 0.0) {
				now.push_back(s);
				now_ml += s.ml;
			}
		}
		for (const SubstanceView &was : g.solids) {
			double left = 0.0;
			for (const SubstanceView &s : now) {
				left += s.species == was.species ? s.ml : 0.0;
			}
			if (was.ml - left > 1e-12) {
				SubstanceView out = was;
				const double k = (was.ml - left) / was.ml;
				out.ml *= k;
				out.g *= k;
				out.mol *= k;
				out.particles = static_cast<int64_t>(static_cast<double>(out.particles) * k);
				lost_ml += out.ml;
				lost.push_back(std::move(out));
			}
		}
		g.solids = lost_ml > 0.0 && rest > 1e-9 ? std::move(lost) : std::move(now);
		g.solids_ml = lost_ml > 0.0 && rest > 1e-9 ? lost_ml : now_ml;
		g.strata = v.strata; // (none: none drawn going)
	}
}

// (Stage 316) a solid of fewer grains than flocs::SETTLING_GRAINS: a lump, whole, lying whatever a suspension does
static bool lump(const CellState &c, size_t s) {
	return !(s < c.particles.size() && c.particles[s] >= flocs::SETTLING_GRAINS);
}

auto Lab::Impl::holds_solid_in_liquid(const Item &x) const -> bool {
	bool solid = false, liquid = false;
	holds(x, solid, liquid);
	return solid && liquid;
}

auto Lab::Impl::holds(const Item &x, bool &solid, bool &liquid) const -> void {
	solid = liquid = false;
	const auto look = [&](CellId c) {
		const CellState &state = world().snapshot_cell(c);
		for (size_t s = state.amount.first(); s < state.amount.size() && !(solid && liquid); s = state.amount.after(s)) {
			if (state.amount[s] <= 0) {
				continue;
			}
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
			solid = solid || (!def.wall && def.phase == Phase::Solid);
			liquid = liquid || (!def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous));
		}
	};
	look(x.cell);
	if (!(solid && liquid)) {
		for (const CellId c : layers_of(x)) {
			look(c);
		}
	}
}

auto Lab::Impl::whole_of(const Item &x) const -> Whole {
	Whole out;
	out.state = layered(x) ? whole(x) : world().snapshot_cell(x.cell);
	out.kelvin = kelvin(x);
	out.liquid_m3 = liquid_m3(out.state, out.kelvin);
	// (Stage 485) its liquid's density as the kernel reads it, what is dissolved in it with its volume (Stage 316's was
	// the mass of both over its solvent's volume alone)
	double rho = 0.0;
	out.density = out.liquid_m3 > 0.0 && chem::liquid_density(table(), out.state, out.kelvin, rho) ? rho : 0.0;
	return out;
}

auto Lab::Impl::set_of(const Item &x, bool rising) const -> Set {
	// (Stage 485) the sinking solids' zones are the item's own fields, as Stage 316 kept them; the rising ones' its `rise`
	Set s;
	s.rising = rising;
	if (rising) {
		s.lying_m3 = x.rise.lying_m3;
		s.cloud_m3 = x.rise.cloud_m3;
		s.bed_share = x.rise.bed_share;
		s.floc_m = x.rise.floc_m;
		s.falling = x.rise.falling;
	} else {
		s.lying_m3 = x.lying_m3;
		s.cloud_m3 = x.cloud_m3;
		s.bed_share = x.bed_share;
		s.floc_m = x.floc_m;
		s.falling = x.falling;
		s.grain_m = x.grain_m;
		s.grain_excess = x.grain_excess;
		s.fine_share = x.fine_share;
		s.coarse_fall = x.coarse_fall;
		s.attaches = x.attaches;
		s.many = x.many;
		s.of = &x;
	}
	return s;
}

auto Lab::Impl::put_set(Item &x, const Set &s) const -> void {
	if (s.rising) {
		x.rise = Item::Rise{ s.lying_m3, s.cloud_m3, s.bed_share, s.floc_m, s.falling };
		return;
	}
	x.lying_m3 = s.lying_m3;
	x.cloud_m3 = s.cloud_m3;
	x.bed_share = s.bed_share;
	x.floc_m = s.floc_m;
	x.falling = s.falling;
	x.grain_m = s.grain_m;
	x.grain_excess = s.grain_excess;
	x.fine_share = s.fine_share;
	x.coarse_fall = s.coarse_fall;
	x.attaches = s.attaches;
	x.many = s.many;
}

auto Lab::Impl::suspension(const Set &x, double gives_w, double cloud, const Whole &all) const -> flocs::Suspension {
	flocs::Suspension sus;
	if (!(all.liquid_m3 > 0.0) || !(x.grain_m > 0.0)) {
		return sus;
	}
	sus.grain_m = x.grain_m;
	sus.grain_excess_kg_m3 = x.grain_excess;
	sus.liquid_kg_m3 = all.density;
	sus.kelvin = all.kelvin;
	sus.viscosity = chem::cell_liquid_viscosity(table(), all.state, sus.kelvin);
	// (the column profile: at its cloud's concentration, its cohesive grains a cubic metre of the cloud's liquid)
	sus.grains_m3 = x.fine_share * cloud / (3.14159265358979323846 / 6.0 * x.grain_m * x.grain_m * x.grain_m);
	sus.attaches = x.attaches;
	sus.shear_s = gives_w > 0.0 && sus.viscosity > 0.0 ? std::sqrt(gives_w / (sus.viscosity * all.liquid_m3)) : 0.0;
	return sus;
}

// (Stage 500) a volume in so many grains: each one's diameter
static double grain_size(double m3, double grains) {
	return m3 > 0.0 && grains > 0.0 ? chem::portable::cbrt(m3 / grains * 6.0 / 3.14159265358979323846) : 0.0;
}
// (Stage 500) grains of one solid are of two kinds where one's are this much wider than the other's
static constexpr double GRAINS_APART = 2.0;
static bool grains_apart(double a, double b) {
	return a > 0.0 && b > 0.0 && (a > GRAINS_APART * b || b > GRAINS_APART * a);
}

auto Lab::Impl::held_of(const Item &x, const CellState &state, size_t s) const -> Held {
	const SpeciesId id{ static_cast<int32_t>(s) };
	const SpeciesDef &def = table().species(id);
	Held h;
	h.m3 = static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
	h.grains = s < state.particles.size() ? static_cast<double>(state.particles[s]) : 0.0;
	const double all = h.m3;
	for (const Item::Stratum &d : x.strata) {
		for (const Item::Stratum::Solid &in : d.solids) {
			if (in.species == def.id) {
				h.m3 -= in.m3;
				h.grains -= in.grains;
			}
		}
	}
	h.m3 = std::max(h.m3, 0.0);
	double tipped_grains = 0.0;
	for (const Item::Stratum::Solid &in : x.tipped) { // (tipped in, on its way: its own grains)
		if (in.species == def.id && in.m3 > 0.0 && h.tipped_m3 + in.m3 <= h.m3 * (1.0 + 1e-9)) {
			h.tipped_m3 += in.m3;
			tipped_grains += in.grains;
		}
	}
	h.tipped_size_m = grain_size(h.tipped_m3, tipped_grains);
	h.m3 = std::max(h.m3 - h.tipped_m3, 0.0);
	h.grains -= tipped_grains;
	// (none left to count, or none held up: the cell's mean)
	const bool own = h.m3 > 1e-9 * all && h.grains >= 1.0;
	h.size_m = own ? grain_size(h.m3, h.grains) : particle_diameter(table(), state, id);
	h.grains = own ? h.grains : h.size_m > 0.0 ? h.m3 / (3.14159265358979323846 / 6.0 * h.size_m * h.size_m * h.size_m) : 0.0;
	return h;
}

auto Lab::Impl::several(const Item &x, const CellState &state, double density) const -> bool {
	int solids = 0;
	size_t one = 0;
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table().species(id);
		if (state.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && def.molar_volume > 0.0 && !lump(state, s) &&
				static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume > density) {
			one = s;
			if (++solids > 1) {
				return true;
			}
		}
	}
	if (solids == 0) {
		return false;
	}
	const double mean = particle_diameter(table(), state, SpeciesId{ static_cast<int32_t>(one) });
	for (const Item::Stratum &d : x.strata) {
		for (const Item::Stratum::Solid &in : d.solids) {
			if (grains_apart(grain_size(in.m3, in.grains), mean)) {
				return true;
			}
		}
	}
	for (const Item::Stratum::Solid &in : x.tipped) {
		if (grains_apart(grain_size(in.m3, in.grains), mean)) {
			return true;
		}
	}
	return false;
}

auto Lab::Impl::solids_are(const Item &x, const Whole &all, bool every) const -> void {
	Set s = set_of(x, false);
	solids_are(s, all, every);
	x.grain_m = s.grain_m;
	x.grain_excess = s.grain_excess;
	x.fine_share = s.fine_share;
	x.coarse_fall = s.coarse_fall;
	x.attaches = s.attaches;
	x.many = s.many;
}

auto Lab::Impl::solids_are(Set &x, const Whole &all, bool every) const -> void {
	// what its sinking solids are (Stage 316): its cohesive grains, which floc, by their volume's share that sticks; the
	// rest, which fall as grains, at their speed (Ferguson and Church's). Read from its whole each step (not saved: what it
	// holds is). (Stage 485) Its rising ones alike, by how much lighter they are than its liquid
	// (Stage 500) of more than one solid, what is held up alone, each but what its strata hold of it: a cloud over a heap of
	// another solid clumps and falls by its own grains (nothing held up: all of them). A set that bands on a denser liquid,
	// or that rises, keeps no strata: each solid at its mean
	x.grain_m = x.grain_excess = x.fine_share = x.coarse_fall = 0.0;
	x.attaches = 1.0;
	x.many = false;
	if (!(all.liquid_m3 > 0.0)) {
		return;
	}
	const CellState &state = all.state;
	const double density = all.density; // kg/m^3
	const double viscosity = chem::cell_liquid_viscosity(table(), state, all.kelvin);
	const Item *own = x.beyond_m3 > 0.0 ? nullptr : x.of;
	x.many = own != nullptr && several(*own, state, density);
	std::vector<Held> up;
	if (x.many && !every && !own->strata.empty()) {
		double of = 0.0, held = 0.0;
		up.assign(state.amount.size(), Held{});
		for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
			if (state.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && def.molar_volume > 0.0 && !lump(state, s)) {
				up[s] = held_of(*own, state, s);
				of += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
				held += up[s].m3 + up[s].tipped_m3;
			}
		}
		if (!(held > 1e-6 * of)) {
			up.clear();
		}
	}
	double weight = 0.0, fine = 0.0; // m^3
	// (Stage 1166) its cohesive grains whose surface charge holds them apart: how many of their meetings hold, by what is
	// dissolved with them; every other solid's do
	double apart = 0.0; // m^3
	std::optional<chem::CellMixtures> dissolved; // (read where a solid asks)
	const auto holding = [&](const flocs::Constants::Charged &c) {
		if (!dissolved) {
			dissolved = chem::cell_mixtures(table(), state);
		}
		double screened = 0.0;
		for (size_t i = 0; i < dissolved->present_count; ++i) {
			const size_t p = static_cast<size_t>(dissolved->present[i]);
			screened += flocs::screening(c, table().solution().ions[p].charge, dissolved->particles[p] * MOL_PER_QUANTUM / all.liquid_m3);
		}
		return flocs::attachment(c, screened);
	};
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table().species(id);
		if (state.amount[s] <= 0 || (!up.empty() && !(up[s].m3 + up[s].tipped_m3 > 0.0)) || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0) || lump(state, s)) {
			continue; // (a lump lies whole: no part of what settles)
		}
		const double heavier = buoyant(static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume, density, x.rising); // kg/m^3
		if (!(heavier > 0.0)) {
			continue; // (what floats is no part of what sinks, and what sinks of what rises)
		}
		const flocs::Constants::Charged *charge = flocs::charged(def.id);
		const double apart_again = charge != nullptr ? 1.0 - holding(*charge) : 0.0; // (the share of its meetings that part again)
		const auto weigh = [&](double volume, double grain) { // m^3, m
			const double sticks = flocs::sticks(def.id, grain), falls = flocs::fall_m_s(heavier, grain, density, viscosity); // m/s
			x.coarse_fall += volume * (1.0 - sticks) * falls;
			x.grain_m += volume * sticks * grain;
			x.grain_excess += volume * sticks * heavier;
			fine += volume * sticks;
			apart += volume * sticks * apart_again;
			weight += volume;
		};
		if (chem::graded(state, id)) { // (Stage 513: each size as it is: its flocs its fine grains', whatever their mean)
			const double held = up.empty() ? 0.0 : (up[s].m3 + up[s].tipped_m3) / (static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume);
			for (const chem::Grade &g : chem::grades_of(state, id)) {
				weigh(g.quanta * MOL_PER_QUANTUM * def.molar_volume * (up.empty() ? 1.0 : held), chem::grade_diameter(def, g));
			}
		} else if (up.empty()) {
			weigh(static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume, particle_diameter(table(), state, id));
		} else {
			if (up[s].m3 > 0.0) {
				weigh(up[s].m3, up[s].size_m);
			}
			if (up[s].tipped_m3 > 0.0) {
				weigh(up[s].tipped_m3, up[s].tipped_size_m);
			}
		}
	}
	x.grain_m = fine > 0.0 ? x.grain_m / fine : 0.0;
	x.grain_excess = fine > 0.0 ? x.grain_excess / fine : 0.0;
	x.fine_share = weight > 0.0 ? fine / weight : 0.0;
	x.attaches = fine > 0.0 ? 1.0 - apart / fine : 1.0;
	x.coarse_fall = weight > 0.0 ? x.coarse_fall / weight : 0.0;
}

auto Lab::Impl::coarse_at(const Set &x, const Whole &all, double field) const -> double {
	// (Stage 468) as solids_are's coarse fall, its grains falling in `field` (Stage 485: rising, its rising grains')
	if (!(all.liquid_m3 > 0.0)) {
		return 0.0;
	}
	const CellState &state = all.state;
	const double viscosity = chem::cell_liquid_viscosity(table(), state, all.kelvin);
	double weight = 0.0, coarse = 0.0;
	const bool own = x.many && x.lying_m3 >= 0.0 && x.cloud_m3 > 0.0 && !x.of->strata.empty(); // (Stage 500: what is held up alone, as solids_are's)
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table().species(id);
		if (state.amount[s] <= 0 || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0) || lump(state, s)) {
			continue;
		}
		const double heavier = buoyant(static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume, all.density, x.rising);
		if (!(heavier > 0.0)) {
			continue;
		}
		const Held up = own ? held_of(*x.of, state, s) : Held{};
		const double volume = own ? up.m3 : static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
		if (up.tipped_m3 > 0.0) {
			coarse += up.tipped_m3 * (1.0 - flocs::sticks(def.id, up.tipped_size_m)) * flocs::fall_m_s(heavier, up.tipped_size_m, all.density, viscosity, field);
			weight += up.tipped_m3;
		}
		const double grain = own ? up.size_m : particle_diameter(table(), state, id);
		coarse += volume * (1.0 - flocs::sticks(def.id, grain)) * flocs::fall_m_s(heavier, grain, all.density, viscosity, field);
		weight += volume;
	}
	return weight > 0.0 ? coarse / weight : 0.0;
}

auto Lab::Impl::field_of(const Item &x) const -> Field {
	const chem::CellMeta &top = world().meta(x.cell);
	return Field{ top.field, top.field_gradient };
}

auto Lab::Impl::law_of(const Set &x, const flocs::Suspension &sus, double coarse) const -> flocs::Law {
	// how fast its solids settle at each share of a layer: its flocs' (lab/flocs.hpp at their size: hindered, or as their
	// network drains), its coarse grains' at their own fall, hindered (to a thousandth in its logarithm: a law that
	// changes by less keeps the column's revision)
	const double n = flocs::constants().hindered;
	flocs::Law law{};
	for (size_t i = 0; i < flocs::SETTLING_POINTS; ++i) {
		const double phi = flocs::settling_share(i);
		double v = (1.0 - x.fine_share) * coarse * chem::portable::pow(1.0 - phi, n);
		if (x.fine_share > 0.0 && x.grain_m > 0.0) {
			flocs::Suspension at = sus;
			at.grains_m3 = x.fine_share * phi / (1.0 - phi) / (3.14159265358979323846 / 6.0 * x.grain_m * x.grain_m * x.grain_m);
			v += x.fine_share * flocs::settling_m_s(x.floc_m, at);
		}
		law[i] = v > 0.0 ? chem::portable::exp(std::round(chem::portable::log(v) * 1e3) * 1e-3) : 0.0;
	}
	return law;
}

auto Lab::Impl::sinking_of(const Whole &all, double *weight_n, bool rising) const -> double {
	double m3 = 0.0, weight = 0.0;
	const CellState &state = all.state;
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table().species(id);
		if (state.amount[s] <= 0 || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0) || lump(state, s)) {
			continue;
		}
		const double heavier = buoyant(static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume, all.density, rising); // kg/m^3
		if (heavier > 0.0) {
			const double volume = static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
			m3 += volume;
			weight += heavier * GRAVITY * volume;
		}
	}
	if (weight_n != nullptr) {
		*weight_n = weight;
	}
	return m3;
}

auto Lab::Impl::gel_share(const Set &x) const -> double {
	// (Kynch's bed: where its flocs fill the liquid, (d / d0)^(D - 3), at most half a heap's packing; a heap's packing
	// where its grains do not floc)
	const flocs::Constants &k = flocs::constants();
	if (x.many) { // (Stage 500: its coarse grains set in its flocs' network, so a cloud its coarse grains leave gels no sooner)
		return fresh_share(x.fine_share, x.grain_m, x.floc_m);
	}
	if (!(x.grain_m > 0.0) || !(x.fine_share > 0.5)) {
		return k.packing;
	}
	return std::min(x.floc_m > x.grain_m ? chem::portable::pow(x.floc_m / x.grain_m, k.fractal - 3.0) : 1.0, 0.5 * k.packing);
}

auto Lab::Impl::fresh_share(double fine, double grain_m, double floc_m) -> double {
	// (Stage 500, GAME_SPEC §11 Each deposit its own packing) a volume of solids, `fine` of it flocs at their gel point
	// (half a heap's packing at most), the rest whole grains among them: 1 / ((1 - fine) + fine / gel), a heap's at most
	const flocs::Constants &k = flocs::constants();
	if (!(fine > 0.0) || !(grain_m > 0.0)) {
		return k.packing;
	}
	const double gel = std::min(floc_m > grain_m ? chem::portable::pow(floc_m / grain_m, k.fractal - 3.0) : 1.0, 0.5 * k.packing);
	return std::min(1.0 / ((1.0 - fine) + fine / gel), k.packing);
}

auto Lab::Impl::zones_of(const Set &x, const Whole &all) const -> Zones {
	Zones z;
	z.rising = x.rising;
	z.beyond = x.beyond_m3;
	z.solids = sinking_of(all, nullptr, x.rising);
	z.bed_share = x.bed_share > 0.0 ? x.bed_share : gel_share(x);
	if (!(all.liquid_m3 > 0.0) || !(z.solids > 0.0)) {
		return z;
	}
	z.bulk = all.liquid_m3 + z.solids;
	const double lying = x.lying_m3 < 0.0 ? z.solids : std::min(x.lying_m3, z.solids); // (dissolved: from the cloud first)
	z.held = z.solids - lying;
	if (!(x.cloud_m3 > 0.0) && z.held <= 1e-6 * z.solids) {
		z.held = 0.0; // (born with no cloud, under a millionth of them: they lie, as the last of a haze does)
	}
	z.bed = std::min((z.solids - z.held) / z.bed_share, z.bulk);
	// (held up with no cloud: born since, a cloud through the whole liquid, as thin as they are few)
	z.top = z.held > 0.0 ? (x.cloud_m3 > z.bed ? std::min(x.cloud_m3, z.bulk) : z.bulk) : z.bed;
	z.share = z.held > 0.0 ? (z.top > z.bed ? std::min(z.held / (z.top - z.bed), 1.0) : 1.0) : 0.0;
	return z;
}

auto Lab::Impl::cloud_top(const Zones &z) -> double {
	// (Stage 522, GAME_SPEC §6 Sizes settling) one front: its own. Several sizes: where they stand, all together, half as thick
	// as at the cloud's foot (each stands thickest there and no thicker over it, so the height is one), found by halving
	if (!(z.held > 0.0) || z.parts.empty()) {
		return z.top;
	}
	const double slab = 1e-4 * z.bulk;
	const auto thick = [&](double at) {
		double in = 0.0;
		for (const Sized &p : z.parts) {
			in += z.between(p, at, at + slab);
		}
		return in;
	};
	const double half = 0.5 * thick(z.bed);
	double lo = z.bed, hi = z.bulk;
	for (int k = 0; k < 40 && half > 0.0; ++k) {
		const double at = 0.5 * (lo + hi);
		(thick(at) >= half ? lo : hi) = at;
	}
	return std::min(lo + (lo > z.bed ? 0.5 * slab : 0.0), z.bulk);
}

auto Lab::Impl::held_by_height(const Zones &z, int samples) -> std::vector<float> {
	// (Stage 316, GAME_SPEC §6 A settling suspension) none in the bed, the cloud's share between the fronts, none over the
	// cloud: each sample its height's mean, so that a front moving by a hair moves a sample by a hair
	// (Stage 485) from its floor up, through the bulk past its band too: a sinking set's cloud over its band, a rising
	// set's under it
	// (Stage 513) of several sizes, as the light meets them: each by its grains' cross-section, so its height is where what
	// shades stands
	std::vector<float> out;
	if (!(z.held > 0.0) || !(z.bulk > 0.0) || samples < 1 || (z.beyond <= 0.0 && z.bed <= 0.0 && z.top >= z.bulk)) {
		return out;
	}
	out.resize(static_cast<size_t>(samples));
	const double total = z.beyond + z.bulk;
	if (!z.parts.empty()) {
		double mean = 0.0;
		for (const Sized &p : z.parts) {
			mean += p.m3 / p.size_m / total;
		}
		for (int k = 0; k < samples; ++k) {
			const double from = total * k / samples, to = total * (k + 1) / samples;
			double in = 0.0;
			for (const Sized &p : z.parts) {
				in += (z.rising ? z.between(p, z.bulk - to, z.bulk - from) : z.between(p, from - z.beyond, to - z.beyond)) / p.size_m;
			}
			out[static_cast<size_t>(k)] = static_cast<float>(in / (to - from) / mean);
		}
		return out;
	}
	const double over_mean = total / std::max(z.top - z.bed, 1e-12 * total);
	const double lo = z.rising ? z.bulk - z.top : z.beyond + z.bed, hi = z.rising ? z.bulk - z.bed : z.beyond + z.top;
	for (int k = 0; k < samples; ++k) {
		const double from = total * k / samples, to = total * (k + 1) / samples;
		const double in = std::max(std::min(to, hi) - std::max(from, lo), 0.0);
		out[static_cast<size_t>(k)] = static_cast<float>(in / (to - from) * over_mean);
	}
	return out;
}

auto Lab::Impl::section_of(const Item &x, double bulk) const -> double {
	const chem::CellMeta &column = world().meta(x.cell);
	const double height = column.column_area > 0.0 ? chem::column_height(column, bulk) : 0.0;
	return height > 0.0 ? bulk / height : chem::portable::pow(bulk, 2.0 / 3.0);
}

auto Lab::Impl::Zones::between(const Sized &p, double from, double to) const -> double {
	const double lo = std::max(from, bed), hi = std::min(to, std::min(began, bulk));
	return hi > lo ? p.thick * (fronts::depth_left(p.fallen, began - lo) - fronts::depth_left(p.fallen, began - hi)) : 0.0;
}

auto Lab::Impl::sizes_at(const Zones &z, const Whole &all, double from, double to, double bed, std::vector<chem::SizeShare> &out) const -> void {
	std::vector<size_t> solids;
	for (const Sized &p : z.parts) {
		const SpeciesId id{ static_cast<int32_t>(p.species) };
		if (!chem::graded(all.state, id) || std::find(solids.begin(), solids.end(), p.species) != solids.end()) {
			continue;
		}
		solids.push_back(p.species);
		const SpeciesDef &def = table().species(id);
		for (const chem::Grade &g : chem::grades_of(all.state, id)) {
			const double size = chem::grade_diameter(def, g), m3 = g.quanta * MOL_PER_QUANTUM * def.molar_volume;
			double there = 0.0, held = 0.0;
			for (const Sized &q : z.parts) {
				if (q.species == p.species && q.size_m == size) {
					there += z.between(q, from, to);
					held += q.m3;
				}
			}
			out.push_back({ id.index, size, m3 > 0.0 ? std::clamp((there + bed * std::max(m3 - held, 0.0)) / m3, 0.0, 1.0) : 0.0 });
		}
	}
}

auto Lab::Impl::at_level(const Set &s, double bulk) -> Item::Falling {
	// (Stage 513) its liquid poured off, drawn or dried from over where its cloud began: each size stands as it stood, under
	// the new surface (fronts::depth_left's `over`). A rising set's heights are from that surface: it began as much nearer
	Item::Falling f = s.falling;
	if (s.rising) {
		f.began_m3 = std::min(f.began_m3, bulk);
	}
	return f;
}

auto Lab::Impl::sized(const Item &x, const Set &s, const Whole &all) const -> Zones {
	Zones z = zones_of(s, all);
	z.parts = parts_of(x, s, all, z);
	z.began = at_level(s, z.bulk).began_m3;
	return z;
}

// (Stage 513) a size's share that is in its set's flocs: the share that sticks, all or none of it within a thousandth (a
// precipitate's micron is a floc's, not a hundred thousandth of it grains that fall alone)
static double in_flocs(std::string_view solid, double grain_m) {
	const double sticks = flocs::sticks(solid, grain_m);
	return sticks > 0.999 ? 1.0 : sticks < 1e-3 ? 0.0 : sticks;
}

auto Lab::Impl::parts_of(const Item &x, const Set &s, const Whole &all, const Zones &z) const -> std::vector<Sized> {
	// (Stage 513, GAME_SPEC §6 Sizes settling) what its cloud holds, by size: of each solid what its strata do not hold
	// (Stage 500's held_of; a set that keeps no strata, its share of all of them), shared among its classes by how far each
	// has come down since the cloud was let go (lab/fronts.hpp). Its cohesive grains, whatever their size, are in its flocs,
	// which fall as one; the rest each alone, a class's neighbours' edges its own
	std::vector<Sized> out;
	const Item::Falling falling = at_level(s, z.bulk);
	const double began = falling.began_m3, reach = began - z.bed;
	if (!(z.held > 0.0) || !(reach > 0.0) || !(all.liquid_m3 > 0.0)) {
		return out;
	}
	const CellState &state = all.state;
	const Item *own = s.of != nullptr && !s.rising && !(s.beyond_m3 > 0.0) && !s.of->strata.empty() ? s.of : nullptr;
	struct Of {
		size_t species = 0;
		double all_m3 = 0.0, m3 = 0.0, size_m = 0.0, tipped_m3 = 0.0, tipped_size_m = 0.0, heavier = 0.0;
	};
	std::vector<Of> solids;
	double held = 0.0;
	size_t sizes = 0;
	for (size_t k = state.amount.first(); k < state.amount.size(); k = state.amount.after(k)) {
		const SpeciesId id{ static_cast<int32_t>(k) };
		const SpeciesDef &def = table().species(id);
		if (state.amount[k] <= 0 || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0) || lump(state, k)) {
			continue;
		}
		const double heavier = buoyant(static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume, all.density, s.rising);
		if (!(heavier > 0.0)) {
			continue;
		}
		Of of{ k, static_cast<double>(state.amount[k]) * MOL_PER_QUANTUM * def.molar_volume, 0.0, 0.0, 0.0, 0.0, heavier };
		if (own != nullptr) {
			const Held up = held_of(*own, state, k);
			of.m3 = up.m3;
			of.size_m = up.size_m;
			of.tipped_m3 = up.tipped_m3;
			of.tipped_size_m = up.tipped_size_m;
		}
		held += of.m3 + of.tipped_m3;
		solids.push_back(of);
	}
	if (!(held > 1e-9 * z.held)) {
		held = 0.0;
		for (Of &of : solids) { // (no strata to say: each its share)
			of.m3 = of.all_m3;
			of.size_m = particle_diameter(table(), state, SpeciesId{ static_cast<int32_t>(of.species) });
			held += of.m3;
		}
	}
	const double scale = held > 0.0 ? z.held / held : 0.0;
	std::vector<chem::Grades> classes(solids.size());
	for (size_t i = 0; i < solids.size(); ++i) {
		const SpeciesId id{ static_cast<int32_t>(solids[i].species) };
		if (chem::graded(state, id)) {
			classes[i] = chem::grades_of(state, id);
		}
		sizes += (solids[i].m3 > 0.0 ? std::max<size_t>(classes[i].size(), 1) : 0) + (solids[i].tipped_m3 > 0.0 ? 1 : 0);
	}
	if (sizes < 2) {
		return out;
	}
	const double viscosity = chem::cell_liquid_viscosity(table(), state, all.kelvin), section = section_of(x, z.bulk);
	const Field field = field_of(x);
	const double steeper = field.surface > 0.0 ? field.gradient / field.surface / section : 0.0;
	const fronts::Fallen flocs_fell{ falling.flocs_m3, falling.flocs_m3 };
	// (poured off, drawn or dried since the last step: what is left of a size is what stood under the surface that is now)
	const double over = std::max(began - z.bulk, 0.0);
	const auto left_of = [&](const fronts::Fallen &fell) {
		const Item::Falling &was = s.falling;
		const double whole = z.bulk < was.level_m3 ? fronts::depth_left(fell, was.began_m3 - z.bed, std::max(was.began_m3 - was.level_m3, 0.0)) : 0.0;
		return whole > 0.0 ? std::clamp(fronts::depth_left(fell, reach, over) / whole, 0.0, 1.0) : 1.0;
	};
	double alone = 0.0;
	const auto take = [&](const Of &of, const std::vector<double> &m3, const std::vector<double> &size, double up, bool tipped) {
		std::vector<double> speed;
		for (const double d : size) {
			speed.push_back(flocs::fall_m_s(of.heavier, d, all.density, viscosity, field.surface) * section);
		}
		const std::vector<fronts::Size> falls = fronts::sizes_of(m3, size, speed);
		std::vector<fronts::Size> each;
		std::vector<double> had(2 * m3.size(), 0.0), under(2 * m3.size(), 0.0); // (what it held of each; of that, what stood under a cut)
		std::vector<Sized> each_of;
		// (what it held of each as the last step ended, at the size nearest it now: they grow and dissolve by hairs)
		const std::string_view name = table().species(SpeciesId{ static_cast<int32_t>(of.species) }).id;
		for (const Item::Falling::Size &was : s.falling.sizes) {
			if (tipped || was.species != name) {
				continue;
			}
			size_t at = 0;
			double nearest = std::numeric_limits<double>::infinity();
			for (size_t k = 0; k < size.size(); ++k) {
				const double apart = size[k] > was.size_m ? size[k] / was.size_m : was.size_m / size[k];
				at = apart < nearest ? k : at;
				nearest = std::min(nearest, apart);
			}
			had[2 * at + (was.clumped ? 1 : 0)] += was.m3;
		}
		for (size_t k = 0; k < m3.size(); ++k) {
			const double sticks = in_flocs(name, size[k]);
			for (const bool clumped : { false, true }) {
				Sized p{ of.species, 0.0, size[k], 0.0, clumped, falls[k], clumped ? flocs_fell : fronts::fallen(falls[k], falling.clock_s, steeper) };
				p.size.m3 = m3[k] * (clumped ? sticks : 1.0 - sticks);
				each.push_back(p.size);
				each_of.push_back(p);
			}
			// (no more of it than there is)
			const double both = had[2 * k] + had[2 * k + 1], most = both > m3[k] ? m3[k] / both : 1.0;
			had[2 * k] *= most;
			had[2 * k + 1] *= most;
			under[2 * k] = had[2 * k] * left_of(each_of[2 * k].fallen);
			under[2 * k + 1] = had[2 * k + 1] * left_of(each_of[2 * k + 1].fallen);
		}
		// (fewer than were kept: first what a cut took off the top, each size what stood there of it)
		const double kept_m3 = std::accumulate(had.begin(), had.end(), 0.0), under_m3 = std::accumulate(under.begin(), under.end(), 0.0);
		if (kept_m3 > up && kept_m3 > under_m3) {
			const double part = std::min((kept_m3 - up) / (kept_m3 - under_m3), 1.0);
			for (size_t k = 0; k < had.size(); ++k) {
				had[k] -= part * (had[k] - under[k]);
			}
		}
		const std::vector<double> holds = fronts::held_of(each, had, up);
		for (size_t k = 0; k < each_of.size(); ++k) {
			if (holds[k] > 1e-12 * z.held) {
				const double depth = fronts::depth_left(each_of[k].fallen, reach, over);
				each_of[k].m3 = holds[k];
				each_of[k].thick = depth > 0.0 ? holds[k] / depth : 0.0;
				alone += each_of[k].clumped ? 0.0 : holds[k];
				out.push_back(each_of[k]);
			}
		}
	};
	for (size_t i = 0; i < solids.size(); ++i) {
		const Of &of = solids[i];
		if (of.m3 > 0.0) {
			std::vector<double> m3, size;
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(of.species) });
			for (const chem::Grade &g : classes[i]) {
				m3.push_back(g.quanta * MOL_PER_QUANTUM * def.molar_volume);
				size.push_back(chem::grade_diameter(def, g));
			}
			if (classes[i].empty()) {
				m3.push_back(std::max(of.all_m3, of.m3 * scale));
				size.push_back(of.size_m);
			}
			take(of, m3, size, of.m3 * scale, false);
		}
		if (of.tipped_m3 > 0.0) {
			take(of, { of.tipped_m3 * scale }, { of.tipped_size_m }, of.tipped_m3 * scale, true);
		}
	}
	if (!(alone > 1e-6 * z.held)) {
		out.clear(); // (all of them in its flocs: one front, as Stage 316's)
	}
	return out;
}

auto Lab::Impl::band_of(const Item &x, const Whole &all, bool rising) const -> Band {
	// (Stage 485, GAME_SPEC §6 Floating and banding) where the kernel holds each of its solids (Stage 71's moves: in the
	// layer whose liquid is lighter and the one under it denser), which of them are this set's by that layer's liquid,
	// and the bulk past their band
	Band b;
	b.region = all;
	const std::vector<std::vector<CellId>> chains = layered(x) ? chains_of(x) : std::vector<std::vector<CellId>>{};
	if (chains.size() != 1) { // (one cell, or split side by side: its whole)
		b.any = sinking_of(all, nullptr, rising) > 0.0;
		return b;
	}
	std::vector<CellId> cells{ x.cell };
	cells.insert(cells.end(), chains[0].begin(), chains[0].end());
	const size_t n = cells.size();
	std::vector<double> bulk(n, 0.0), rho(n, 0.0); // (each layer's liquid's density as the kernel reads it; 0: none)
	for (size_t k = 0; k < n; ++k) {
		const CellState &state = world().snapshot_cell(cells[k]);
		const double kel = kelvin(cells[k]);
		bulk[k] = liquid_m3(state, kel) + solid_m3(state);
		double d = 0.0;
		rho[k] = liquid_m3(state, kel) > 0.0 && chem::liquid_density(table(), state, kel, d) ? d : 0.0;
	}
	// each of its solids: its band past the layers it still crosses (a sinking one's the first liquid under it denser
	// than it, a rising one's the first over it lighter), the bulk past that band
	double every = 0.0, past = 0.0;
	size_t far = rising ? n - 1 : 0;
	for (size_t k = 0; k < n; ++k) {
		if (!(rho[k] > 0.0)) {
			continue; // (what lies in no liquid falls into the liquid under it)
		}
		const CellState &state = world().snapshot_cell(cells[k]);
		for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
			const SpeciesId id{ static_cast<int32_t>(s) };
			const SpeciesDef &def = table().species(id);
			if (state.amount[s] <= 0 || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0) || lump(state, s)) {
				continue;
			}
			const double own = static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume;
			if (!(buoyant(own, rho[k], rising) > 0.0)) {
				continue;
			}
			const double m3 = static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
			size_t band = k; // (the last layer it crosses)
			double beyond = 0.0;
			if (rising) {
				for (size_t j = k; j-- > 0;) {
					if (rho[j] > 0.0 && rho[j] < own) {
						for (size_t i = 0; i <= j; ++i) {
							beyond += bulk[i];
						}
						break;
					}
					band = j;
				}
			} else {
				for (size_t j = k + 1; j < n; ++j) {
					if (rho[j] > own) {
						for (size_t i = j; i < n; ++i) {
							beyond += bulk[i];
						}
						break;
					}
					band = j;
				}
			}
			every += m3;
			past += m3 * beyond;
			far = rising ? std::min(far, band) : std::max(far, band);
		}
	}
	if (!(every > 0.0)) {
		return b;
	}
	b.any = true;
	b.beyond_m3 = past / every;
	if (rising ? far == 0 || (far == 1 && !(bulk[0] > 0.0)) : far == n - 1) {
		return b; // (its band reaches its whole: its surface's layer, or its floor's)
	}
	// the layers on its side of its band, as one
	CellState region = world().snapshot_cell(cells[rising ? far : 0]);
	for (size_t k = rising ? far + 1 : 1; k < (rising ? n : far + 1); ++k) {
		const CellState &l = world().snapshot_cell(cells[k]);
		for (size_t s = l.amount.first(); s < l.amount.size(); s = l.amount.after(s)) {
			region.amount[s] += l.amount[s];
		}
		for (size_t s = l.particles.first(); s < l.particles.size(); s = l.particles.after(s)) {
			region.particles[s] += l.particles[s];
		}
		region.energy += l.energy;
	}
	b.region.state = std::move(region);
	b.region.liquid_m3 = liquid_m3(b.region.state, b.region.kelvin);
	double region_rho = 0.0;
	b.region.density = b.region.liquid_m3 > 0.0 && chem::liquid_density(table(), b.region.state, b.region.kelvin, region_rho) ? region_rho : 0.0;
	return b;
}

auto Lab::Impl::graded_of(const Item &x) const -> Graded {
	Graded out;
	const CellMeta &top = world().meta(x.cell);
	const double most = 2.0 * chem::STANDARD_GRAVITY;
	if (!(top.field > most || (top.held_field > most && top.held_ticks >= top.mixed_ticks))) {
		return out; // (no rotor's, or stirred since)
	}
	// (Stage 1041: a column its field orders is one cell, its top, where it holds one liquid)
	std::vector<CellId> cells;
	if (layered(x)) {
		const std::vector<std::vector<CellId>> chains = chains_of(x);
		if (chains.size() != 1) {
			return out;
		}
		cells.assign(chains[0].rbegin(), chains[0].rend());
	}
	cells.push_back(x.cell);
	// (Stage 1287) what is read of it is its lumps' alone (floored_of, rests_of, slabs_of): a column whose solids are all
	// grains, a powder or a suspension, has none to place, and its liquid's density by height is not asked
	const CellState every = whole(x);
	bool lumps = false;
	for (const CellId c : cells) {
		const CellState &state = world().snapshot_cell(c);
		for (size_t s = state.amount.first(); !lumps && s < state.amount.size(); s = state.amount.after(s)) {
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
			lumps = state.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && def.molar_volume > 0.0 && lump(every, s);
		}
	}
	if (!lumps) {
		return out;
	}
	const size_t n = cells.size();
	std::vector<double> foot(n + 1, 0.0), rho(n, 0.0);
	std::vector<double> solid; // each solid's own volume in the whole column, m^3
	for (size_t k = 0; k < n; ++k) {
		const CellState &state = world().snapshot_cell(cells[k]);
		const double kel = kelvin(cells[k]);
		foot[k + 1] = foot[k] + draw::solution_m3(table(), state, kel);
		if (!(liquid_m3(state, kel) > 0.0) || !chem::liquid_density(table(), state, kel, rho[k]) || !(rho[k] > 0.0)) {
			return out;
		}
		solid.resize(state.amount.size(), 0.0);
		for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
			if (state.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && def.molar_volume > 0.0) {
				solid[s] += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
			}
		}
	}
	// (Stage 1041, GAME_SPEC §6 "Cells and profiles") where each solid's density is the liquid's, from the floor up: its band in
	// the first layer whose liquid's density by height (its profile's) meets it (chem::sediment::band), at that layer's foot
	// where the one under it was lighter, or at the surface
	Simulation &column = const_cast<Simulation &>(*sim); // (its shapes read: a memo, nothing of its state)
	const size_t species = solid.size();
	std::vector<double> mark(species, 0.0);
	out.at.assign(species, Graded::None);
	out.lump.assign(species, false);
	out.centre_m3.assign(species, 0.0);
	out.m3 = foot[n];
	for (size_t s = 0; s < species; ++s) {
		if (!(solid[s] > 0.0)) {
			continue;
		}
		out.m3 += solid[s];
		const SpeciesId id{ static_cast<int32_t>(s) };
		const double own = static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / table().species(id).molar_volume;
		out.at[s] = Graded::Surface;
		out.lump[s] = lump(every, s);
		mark[s] = foot[n];
		for (size_t k = 0; k < n; ++k) {
			const double h = column.layer_thickness(cells[k]);
			const chem::sediment::Band b = h > 0.0 ? column.band(cells[k], id) : chem::sediment::Band{};
			const double rho_foot = h > 0.0 ? column.floor_density(cells[k]) : rho[k];
			if (own >= rho_foot) {
				out.at[s] = k == 0 ? Graded::Floor : Graded::Within;
				mark[s] = foot[k];
				break;
			}
			if (h > 0.0 && b.at == chem::sediment::Band::At::Within) {
				out.at[s] = Graded::Within;
				// (its height in the layer to the volume under it by the vessel's own shape, Stage 1041)
				const double f = std::clamp(b.centre / h, 0.0, 1.0);
				const glass::Vessel *g = x.glassware.empty() ? nullptr : glass::find(x.glassware, x.nominal_ml);
				const double lo = g != nullptr ? g->level(foot[k] * 1e6) : 0.0, hi = g != nullptr ? g->level(foot[k + 1] * 1e6) : 0.0;
				mark[s] = g != nullptr && hi > lo ? g->volume_below(lo + f * (hi - lo)) * 1e-6 : foot[k] + (foot[k + 1] - foot[k]) * f;
				break;
			}
		}
	}
	// and in all it holds: the solids under it, and half its own (those it holds alone: few of the species)
	std::vector<size_t> held;
	for (size_t s = 0; s < species; ++s) {
		if (solid[s] > 0.0) {
			held.push_back(s);
		}
	}
	for (size_t s = 0; s < species; ++s) {
		double under = 0.0;
		for (const size_t o : held) {
			under += mark[o] < mark[s] ? solid[o] : 0.0;
		}
		out.centre_m3[s] = mark[s] + under + 0.5 * solid[s];
	}
	return out;
}

auto Lab::Impl::rests_of(const Item &x) const -> std::vector<double> {
	// (Stage 485, GAME_SPEC §6 Floating and banding) its column's cells from its floor up: each one's span of its contents
	// (its solution's volume as a draw reads it, Stage 474, and its solids'), its liquid's density
	std::vector<CellId> cells;
	const std::vector<std::vector<CellId>> chains = layered(x) ? chains_of(x) : std::vector<std::vector<CellId>>{};
	if (chains.size() == 1) {
		cells.assign(chains[0].rbegin(), chains[0].rend());
	}
	cells.push_back(x.cell);
	const size_t n = cells.size();
	std::vector<double> foot(n + 1, 0.0), rho(n, 0.0);
	for (size_t k = 0; k < n; ++k) {
		const CellState &state = world().snapshot_cell(cells[k]);
		const double kel = kelvin(cells[k]);
		foot[k + 1] = foot[k] + draw::solution_m3(table(), state, kel) + solid_m3(state);
		double d = 0.0;
		rho[k] = liquid_m3(state, kel) > 0.0 && chem::liquid_density(table(), state, kel, d) ? d : 0.0;
	}
	const size_t species = world().snapshot_cell(x.cell).amount.size();
	const std::vector<bool> aground = floored_of(x).aground; // (a pile its liquid cannot bear: on the floor)
	std::vector<double> at(species, 0.0), of(species, 0.0);
	for (size_t k = 0; k < n; ++k) {
		const CellState &state = world().snapshot_cell(cells[k]);
		for (size_t s = state.amount.first(); s < species && s < state.amount.size(); s = state.amount.after(s)) {
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
			if (state.amount[s] <= 0 || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0)) {
				continue;
			}
			const double own = static_cast<double>(table().molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-9 / def.molar_volume;
			const double q = static_cast<double>(state.amount[s]);
			size_t bears = rho[k] > own ? k : k > 0 ? k - 1 : n; // (the cell it lies on; n: the floor)
			while (bears < n && bears + 1 < n && rho[k] > own && rho[bears + 1] > own) {
				++bears;
			}
			const bool stands = bears < n && rho[bears] > own && n - 1 - bears < aground.size() && aground[n - 1 - bears];
			at[s] += q * (stands ? 0.0 : rho[k] > own ? foot[k + 1] : foot[k]);
			of[s] += q;
		}
	}
	std::vector<double> out(species, -1.0);
	for (size_t s = 0; s < species; ++s) {
		out[s] = of[s] > 0.0 ? at[s] / of[s] * 1e6 : -1.0;
	}
	// (Stage 508) a lump in a rotor's gradient: its band's middle, or the surface, or the floor
	const Graded graded = graded_of(x);
	for (size_t s = 0; s < graded.at.size() && s < species; ++s) {
		if (graded.at[s] != Graded::None && graded.lump[s]) {
			out[s] = graded.at[s] == Graded::Floor ? 0.0 : (graded.at[s] == Graded::Surface ? foot[n] : graded.centre_m3[s]) * 1e6;
		}
	}
	return out;
}

auto Lab::Impl::zoned(const Item &x, const Whole &all, bool rising, Set &s, Whole &region) const -> Zones {
	s = set_of(x, rising);
	const Band b = band_of(x, all, rising);
	region = b.region;
	s.beyond_m3 = b.beyond_m3;
	solids_are(s, region);
	return sized(x, s, region);
}

auto Lab::Impl::settle(Item &x, double gives, double keeps) -> double {
	// (Stage 316, GAME_SPEC §6 A settling suspension) its sinking solids' zones; (Stage 485, Floating and banding) its
	// rising ones' alike, mirrored. What is held up of both, of all its solids, is `suspended`
	// (Stage 554) what has grown into one piece is not lifted, however its liquid turns
	gives = block(x) ? 0.0 : gives;
	const Whole all = whole_of(x);
	const double every = solid_m3(all.state);
	const Band down = band_of(x, all, false);
	Set sinking = set_of(x, false);
	sinking.beyond_m3 = down.beyond_m3;
	const double held = settle_set(x, sinking, down.region, gives, keeps);
	put_set(x, sinking);
	double rising_held = 0.0;
	const Band up = band_of(x, all, true);
	if (up.any) {
		Set rising = set_of(x, true);
		rising.beyond_m3 = up.beyond_m3;
		rising_held = settle_set(x, rising, up.region, gives, keeps);
		put_set(x, rising);
	} else {
		x.rise = Item::Rise{}; // (none rises: as a bench sets them out, all of what comes to rise lies in its cream)
	}
	x.suspended = every > 0.0 && held + rising_held > 0.0 ? std::clamp((held + rising_held) / every, 0.0, 1.0) : 0.0;
	return held;
}

auto Lab::Impl::lifts_of(const Set &s, const Whole &all, double flocs_m_s) const -> std::vector<Lift> {
	// (Stage 513) every size of a set's solids, lying or held, the slowest to fall first: what a liquid's turning lifts
	std::vector<Lift> out;
	const CellState &state = all.state;
	const double viscosity = chem::cell_liquid_viscosity(table(), state, all.kelvin);
	size_t sizes = 0;
	double alone = 0.0, m3 = 0.0;
	for (size_t k = state.amount.first(); k < state.amount.size(); k = state.amount.after(k)) {
		const SpeciesId id{ static_cast<int32_t>(k) };
		const SpeciesDef &def = table().species(id);
		if (state.amount[k] <= 0 || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0) || lump(state, k)) {
			continue;
		}
		const double heavier = buoyant(static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume, all.density, s.rising);
		if (!(heavier > 0.0)) {
			continue;
		}
		const auto add = [&](double of, double size) {
			const double sticks = in_flocs(def.id, size);
			out.push_back({ of * (1.0 - sticks), heavier * GRAVITY, flocs::fall_m_s(heavier, size, all.density, viscosity) });
			out.push_back({ of * sticks, heavier * GRAVITY, flocs_m_s });
			alone += of * (1.0 - sticks);
			m3 += of;
			++sizes;
		};
		if (chem::graded(state, id)) {
			for (const chem::Grade &g : chem::grades_of(state, id)) {
				add(g.quanta * MOL_PER_QUANTUM * def.molar_volume, chem::grade_diameter(def, g));
			}
		} else {
			add(static_cast<double>(state.amount[k]) * MOL_PER_QUANTUM * def.molar_volume, particle_diameter(table(), state, id));
		}
	}
	if (sizes < 2 || !(alone > 1e-6 * m3)) {
		return {};
	}
	std::stable_sort(out.begin(), out.end(), [](const Lift &a, const Lift &b) { return a.speed < b.speed; });
	return out;
}

auto Lab::Impl::settle_set(Item &x, Set &s, const Whole &all, double gives, double keeps) -> double {
	// (Stage 316, GAME_SPEC §6 A settling suspension) Kynch's zones over the step: the cloud's top sinks at its flocs'
	// speed at its share, v(phi); the bed's top rises by the shock between the cloud and the bed, the bed taking
	// phi v phi_b / (phi_b - phi) a unit of area a second; where the two meet, or the cloud fills its flocs' network, all
	// lies. Its bed packs as its network drains. Stirred (K3): the cloud's top at the level, and what the stirrer's work
	// holds up lifted from the bed as fast as the liquid turns, or settling back. M7 off, or an open outlet under it: what
	// is not held up lies at once. (Stage 485) A rising set's heights are from its liquid's surface down, its bed its cream
	if (!s.rising) {
		x.gelled = 0.0;
		x.bed_field = chem::STANDARD_GRAVITY;
	}
	solids_are(s, all);
	double weight = 0.0;
	const Zones z = zones_of(s, all);
	sinking_of(all, &weight, s.rising);
	double left_held = 0.0;
	const auto rest = [&](double lying, double top, double bed_share) {
		const double held = z.solids - lying;
		s.lying_m3 = lying;
		s.cloud_m3 = held > 0.0 ? top : 0.0;
		s.bed_share = lying > 0.0 ? bed_share : 0.0;
		left_held = held > 0.0 ? held : 0.0;
		if (left_held > 0.0 && s.falling.began_m3 > 0.0) {
			s.falling.held_m3 = left_held;
			s.falling.level_m3 = z.bulk;
		} else {
			s.falling = Item::Falling{};
		}
	};
	if (!s.rising) {
		x.came_down.clear();
	}
	if (!(z.solids > 0.0)) {
		s.floc_m = 0.0; // (no sinking solid in its liquid)
		rest(0.0, 0.0, 0.0);
		return left_held;
	}
	const double dt = sim->step_seconds();
	// (the cloud's held-up solids a m^3 of its liquid: what its flocs grow at)
	const auto cloud_of = [](double share) { return share < 1.0 ? share / (1.0 - share) : 1e300; };
	flocs::Suspension sus = suspension(s, gives, cloud_of(z.share), all);
	// (Stage 468, GAME_SPEC §11 In a field) a tube spinning: each front at the field where it stands, its depth under its
	// liquid's surface; its law at its surface's field and at its foot's, a front's speed between them on a log-log line.
	// (Stage 485) A rising set's fronts stand at `m3` from its surface: their depth the height that bulk takes over its
	// level
	const Field field = field_of(x);
	const bool fielded = !field.standard();
	const glass::Vessel *shape = fielded ? glass::find(x.glassware, x.nominal_ml) : nullptr;
	const double column_area = world().meta(x.cell).column_area;
	const auto height_m = [&](double m3) {
		return shape != nullptr ? shape->level(m3 * 1e6) * 1e-2 : (column_area > 0.0 ? m3 / column_area : 0.0);
	};
	// (Stage 485) a front `m3` from its set's start, from its floor: a sinking set's start its band over the bulk past
	// it, a rising set's region reaching its floor from its band down
	const auto from_floor = [&](double m3) { return s.rising ? std::max(z.bulk - m3, 0.0) : z.beyond + m3; };
	const double surface_m = fielded ? height_m(z.beyond + z.bulk) : 0.0;
	const auto depth_m = [&](double m3) { return surface_m - height_m(from_floor(m3)); };
	const auto field_at = [&](double m3) { return field.surface + field.gradient * std::max(depth_m(m3), 0.0); };
	if (fielded) {
		sus.field = field_at(s.lying_m3 > 0.0 && z.bed_share > 0.0 ? std::min(s.lying_m3, z.solids) / z.bed_share : 0.0); // (its bed's top's)
	}
	if (s.grain_m > 0.0 && z.held > 0.0) {
		s.floc_m = flocs::grown_m(s.floc_m, dt, sus);
	} else if (!(s.grain_m > 0.0)) {
		s.floc_m = 0.0;
	}
	const flocs::Law law = fielded ? flocs::Law{} : law_of(s, sus);
	flocs::Law at_surface{}, at_foot{};
	const double surface_field = field.surface, foot_field = fielded ? field.surface + field.gradient * surface_m : field.surface;
	if (fielded) {
		flocs::Suspension f = sus;
		f.field = surface_field;
		at_surface = law_of(s, f, coarse_at(s, all, surface_field));
		f.field = foot_field;
		at_foot = law_of(s, f, coarse_at(s, all, foot_field));
	}
	// a front's speed at its share, standing at `m3` of the bulk from its start
	const auto speed_at = [&](double share, double m3) {
		if (!fielded) {
			return flocs::settling_speed(law, share);
		}
		const double near = flocs::settling_speed(at_surface, share), deep = flocs::settling_speed(at_foot, share);
		if (!(foot_field > surface_field) || !(near > 0.0) || !(deep > 0.0)) {
			return near;
		}
		const double t = chem::portable::log(field_at(m3) / surface_field) / chem::portable::log(foot_field / surface_field);
		return near * chem::portable::exp(t * chem::portable::log(deep / near));
	};
	const double gel = gel_share(s);
	const double area = world().meta(x.cell).column_area > 0.0 ? world().meta(x.cell).column_area : chem::portable::pow(z.bulk, 2.0 / 3.0);
	// (Stage 485) the cross-section where a front stands, `m3` of the bulk from its start (its floor; a rising set's
	// surface), by its column's shape (a beaker's rounded foot is narrower than its body; a conical tube narrows to its
	// tip): a front moves up or down by what crosses it over that area
	const chem::CellMeta &column = world().meta(x.cell);
	const auto area_at = [&](double m3) {
		const double a = column.column_area > 0.0 ? chem::column_area(column, chem::column_height(column, std::max(from_floor(m3), 0.0))) : 0.0;
		return a > 0.0 ? a : area;
	};
	// (Stage 522) how much of the cloud's bulk its grains fall through a second: over the widest section it fills, not its
	// bed's. What comes down on a wall that narrows under it (a conical tube's) slides down it to the bed, and what falls
	// from under one that narrows over it (a round flask's) leaves clear liquid, which rises: the cloud clears as fast as its
	// grains fall on all that lies under it (Ponder, Nakamura and Kuroda's), and keeps its share. In a field that grows
	// downward the cloud thins as it spreads: by what its foot outruns its top over its height
	const auto crosses = [&](double bed, double top, double at_top, double at_bed) {
		double widest = 0.0;
		for (int i = 0; i <= 8; ++i) {
			widest = std::max(widest, area_at(bed + (top - bed) * i / 8.0));
		}
		const double height = fielded ? depth_m(bed) - depth_m(top) : 0.0;
		return widest * at_top + (height > 0.0 ? std::max(at_bed - at_top, 0.0) * (top - bed) / height : 0.0);
	};
	// what the turning holds up (K3; a stream landing in it too): what lifting them takes, their weight in the liquid times
	// the speed they fall at their share, against the share of its work that raises them (MIXING_EFFICIENCY)
	double most = 0.0;
	if (gives > 0.0) {
		// (Stage 500) all of them are what it lifts: of more than one solid, at all of theirs' law, not its cloud's own
		const bool mix = s.many && !fielded;
		flocs::Law every_law{};
		if (mix) {
			Set whole = s;
			solids_are(whole, all, true);
			every_law = law_of(whole, suspension(whole, gives, cloud_of(z.share), all));
		}
		const std::vector<Lift> lifts = fielded ? std::vector<Lift>{} : lifts_of(s, all, flocs::settling_m_s(s.floc_m, sus) / fronts::hindrance(z.share));
		const auto lifting = [&](double held) {
			const double cloud = z.bulk - (z.solids - held) / z.bed_share, share = cloud > 0.0 ? std::min(held / cloud, 1.0) : 0.0;
			if (!lifts.empty()) {
				// (Stage 513) of several sizes, the slowest to fall first: each its weight at its own speed, all hindered alike
				double left = held, watts = 0.0;
				for (const Lift &l : lifts) {
					const double of = std::min(l.m3, left);
					watts += of * l.n_m3 * l.speed;
					left -= of;
				}
				return cloud > 0.0 ? watts * fronts::hindrance(share) : 0.0;
			}
			return held > 0.0 && cloud > 0.0 ? weight / z.solids * held * (mix ? flocs::settling_speed(every_law, share) : speed_at(share, z.bulk)) : 0.0;
		};
		const double budget = chem::MIXING_EFFICIENCY * gives;
		most = z.solids;
		if (lifting(most) > budget) {
			double lo = 0.0, hi = z.solids;
			for (int i = 0; i < 48; ++i) {
				const double mid = 0.5 * (lo + hi);
				(lifting(mid) > budget ? hi : lo) = mid;
			}
			most = lo;
		}
		// (Stage 485) and no more than its liquid can carry as a cloud: its share under its network's, its bed (what is
		// not held) taking its own room (a slurry of more solid than liquid, crushed ice in its meltwater, is held up by
		// no stirring)
		if (!(z.solids < gel * z.bulk)) {
			const double space = z.bulk - z.solids / z.bed_share, keep = 1.0 - gel / z.bed_share;
			most = std::min(most, space > 0.0 && keep > 0.0 ? 0.999 * gel * space / keep : 0.0);
		}
	}
	// mixed to its level while its liquid turns (its stirrer's, and as it dies down), or while a stream landing in it holds
	// all it holds up (the liquid poured in mixes through it); else its cloud's top falls
	const bool mixed = x.stirred || x.swirl > 0.0 || most >= z.held;
	s.falling = at_level(s, z.bulk);
	double held = z.held, lying = z.solids - z.held, top = mixed ? z.bulk : z.top, bed_share = z.bed_share;
	const bool on = knob_on(x, knobs::Knob::Settling) && !(x.drains_to >= 0 && x.cap > 0.0);
	if (!on) {
		s.falling = Item::Falling{};
		held = std::min(most, z.solids); // (what is not held up lies at once)
		lying = z.solids - held;
		rest(lying, z.bulk, bed_share);
		return left_held;
	}
	const double floor = mixed ? std::min(most, held) : 0.0;
	// (Stage 513, GAME_SPEC §6 Sizes settling) its cloud let go: from its level, its clock at nought while it is mixed; what
	// is born in it since makes it that much younger
	if (held > 0.0 && (mixed || !(s.falling.began_m3 > 0.0))) {
		s.falling = Item::Falling{ mixed ? z.bulk : top, 0.0, 0.0, held, z.bulk, std::move(s.falling.sizes) };
	} else if (held > s.falling.held_m3 * (1.0 + 1e-9)) {
		const double old = s.falling.held_m3 / held;
		s.falling = Item::Falling{ old * s.falling.began_m3 + (1.0 - old) * z.bulk, old * s.falling.clock_s, old * s.falling.flocs_m3, held, z.bulk, std::move(s.falling.sizes) };
	}
	const std::vector<Sized> sizes = held > 0.0 && z.share < gel ? parts_of(x, s, all, z) : std::vector<Sized>{};
	const auto keep_sizes = [&](const std::vector<double> &m3) {
		s.falling.sizes.clear();
		for (size_t k = 0; k < sizes.size(); ++k) {
			if (m3[k] > 1e-12 * z.solids) {
				s.falling.sizes.push_back({ std::string(table().species(SpeciesId{ static_cast<int32_t>(sizes[k].species) }).id), sizes[k].size_m, m3[k], sizes[k].clumped });
			}
		}
	};
	if (sizes.empty()) {
		s.falling = Item::Falling{}; // (of one size: no clock)
	} else {
		std::vector<double> m3;
		for (const Sized &p : sizes) {
			m3.push_back(p.m3);
		}
		keep_sizes(m3);
	}
	if (mixed && most > held && x.swirl > 0.0) {
		// stirred up as fast as the liquid turns (the last thousandth: at once); a stream landing mixes what is held up,
		// and lifts nothing from the bed
		held = most - held < 1e-3 * z.solids ? most : held + (most - held) * (1.0 - keeps);
		lying = z.solids - held;
	} else if (!sizes.empty() && held > floor) {
		// (Stage 513) of several sizes, some falling alone: each by its own front, every grain hindered by all there are
		// (lab/fronts.hpp), in steps of a twentieth of the cloud at most where it is crowded; its flocs as one of them, at their
		// own speed. What lands packs as what it is
		const double section = section_of(x, z.bulk), steeper = field.surface > 0.0 ? field.gradient / field.surface / section : 0.0;
		const double flocs_m3_s = s.grain_m > 0.0 ? flocs::settling_m_s(s.floc_m, sus) * section : 0.0;
		const double began = s.falling.began_m3, level = std::min(began, z.bulk);
		double fastest = 0.0, bed = z.bed;
		std::vector<double> stays;
		std::vector<fronts::Fallen> was;
		std::vector<fronts::Size> up;
		for (const Sized &p : sizes) {
			up.push_back({ p.m3, p.clumped ? flocs_m3_s : p.size.slow, p.clumped ? flocs_m3_s : p.size.fast });
			fastest = std::max(fastest, p.clumped ? flocs_m3_s : p.size.fast);
			stays.push_back(p.m3);
			was.push_back(p.fallen);
		}
		const std::vector<double> floors = fronts::held_of(up, {}, floor);
		const int steps = z.share > 1e-3 ? std::clamp(static_cast<int>(std::ceil(fastest * dt / std::max(0.05 * (level - bed), 1e-12 * z.bulk))), 1, 32) : 1;
		for (int i = 0; i < steps && held > floor && level > bed; ++i) {
			// (where the grains are: the clear liquid they have left is no room of theirs)
			std::vector<double> deep;
			for (const fronts::Fallen &fell : was) {
				deep.push_back(fronts::depth_left(fell, began - bed, began - level));
			}
			s.falling.clock_s += dt / steps * fronts::hindrance(fronts::crowding(stays, deep));
			s.falling.flocs_m3 += flocs_m3_s * dt / steps;
			std::vector<fronts::Fallen> now;
			for (const Sized &p : sizes) {
				now.push_back(p.clumped ? fronts::Fallen{ s.falling.flocs_m3, s.falling.flocs_m3 } : fronts::fallen(p.size, s.falling.clock_s, steeper));
			}
			const auto lands = [&](const std::vector<double> &left, bool clumped) {
				double m3 = 0.0;
				for (size_t k = 0; k < sizes.size(); ++k) {
					m3 += !clumped || sizes[k].clumped ? stays[k] - left[k] : 0.0;
				}
				return m3;
			};
			const double bed_was = bed;
			fronts::Settled next = fronts::settled(stays, was, now, began, level, bed, gel, steeper);
			double all_of = lands(next.held, false);
			const double packs = all_of > 0.0 ? fresh_share(lands(next.held, true) / all_of, s.grain_m, s.floc_m) : gel;
			if (std::abs(packs - gel) > 1e-3 * gel) {
				next = fronts::settled(stays, was, now, began, level, bed, packs, steeper);
				all_of = lands(next.held, false);
			}
			// (what its liquid's turning holds up, the slowest first, does not land)
			double lands_m3 = 0.0;
			held = 0.0;
			for (size_t k = 0; k < sizes.size(); ++k) {
				const double left = std::min(std::max(next.held[k], floors[k]), stays[k]);
				lands_m3 += stays[k] - left;
				stays[k] = left;
				held += left;
			}
			bed = all_of > 0.0 ? bed_was + lands_m3 / all_of * (next.bed - bed_was) : bed_was;
			was = std::move(now);
		}
		lying = z.solids - held;
		bed_share = bed > 0.0 ? std::min(lying / bed, flocs::constants().packing) : bed_share;
		double least = std::numeric_limits<double>::infinity();
		for (size_t k = 0; k < sizes.size(); ++k) {
			const Sized &p = sizes[k];
			least = stays[k] > 1e-9 * z.solids ? std::min(least, was[k].least) : least;
			if (!s.rising && p.m3 > stays[k]) {
				const double m3 = p.m3 - stays[k];
				x.came_down.push_back({ std::string(table().species(SpeciesId{ static_cast<int32_t>(p.species) }).id), m3, m3 / (3.14159265358979323846 / 6.0 * p.size_m * p.size_m * p.size_m) });
			}
		}
		top = mixed ? z.bulk : std::max(std::min(began - std::min(least, began), level), bed);
		keep_sizes(stays);
		if (mixed) {
			s.falling.began_m3 = z.bulk;
			s.falling.clock_s = s.falling.flocs_m3 = 0.0;
		}
	} else if (held > floor) {
		// settling, in steps of a twentieth of the cloud at most
		const double phi = z.share, v = fielded ? flocs::settling_speed(at_foot, phi) : flocs::settling_speed(law, phi);
		const double moves = phi < gel ? area_at(top) * v * (1.0 + phi / (gel - phi)) * dt : 0.0;
		const int steps = std::clamp(static_cast<int>(std::ceil(moves / std::max(0.05 * (top - z.bed), 1e-12 * z.bulk))), 1, 32);
		const double h = dt / steps;
		for (int i = 0; i < steps && held > floor; ++i) {
			const double bed = lying / bed_share, cloud = top - bed;
			const double share = cloud > 1e-9 * z.bulk ? held / cloud : 1.0;
			if (share >= gel) {
				// its flocs fill the liquid: a network, which lies at its own share
				const double lies = held - floor;
				lying += lies;
				held = floor;
				bed_share = std::min(lying / (bed + lies / share), flocs::constants().packing);
				x.gelled = s.rising ? x.gelled : share;
				break;
			}
			const double speed = speed_at(share, top), rising = fielded ? speed_at(share, bed) : speed;
			const double clears = crosses(bed, top, speed, rising);
			const double joins = std::min(clears * gel * share / (gel - share) * h, held - floor);
			const double bulk = bed + joins / gel;
			lying += joins;
			held -= joins;
			bed_share = lying / bulk;
			if (!mixed) {
				top -= (fielded ? crosses(bed, top, speed, speed) : clears) * h;
				if (top <= bulk) { // (the cloud's top has met the bed's)
					lying += held;
					bed_share = lying / (bulk + held / gel);
					held = 0.0;
				}
			}
		}
	}
	// its bed packs as its network drains (its flocs' own; a heap's at its packing). (Stage 500: of more than one solid, each
	// stratum by its own, pack_strata, the bed's share then theirs)
	if (fielded && lying > 0.0 && !s.rising) {
		x.bed_field = field_at(lying / bed_share);
	}
	if (lying > 0.0 && s.grain_m > 0.0 && s.fine_share > 0.5) {
		if (fielded) {
			sus.field = field_at(lying / bed_share);
		}
		bed_share = flocs::packed_share(bed_share, dt, lying / area_at(0.5 * lying / bed_share), sus);
	}
	// (under a millionth of them: the last of a haze, nothing to see)
	if (held < 1e-6 * z.solids) {
		lying = z.solids;
	}
	rest(lying, top, bed_share);
	return left_held;
}

auto Lab::Impl::carried(const Item &x, double slice_m3) const -> Carried {
	// the slice a pour takes from the top: of the clear liquid over the cloud, none; of the cloud, its share. (Stage 485)
	// Of a rising set's, its cream first, then its cloud: what they hold a m^3 of the slice's liquid
	Carried out;
	if (!(x.cloud_m3 > 0.0) && x.rise.none() && !(x.off_m3 > 0.0)) {
		return out;
	}
	const Whole all = whole_of(x);
	const double every = solid_m3(all.state);
	if (!(every > 0.0) || !(all.liquid_m3 > 0.0)) {
		return out;
	}
	double sinking = 0.0, sinks = 0.0; // (its sinking solids a m^3 of the slice's liquid; all of them, m^3)
	std::vector<double> of_each; // (Stage 513: where its cloud is of several sizes, each solid's own)
	if (x.cloud_m3 > 0.0) {
		const Zones z = sized(x, set_of(x, false), all);
		sinks = z.solids;
		if (!z.parts.empty()) {
			const double from = slice_m3 > 0.0 ? z.bulk - std::min(slice_m3, z.bulk) : z.bulk * (1.0 - 1e-9);
			double in = 0.0;
			of_each.assign(all.state.amount.size(), 0.0);
			for (const Sized &p : z.parts) {
				const double m3 = z.between(p, from, z.bulk);
				of_each[p.species] += m3;
				in += m3;
			}
			sizes_at(z, all, from, z.bulk, 0.0, out.sizes);
			const double flows = std::max(z.bulk - from - in, 1e-3 * (z.bulk - from));
			sinking = in / flows;
			for (double &m3 : of_each) {
				m3 /= flows;
			}
		} else if (z.held > 0.0 && z.share < 1.0) {
			const double in = slice_m3 > 0.0 ? std::clamp((z.top - (z.bulk - slice_m3)) / slice_m3, 0.0, 1.0) : (z.top >= z.bulk ? 1.0 : 0.0);
			sinking = in * z.share / (1.0 - z.share);
		}
	}
	const bool apart = sinking > 0.0 && std::count_if(of_each.begin(), of_each.end(), [](double m3) { return m3 > 0.0; }) > 0;
	if (!(x.off_m3 > 0.0)) {
		out.share = std::min(sinking * all.liquid_m3 / every, 1.0);
		int kinds = 0;
		for (size_t s = all.state.amount.first(); s < all.state.amount.size() && apart; s = all.state.amount.after(s)) {
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
			kinds += all.state.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && def.molar_volume > 0.0 ? 1 : 0;
		}
		if (kinds > 1) { // (Stage 513) each solid by what of it stands there
			const CellState &at = world().snapshot_cell(x.cell);
			const double liquid = layered(x) ? liquid_m3(at, kelvin(x.cell)) : all.liquid_m3;
			out.of.assign(at.amount.size(), 0.0);
			for (size_t s = at.amount.first(); s < at.amount.size(); s = at.amount.after(s)) {
				const double m3 = static_cast<double>(at.amount[s]) * MOL_PER_QUANTUM * table().species(SpeciesId{ static_cast<int32_t>(s) }).molar_volume;
				out.of[s] = of_each[s] > 0.0 && m3 > 0.0 ? of_each[s] * liquid / m3 : 0.0;
			}
			out.thick = sinking;
		}
		return out;
	}
	// (Stage 485) some rest off its floor: each solid by itself, what floats as its cream and its cloud hold it, a lump that
	// floats (whole, at its surface) as a cream of its own over them, what sinks as its cloud
	Set up;
	Whole region;
	const Zones r = zoned(x, all, true, up, region);
	const double packing = flocs::constants().packing, total = r.beyond + r.bulk > 0.0 ? r.beyond + r.bulk : all.liquid_m3 + every;
	const double depth = slice_m3 > 0.0 ? std::min(slice_m3, total) : 1e-9 * total; // (from its surface down)
	const CellState &at = world().snapshot_cell(x.cell); // (its surface's cell: what a drain takes from)
	const double liquid = layered(x) ? liquid_m3(at, kelvin(x.cell)) : all.liquid_m3;
	double rho = 0.0;
	const double density = liquid > 0.0 && chem::liquid_density(table(), at, layered(x) ? kelvin(x.cell) : all.kelvin, rho) ? rho : all.density;
	const auto volume = [&](size_t s) { return static_cast<double>(at.amount[s]) * MOL_PER_QUANTUM * table().species(SpeciesId{ static_cast<int32_t>(s) }).molar_volume; };
	std::vector<int> kind(at.amount.size(), 0); // (1: sinks; 2: rises; 3: a lump that floats)
	double lumps = 0.0, rises = 0.0;
	for (size_t s = at.amount.first(); s < at.amount.size(); s = at.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table().species(id);
		if (at.amount[s] <= 0 || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0)) {
			continue;
		}
		const bool floats = buoyant(static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume, density, true) > 0.0;
		kind[s] = lump(at, s) ? (floats ? 3 : 0) : floats ? 2 : 1;
		lumps += kind[s] == 3 ? volume(s) : 0.0;
		rises += kind[s] == 2 ? volume(s) : 0.0;
	}
	const auto over = [&](double from, double to) { return std::max(std::min(to, depth) - std::max(from, 0.0), 0.0); };
	const double floated = lumps / packing, whole = over(0.0, floated) * packing; // (m^3 of lumps in the slice)
	const double rising = r.solids > 0.0 ? over(floated + r.beyond, floated + r.beyond + r.bed) * r.bed_share + over(floated + r.beyond + r.bed, floated + r.beyond + r.top) * r.share : 0.0;
	const double flows = std::max(depth - whole - rising, 1e-3 * depth); // (the slice's liquid, m^3)
	out.of.assign(at.amount.size(), 0.0);
	for (size_t s = at.amount.first(); s < at.amount.size(); s = at.amount.after(s)) {
		const double share = kind[s] == 3 ? whole / flows * liquid / lumps : kind[s] == 2 ? rising / flows * liquid / rises : kind[s] == 1 && sinks > 0.0 ? sinking * liquid / sinks : 0.0;
		out.of[s] = std::max(share, 0.0);
	}
	out.thick = (whole + rising) / flows;
	return out;
}

// (Stage 316) what each stream that landed in a vessel's liquid in the step brought it: half its mass times the speed it
// landed at squared, which it gives up as its swirl does
auto Lab::Impl::follow_jets() -> void {
	for (Item &x : items) {
		if (x.kind != Kind::Vessel || x.cell.index < 0) {
			continue;
		}
		const double kg = sim->landed_kg(x.cell), speed = world().meta(x.cell).landing;
		if (kg > 0.0 && speed > 0.0) {
			x.jet_j += 0.5 * kg * speed * speed;
		}
	}
}

// (Stage 716, GAME_SPEC §11 What comes in) what landed in each vessel in the step, and from which: the first item, in the
// bench's order, that pours or drains into it. Read by the screen alone (its streak), changing nothing
auto Lab::Impl::follow_landings() -> void {
	for (Item &x : items) {
		if (x.kind != Kind::Vessel || x.cell.index < 0) {
			continue;
		}
		const double m3 = sim->landed_m3(x.cell);
		if (!(m3 > 0.0)) {
			continue;
		}
		const double kg = sim->landed_kg(x.cell), speed = world().meta(x.cell).landing, seconds = sim->step_seconds();
		x.landed_m3 += m3;
		x.landed_w = seconds > 0.0 ? 0.5 * kg * speed * speed / seconds : 0.0;
		x.landed_cm = seconds > 0.0 && speed > 0.0 ? 200.0 * std::sqrt(m3 / seconds / (speed * PI)) : 0.0;
		x.landed_m_s = speed;
		const int to = static_cast<int>(&x - items.data());
		for (const Item &from : items) {
			if (from.kind == Kind::Vessel && (from.pours_into == to || from.drains_to == to)) {
				x.landed_from = static_cast<int>(&from - items.data());
				// (Stage 1190) by what arrived: drops that left as drops, though its tap was shut as they fell
				x.landed_drops = from.landed_drops_m3 > 0.0 && !(from.landed_else_m3 > 0.0);
				break;
			}
		}
	}
}

// (Stage 716, GAME_SPEC §13.4) a drop's plume's numbers: the drop's volume its tip's, its weight in the liquid by the two
// liquids' densities (each at its own temperature), the liquid's kinematic viscosity, its depth at its axis
auto Lab::Impl::plume_numbers(const Item &x, ItemView &v) const -> void {
	v.landed_drops = v.landed_apart = false;
	if (!x.landed_drops || x.landed_from < 0 || static_cast<size_t>(x.landed_from) >= items.size() || x.cell.index < 0) {
		return;
	}
	const Item &from = items[static_cast<size_t>(x.landed_from)];
	const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
	const Fill held = g != nullptr ? fill(x) : Fill{};
	if (g == nullptr || !held.defined || !(held.condensed > 0.0) || from.cell.index < 0 || !(from.drop_m3 > 0.0)) {
		return;
	}
	const CellId leaves = lowest_cell(from);
	double held_rho = 0.0, drop_rho = 0.0;
	const CellState &b = world().snapshot_cell(x.cell);
	if (!chem::liquid_density(table(), b, kelvin(x.cell), held_rho) || !chem::liquid_density(table(), world().snapshot_cell(leaves), kelvin(leaves), drop_rho) || !(held_rho > 0.0)) {
		return;
	}
	v.landed_drops = true;
	v.landed_apart = chem::liquids_apart(table(), b, world().snapshot_cell(leaves));
	v.landed_drop_ml = from.drop_m3 * 1e6;
	v.landed_m_s = x.landed_m_s;
	v.landed_g = chem::STANDARD_GRAVITY * (drop_rho - held_rho) / held_rho;
	v.landed_nu = chem::cell_liquid_viscosity(table(), b, kelvin(x.cell)) / held_rho;
	v.liquid_cm = std::max(shape_of(g).level(held.condensed * 1e6) - g->floor, 0.0);
}

auto Lab::Impl::blend_times(const Item &x, double &stirred, double &landing) const -> void {
	stirred = landing = 0.0;
	const glass::Vessel *g = x.cell.index >= 0 ? glass::find(x.glassware, x.nominal_ml) : nullptr;
	const Fill held = g != nullptr ? fill(x) : Fill{};
	double density = 0.0;
	if (g == nullptr || !held.defined || !(held.condensed > 0.0) || !chem::liquid_density(table(), world().snapshot_cell(x.cell), kelvin(x.cell), density)) {
		return;
	}
	// (its width at its liquid's middle, as the kernel's column's: Stage 697)
	const double level = std::max(shape_of(g).level(held.condensed * 1e6), g->floor);
	const double width_m = 2.0 * g->radius_inside(0.5 * (g->floor + level)) / 100.0;
	const CellMeta &top = world().meta(x.cell);
	if (top.stirring > 0.0) {
		stirred = chem::blend_seconds(top.stirring, top.stirrer, width_m, density);
	}
	if (x.landed_w > 0.0 && x.landed_cm > 0.0) {
		landing = chem::blend_seconds(x.landed_w, x.landed_cm / 100.0, width_m, density);
	}
}

auto Lab::Impl::shut(const Item &x) const -> bool {
	if (x.screwed) {
		return true;
	}
	const Item *on = x.holds >= 0 ? &items[static_cast<size_t>(x.holds)] : nullptr;
	return on != nullptr && on->kind == Kind::Stopper && !(on->lid_mm > 0.0) && !(on->bore_mm > 0.0);
}

auto Lab::Impl::set_stirring() -> void {
	const double keeps = chem::portable::exp(-sim->step_seconds() / SWIRL_SECONDS); // (Stage 115: over the step's own length)
	for (Item &x : items) {
		if (x.kind != Kind::Vessel) {
			continue;
		}
		const bool working = x.stirs.index >= 0 && world().edges()[static_cast<size_t>(x.stirs.index)].power != 0.0;
		double gives = 0.0; // W: what the turning dissipates (and a stream landing in it)
		// (Stage 560, GAME_SPEC §13 Shaken by hand) a hand's shake, its work along the stirrer's edge: over once it is opened or
		// taken to pour; (Stage 605) or leaves the bench (a centrifuge's bucket, the cabinet: no hand shakes it there)
		if (x.shaken > 0.0 && (x.retired || x.pours_into >= 0 || !shut(x) || x.place == Place::Cabinet || x.place == Place::Outbox || x.place == Place::Trash || x.place == Place::Held)) {
			x.shaken = 0.0;
		}
		double shakes = 0.0; // W
		if (x.stirred || working || x.swirl > 0.0 || x.shaken > 0.0) {
			const bool turning = x.stirred && liquid_m3(x) > 0.0;
			shakes = x.shaken > 0.0 && liquid_m3(x) > 0.0 ? x.shaken * liquid_g(x) * 1e-3 : 0.0;
			double works = (turning ? STIR_WATTS : 0.0) + shakes; // (Stage 1464: as the room to its brim allows, below)
			const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
			const Fill held = fill(x);
			const double condensed = held.defined ? held.condensed * 1e6 : 0.0;
			const double solid = solid_m3(x) * 1e6, liquid = liquid_m3(x) * 1e6;
			if (!(liquid > 0.0)) {
				x.swirl = 0.0;
				world().set_stirring(x.cell, 0.0);
			} else if (turning || x.swirl > 0.0 || shakes > 0.0 || world().meta(x.cell).stirring > 0.0) { // (the last: a shake just over)
				// what the liquid can hold: worked out when it holds something else (within a part in a thousand), and when
				// it is tilted (a signature of the three: each part in two hundred of its volume, each fiftieth of its solids,
				// each thousandth of a radian is another)
				const double holds = 1.0 + std::floor(200.0 * chem::portable::log(std::max(condensed, 1e-9))) + 1e4 * std::floor(50.0 * chem::portable::log(std::max(solid, 1e-9))) + 1e9 * std::floor(1000.0 * turn_of(x));
				if (holds != x.swirl_for) {
					x.swirl_for = holds;
					const double mass = liquid_g(x);
					if (g != nullptr) {
						x.swirl_most = contents::swirl(*g, turn_of(x), std::max(condensed - solid, 0.0), 0.0, mass, 0.0).most;
					} else {
						const double depth = chem::portable::cbrt(condensed); // a vessel made to no shape: as deep as it is wide
						x.swirl_most = mass * 1e-3 * GRAVITY * depth * 1e-2 / 3.0;
					}
					brim_of(x); // (Stage 1464)
				}
				works = (turning ? STIR_WATTS * x.brim_power : 0.0) + shakes;
				// (Stage 213) the swirl goes toward what the turning holds it at exponentially over the step: what the step
				// dissipates is its mean over the step, not its end's (a cup's ice melted by a stirrer spinning up took the
				// end's pace for the whole of a long step, and led short steps' by a quarter)
				const double toward = turning ? STIR_WATTS * SWIRL_SECONDS : 0.0, span = sim->step_seconds() / SWIRL_SECONDS;
				const double mean = std::min(toward + (x.swirl - toward) * (span > 0.0 ? (1.0 - keeps) / span : 1.0), x.swirl_most);
				x.swirl = std::min(x.swirl * keeps + toward * (1.0 - keeps), x.swirl_most);
				if (x.swirl < 1e-9) {
					x.swirl = 0.0;
				}
				// what the turning dissipates, which mixes a layered column as far as it pays (§6, Stage 49), its
				// suspension's solids too (Stage 316: what lifts them)
				world().set_stirring(x.cell, (x.swirl > 0.0 ? x.brim_power * mean / SWIRL_SECONDS : 0.0) + shakes);
				// (Stage 697, GAME_SPEC §6 Blending) what turns it: its stir bar, no longer than its share of the floor's width
				// (data/glassware.json, stir_bar); shaken alone, the vessel whole (0: the column's own width)
				const double floor_cm = g != nullptr ? 2.0 * g->radius_inside(g->floor + 0.1) : 0.0;
				const double bar_cm = floor_cm > 0.0 ? std::min(glass::stir_bar_cm(), glass::stir_bar_most_of_width() * floor_cm) : glass::stir_bar_cm();
				world().set_stirrer(x.cell, x.swirl > 0.0 ? bar_cm / 100.0 : 0.0);
				gives = x.brim_power * x.swirl / SWIRL_SECONDS + shakes;
			}
			if (x.stirs.index >= 0 && works != world().edges()[static_cast<size_t>(x.stirs.index)].power) {
				world().set_power(x.stirs, works);
			}
		}
		// (Stage 316) and what a stream that landed in it left turning, given up as the swirl is (its flocs' shear)
		if (x.jet_j > 0.0) {
			gives += x.jet_j * (1.0 - keeps) / sim->step_seconds();
			x.jet_j = x.jet_j * keeps > 1e-12 ? x.jet_j * keeps : 0.0;
		}
		// (Stage 316) its zones: settled where it holds a solid in a liquid; in a clear liquid, none lies; dry or empty, what
		// it holds lies (most vessels, most steps: nothing to do)
		if (x.cell.index < 0) {
			continue;
		}
		bool solid = false, liquid = false;
		holds(x, solid, liquid);
		const bool set_out = x.lying_m3 < 0.0; // (as a bench sets them out, or dry: all of it lies)
		double held_m3 = 0.0; // (Stage 485: of its sinking solids)
		if (solid && liquid) {
			held_m3 = settle(x, gives, keeps);
		} else if (liquid ? x.lying_m3 != 0.0 || x.cloud_m3 > 0.0 || x.floc_m > 0.0 : x.lying_m3 >= 0.0 || x.cloud_m3 > 0.0) {
			x.lying_m3 = liquid ? 0.0 : -1.0;
			x.cloud_m3 = x.bed_share = x.suspended = 0.0;
			x.floc_m = liquid ? 0.0 : x.floc_m; // (dried, its grains are as they were)
		}
		if (!(solid && liquid) && !x.rise.none()) {
			x.rise = Item::Rise{}; // (Stage 485: nothing rises in it)
		}
		follow_strata(x, solid, liquid && !set_out, held_m3);
		// (Stage 830, D2) turning no more and holding nothing up, what its swirl was last worked out for is forgotten: a save
		// tells of neither (state_tables.cpp), and a lab loaded from it is to go on as this one. (Stage 890) Not while a hand
		// shakes it: the save tells of it then, and forgotten every step it was worked out again every step, its brim with it
		// (Stage 1464: separating_funnel's shake 1.43 times its instructions)
		if (!(x.swirl > 0.0) && !(x.suspended > 0.0) && !(x.shaken > 0.0)) {
			x.swirl_for = std::numeric_limits<double>::quiet_NaN();
			x.swirl_most = x.swirl_lifts = x.settles = 0.0;
		}
	}
}

// (Stage 476) a stratum's solids: a mix of species by volume
namespace {
using Solids = std::vector<Item::Stratum::Solid>;
double volume_of(const Solids &mix) {
	double m3 = 0.0;
	for (const auto &s : mix) {
		m3 += s.m3;
	}
	return m3;
}
double amount_of(const Solids &mix, const std::string &species) {
	for (const auto &s : mix) {
		if (s.species == species) {
			return s.m3;
		}
	}
	return 0.0;
}
double grains_of(const Solids &mix, const std::string &species) {
	for (const auto &s : mix) {
		if (s.species == species) {
			return s.grains;
		}
	}
	return 0.0;
}
// (Stage 513: of a list that names a species more than once, its sizes apart)
double amount_of_all(const Solids &mix, const std::string &species) {
	double m3 = 0.0;
	for (const auto &s : mix) {
		m3 += s.species == species ? s.m3 : 0.0;
	}
	return m3;
}
double grains_of_all(const Solids &mix, const std::string &species) {
	double grains = 0.0;
	for (const auto &s : mix) {
		grains += s.species == species ? s.grains : 0.0;
	}
	return grains;
}
void put_in(Solids &mix, const std::string &species, double m3, double grains) {
	for (auto &s : mix) {
		if (s.species == species) {
			s.m3 += m3;
			s.grains += grains;
			return;
		}
	}
	mix.push_back({ species, m3, grains });
}
void add_to(Solids &mix, const Solids &more, double share = 1.0) {
	for (const auto &s : more) {
		put_in(mix, s.species, share * s.m3, share * s.grains);
	}
}
void scale(Solids &mix, double by) {
	for (auto &s : mix) {
		s.m3 *= by;
		s.grains *= by;
	}
}
// (Stage 500) two volumes of solids, each at its share of its bulk, laid as one: their bulks added
double share_of(double a_m3, double a, double b_m3, double b) {
	const double bulk = a_m3 / a + b_m3 / b;
	return bulk > 0.0 ? (a_m3 + b_m3) / bulk : a;
}
// (Stage 482) two mixes of the same solids are one stratum while each solid's share of them is within this of the other's
constexpr double ALIKE_SHARE = 0.25;
// the same solids (two deposits of one precipitate are one stratum; of two, two; Stage 482: of the same two in shares
// apart, as a graded settling lays them, two)
bool alike(const Solids &a, const Solids &b) {
	const double va = volume_of(a), vb = volume_of(b);
	for (const auto &s : a) {
		if (s.m3 > 0.0 && !(amount_of(b, s.species) > 0.0)) {
			return false;
		}
		// (Stage 500: and of grains alike: a precipitate rained on coarse grains of the same solid is another; a solid too
		// little of either mix to part them by its share parts them by no grains)
		if ((s.m3 > ALIKE_SHARE * va || amount_of(b, s.species) > ALIKE_SHARE * vb) && grains_apart(grain_size(s.m3, s.grains), grain_size(amount_of(b, s.species), grains_of(b, s.species)))) {
			return false;
		}
	}
	for (const auto &s : b) {
		if (s.m3 > 0.0 && !(amount_of(a, s.species) > 0.0)) {
			return false;
		}
	}
	if (a.size() > 1 && va > 0.0 && vb > 0.0) {
		for (const auto &s : a) {
			if (std::abs(s.m3 / va - amount_of(b, s.species) / vb) > ALIKE_SHARE) {
				return false;
			}
		}
	}
	return true;
}
// (Stage 482, GAME_SPEC §11 Graded settling) `gain` of what is held up, `up` (each solid's volume), as it settles: each
// solid by its flux, its volume held up times its own fall; one that runs out leaves the rest to the others, and what
// falls by none comes last, in proportion to what is held up. A solid's fall: by its species' index in `fall`
Solids graded(const Solids &up, double gain, const std::function<double(const std::string &)> &fall) {
	Solids out;
	std::vector<double> fell(up.size(), 0.0);
	for (size_t k = 0; k < up.size(); ++k) {
		fell[k] = std::max(fall(up[k].species), 0.0);
	}
	std::vector<double> want(up.size(), 0.0);
	std::vector<bool> done(up.size(), false);
	double left = gain;
	for (size_t round = 0; round <= up.size() && left > 0.0; ++round) {
		double flux = 0.0;
		bool any = false;
		for (size_t k = 0; k < up.size(); ++k) {
			if (!done[k] && fell[k] > 0.0) {
				flux += up[k].m3 * fell[k];
				any = true;
			}
		}
		if (!any) {
			for (size_t k = 0; k < up.size(); ++k) {
				flux += done[k] ? 0.0 : up[k].m3;
			}
		}
		if (!(flux > 0.0)) {
			break;
		}
		double next = 0.0;
		for (size_t k = 0; k < up.size(); ++k) {
			if (done[k]) {
				continue;
			}
			const double weight = up[k].m3 * (any ? fell[k] : 1.0);
			const double share = left * weight / flux, room = up[k].m3 - want[k];
			if (share >= room) {
				want[k] = up[k].m3;
				done[k] = true;
				next += share - room;
			} else {
				want[k] += share;
			}
		}
		left = next;
	}
	for (size_t k = 0; k < up.size(); ++k) {
		if (want[k] > 0.0) {
			out.push_back({ up[k].species, want[k], up[k].m3 > 0.0 ? up[k].grains * want[k] / up[k].m3 : 0.0 });
		}
	}
	return out;
}
} // namespace

auto Lab::Impl::falls_of(const Item &x, const Whole &all) const -> std::vector<double> {
	// (Stage 482, graded) each sinking solid's own fall in its liquid: its grains' that do not stick, its flocs' that do
	// (a floc no wider than its grain: the grain's); a lump lies whole, at once (the fastest of all)
	const CellState &state = all.state;
	std::vector<double> out(state.amount.size(), 0.0);
	if (!(all.liquid_m3 > 0.0)) {
		return out;
	}
	const double viscosity = chem::cell_liquid_viscosity(table(), state, all.kelvin);
	const Zones z = zones_of(x, all);
	const flocs::Suspension sus = suspension(x, 0.0, z.share < 1.0 ? z.share / (1.0 - z.share) : 1e300, all);
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table().species(id);
		if (state.amount[s] <= 0 || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0)) {
			continue;
		}
		const double heavier = static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume - all.density;
		if (!(heavier > 0.0)) {
			continue;
		}
		if (lump(state, s)) {
			out[s] = 1e300;
			continue;
		}
		const auto falls = [&](double grain) {
			const double sticks = flocs::sticks(def.id, grain), alone = flocs::fall_m_s(heavier, grain, all.density, viscosity);
			const double clumped = x.floc_m > grain && x.grain_m > 0.0 ? flocs::floc_fall_m_s(x.floc_m, sus) : alone;
			return (1.0 - sticks) * alone + sticks * clumped;
		};
		// (Stage 500: what is held up's own grains, and what was tipped in's)
		const Held up = held_of(x, state, s);
		const double own = falls(up.size_m);
		out[s] = up.tipped_m3 > 0.0 ? (up.m3 * own + up.tipped_m3 * falls(up.tipped_size_m)) / (up.m3 + up.tipped_m3) : own;
	}
	return out;
}

auto Lab::Impl::mix_of(const std::vector<Item::Stratum::Solid> &solids, const Whole &all) const -> Mix {
	// (Stage 500) as solids_are's, of these: a lump is a whole grain, set among the rest
	Mix m;
	double fine = 0.0;
	for (const Item::Stratum::Solid &in : solids) {
		const SpeciesId id = table().find(in.species);
		if (id.index < 0 || !(in.m3 > 0.0)) {
			continue;
		}
		const SpeciesDef &def = table().species(id);
		const size_t s = static_cast<size_t>(id.index);
		if (!(def.molar_volume > 0.0) || s >= all.state.amount.size() || all.state.amount[s] <= 0) {
			continue;
		}
		const double heavier = std::max(static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume - all.density, 0.0);
		const double grain = in.grains > 0.0 ? grain_size(in.m3, in.grains) : particle_diameter(table(), all.state, id), sticks = lump(all.state, s) ? 0.0 : flocs::sticks(def.id, grain);
		m.m3 += in.m3;
		m.size_m += in.m3 * grain;
		m.excess += in.m3 * heavier;
		m.grain_m += in.m3 * sticks * grain;
		m.grain_excess += in.m3 * sticks * heavier;
		fine += in.m3 * sticks;
	}
	m.grain_m = fine > 0.0 ? m.grain_m / fine : 0.0;
	m.grain_excess = fine > 0.0 ? m.grain_excess / fine : 0.0;
	if (m.m3 > 0.0) {
		m.fine = fine / m.m3;
		m.excess /= m.m3;
		m.size_m /= m.m3;
	}
	return m;
}

auto Lab::Impl::pack_strata(Item &x, const Whole &all) -> void {
	// (Stage 500, GAME_SPEC §11 Each deposit its own packing) a sludge's strata that lie on one another, with no packed one
	// between them, are one sludge: what any of them gives up leaves through those over it, so each drains by its own
	// grains' mesh (Stage 316's law) over the height of them all, and one sludge kept as two strata packs as it would as
	// one. They are pressed by their own weight in the liquid and that of what lies packed on them (a sludge over them is
	// held by its own liquid): under a load the liquid's way out is steeper by (its load and theirs) over their networks'
	// own weight, so their time runs as much faster. Coarse grains lie whole among their flocs. The bed's share is its
	// strata's, by their bulk
	const double packing = flocs::constants().packing;
	// (Stage 485) over its column's section at half its bed's height (a conical tube narrows to its tip)
	const chem::CellMeta &column = world().meta(x.cell);
	double lies = 0.0;
	for (const Item::Stratum &d : x.strata) {
		lies += d.m3 / d.share;
	}
	const double section = column.column_area > 0.0 ? chem::column_area(column, chem::column_height(column, 0.5 * lies)) : 0.0;
	const double area = section > 0.0 ? section : column.column_area > 0.0 ? column.column_area : chem::portable::pow(all.liquid_m3 + solid_m3(all.state), 2.0 / 3.0);
	const size_t n = x.strata.size();
	std::vector<Mix> mixes(n);
	for (size_t k = 0; k < n; ++k) {
		Item::Stratum &d = x.strata[k];
		mixes[k] = mix_of(d.solids, all);
		if (d.share < packing && all.liquid_m3 > 0.0 && (!(mixes[k].fine * mixes[k].m3 > 0.0) || !(mixes[k].grain_excess > 0.0) || !(area > 0.0))) {
			d.share = packing; // (whole grains alone: a heap)
		}
	}
	// a stratum's network's bulk over all its solids' volume: its coarse grains' own is not its
	const auto gaps_of = [&](size_t k) { return 1.0 / x.strata[k].share - (1.0 - mixes[k].fine); };
	flocs::Suspension sus;
	sus.liquid_kg_m3 = all.density;
	sus.kelvin = all.kelvin;
	sus.field = x.bed_field;
	bool flows = false; // (whether its liquid's viscosity is read yet)
	double load = 0.0; // (kg/m^3 times m^3: what lies packed over them, in the liquid)
	for (size_t top = n; top > 0 && all.liquid_m3 > 0.0;) {
		if (!(x.strata[top - 1].share < packing)) {
			load += mixes[top - 1].excess * mixes[top - 1].m3;
			--top;
			continue;
		}
		size_t low = top; // (the sludge: strata low to top - 1)
		double weight = 0.0, network = 0.0, height = 0.0;
		while (low > 0 && x.strata[low - 1].share < packing) {
			--low;
			weight += mixes[low].excess * mixes[low].m3;
			network += mixes[low].grain_excess * mixes[low].fine * mixes[low].m3;
			height += gaps_of(low) * mixes[low].m3 / area;
		}
		if (!flows) {
			sus.viscosity = chem::cell_liquid_viscosity(table(), all.state, all.kelvin);
			flows = true;
		}
		const double seconds = sim->step_seconds() * (load + weight) / network;
		for (size_t k = low; k < top; ++k) {
			Item::Stratum &d = x.strata[k];
			const Mix &mix = mixes[k];
			sus.grain_m = mix.grain_m;
			sus.grain_excess_kg_m3 = mix.grain_excess;
			const double gaps = gaps_of(k), was = gaps > mix.fine ? mix.fine / gaps : 1.0;
			const double after = flocs::packed_share(std::min(was, packing), seconds, was * height, sus);
			d.share = after > was ? std::min(1.0 / ((1.0 - mix.fine) + mix.fine / after), packing) : d.share;
			if (after >= packing) {
				d.share = packing; // (packed as a heap)
			}
		}
		load += weight;
		top = low;
	}
	double m3 = 0.0, bulk = 0.0;
	for (const Item::Stratum &d : x.strata) {
		m3 += d.m3;
		bulk += d.m3 / d.share;
	}
	if (bulk > 0.0) {
		x.bed_share = std::min(m3 / bulk, packing);
	}
}

auto Lab::Impl::block(const Item &x) -> bool {
	return x.grown > 1.0 - flocs::constants().porosity;
}

double ItemView::heaps() const {
	const double packing = flocs::constants().packing, most = 1.0 - flocs::constants().porosity;
	return std::clamp((most - bed_share) / (most - packing), 0.0, 1.0);
}

auto Lab::Impl::came_out_m3(CellId cell) const -> double {
	const StepFlows &flows = sim->flows();
	if (cell.index < 0 || static_cast<size_t>(cell.index) >= flows.extent.size()) {
		return 0.0;
	}
	double m3 = 0.0;
	const SparseCounts &ran = flows.extent[static_cast<size_t>(cell.index)];
	for (size_t r = ran.first(); r < ran.size(); r = ran.after(r)) {
		const std::vector<Reaction> &rated = sim->rated(), &equilibria = sim->equilibria();
		if (ran[r] == 0 || r >= rated.size() + equilibria.size()) {
			continue;
		}
		double solid = 0.0; // m^3 a quantum of its extent
		bool wet = false;
		for (const Term &t : (r < rated.size() ? rated[r] : equilibria[r - rated.size()]).terms()) {
			const SpeciesDef &def = table().species(t.species);
			solid += def.phase == Phase::Solid && !def.wall ? static_cast<double>(t.nu) * MOL_PER_QUANTUM * def.molar_volume : 0.0;
			wet = wet || def.phase == Phase::Aqueous || def.phase == Phase::Liquid;
		}
		m3 += wet ? solid * static_cast<double>(ran[r]) : 0.0;
	}
	return m3;
}

// (Stage 661, GAME_SPEC §11 What grows in a bed's pores) A block is frozen to its glass where it grew. Heat comes in
// through the glass, so that is where it melts first; once a film of its liquid one molecule thick lies over all it
// touches, it is frozen to nothing and is one free piece: it floats where its liquid bears it (floored_of). That film's
// volume: the glass it touches (its floor and its wall up to its top) times its liquid's molecule, the cube root of its
// molar volume over Avogadro's number. What melts is what the step's reactions took out of it into a liquid (a negative
// `came`), summed while it is held, so short steps let it go as long ones do. Held again once no liquid is beside it.
auto Lab::Impl::lets_go(Item &x, double came, double solids) const -> void {
	constexpr double AVOGADRO = 6.02214076e23; // 1/mol (SI, exact since 2019)
	const double wet = liquid_m3(x);
	if (!block(x) || !(wet > 0.0)) {
		x.let_go = false;
		x.melted_m3 = 0.0;
		return;
	}
	if (x.let_go || !(came < 0.0)) {
		return;
	}
	x.melted_m3 += -came;
	// its liquid's mean molar volume, m^3/mol
	const CellState &state = layered(x) ? whole(x) : world().snapshot_cell(x.cell);
	double mol = 0.0, m3 = 0.0;
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (state.amount[s] > 0 && def.phase == Phase::Liquid && !def.wall && def.molar_volume > 0.0) {
			mol += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM;
			m3 += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
		}
	}
	const double molecule = mol > 0.0 ? chem::portable::cbrt(m3 / mol / AVOGADRO) : 0.0;
	// the glass it touches, m^2: its floor and its wall up to its top (a frustum's side between the two radii)
	double touches = 0.0;
	if (const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml); g != nullptr && x.grown > 0.0) {
		const double bulk_cm3 = solids / x.grown * 1e6, from = g->floor + 1e-6, top = std::max(g->level(bulk_cm3), from);
		const double r0 = g->radius_inside(from), r1 = g->radius_inside(top);
		touches = (PI * r0 * r0 + PI * (r0 + r1) * std::sqrt((top - from) * (top - from) + (r1 - r0) * (r1 - r0))) * 1e-4;
	}
	if (x.melted_m3 > touches * molecule) {
		x.let_go = true;
		x.melted_m3 = 0.0;
	}
}

// (Stage 1413, GAME_SPEC §6 A settling suspension, §18 SM1) What came out of its liquid in the step was born through
// it, not in its cloud: a cloud let go is that much younger, its top that share of the way to its level, as Stage 513's
// clock is made younger for a cloud of several sizes. The user's nickel salt boiled down: its crystals, born through the
// liquid, were packed into the last sliver of the cloud before them, which lay down with them at once, and the bottle's
// haze went for a frame
auto Lab::Impl::born_through(Item &x, double came) const -> void {
	if (!(came > 0.0) || !(x.cloud_m3 > 0.0) || x.lying_m3 < 0.0 || x.falling.began_m3 > 0.0) {
		return; // (no cloud: what is born is one through the whole liquid, zones_of; of several sizes: their clock)
	}
	const Whole all = whole_of(x);
	const Zones z = zones_of(set_of(x, false), all);
	const double every = solid_m3(all.state);
	if (!(z.held > 0.0) || !(every > 0.0) || !(z.top < z.bulk)) {
		return;
	}
	const double born = std::min(came * z.solids / every, z.held), old = (z.held - born) / z.held;
	x.cloud_m3 = old * z.top + (1.0 - old) * z.bulk;
}

auto Lab::Impl::follow_grown() -> void {
	const double packing = flocs::constants().packing;
	for (Item &x : items) {
		if (x.kind != Kind::Vessel || x.cell.index < 0) {
			continue;
		}
		double came = came_out_m3(x.cell);
		if (layered(x)) {
			for (const std::vector<CellId> &chain : chains_of(x)) {
				for (const CellId c : chain) {
					came += came_out_m3(c);
				}
			}
		}
		if (!(came > 0.0) && !(x.grown > 0.0)) {
			continue;
		}
		const double solids = solid_m3(x);
		if (!(solids > 0.0)) {
			x.grown = x.grown_m3 = 0.0;
			x.let_go = false;
			x.melted_m3 = 0.0;
			continue;
		}
		lets_go(x, came, solids);
		born_through(x, came);
		// what was there before: as it lay, and what has arrived since a heap
		const double grew = std::clamp(came, 0.0, solids), was = solids - grew;
		const double bulk = x.grown > 0.0 ? std::min(was, x.grown_m3) / x.grown + std::max(was - x.grown_m3, 0.0) / packing : was / packing;
		// what came out of its liquid: a heap as well while the bed has liquid over it, and no higher than its surface
		const Fill stands = fill(x);
		const double highest = std::max(bulk, stands.defined ? stands.condensed : 0.0);
		const double lies = bulk + grew / packing;
		if (!(x.grown > 0.0) && !(lies > highest)) {
			continue; // (a heap still, its liquid over it)
		}
		const double share = std::min(solids / std::min(lies, highest), 1.0);
		x.grown = share > packing * (1.0 + 1e-12) ? share : 0.0; // (however little a step adds, it is kept: short steps as long ones)
		x.grown_m3 = x.grown > 0.0 ? solids : 0.0;
	}
}

auto Lab::Impl::runs_first(const Item &x) const -> std::vector<int64_t> {
	// (Stage 482) its top stratum's solids, each in quanta, where its strata are of more than one solid (by species id)
	if (x.strata.empty()) {
		return {};
	}
	Solids every;
	for (const Item::Stratum &d : x.strata) {
		add_to(every, d.solids);
	}
	if (every.size() < 2) {
		return {};
	}
	std::vector<int64_t> out;
	for (const auto &s : x.strata.back().solids) {
		const SpeciesId id = table().find(s.species);
		if (id.index < 0 || !(s.m3 > 0.0)) {
			continue;
		}
		const double per = MOL_PER_QUANTUM * table().species(id).molar_volume;
		if (!(per > 0.0)) {
			continue;
		}
		if (out.size() <= static_cast<size_t>(id.index)) {
			out.resize(static_cast<size_t>(id.index) + 1, 0);
		}
		out[static_cast<size_t>(id.index)] = std::max<int64_t>(static_cast<int64_t>(s.m3 / per + 0.5), 1);
	}
	return out;
}

auto Lab::Impl::floored_of(const Item &x) const -> Floored {
	// (Stage 485) by its column's cells from its surface down, as band_of walks them: a solid floats where its own layer's
	// liquid is denser than it, lies on an interface where a liquid under it is, and else is the floor's
	std::vector<CellId> cells;
	const std::vector<std::vector<CellId>> chains = layered(x) ? chains_of(x) : std::vector<std::vector<CellId>>{};
	const bool one = chains.size() == 1;
	if (one) {
		cells.push_back(x.cell);
		cells.insert(cells.end(), chains[0].begin(), chains[0].end());
	}
	const CellState all = one ? CellState{} : layered(x) ? whole(x) : world().snapshot_cell(x.cell); // (split side by side: its whole)
	const size_t n = one ? cells.size() : 1;
	const auto state_of = [&](size_t k) -> const CellState & { return one ? world().snapshot_cell(cells[k]) : all; };
	std::vector<double> rho(n, 0.0); // (0: no liquid)
	for (size_t k = 0; k < n; ++k) {
		const double kel = one ? kelvin(cells[k]) : kelvin(x);
		double d = 0.0;
		rho[k] = liquid_m3(state_of(k), kel) > 0.0 && chem::liquid_density(table(), state_of(k), kel, d) ? d : 0.0;
	}
	Floored out;
	out.m3.assign(state_of(0).amount.size(), 0.0);
	// the first cell down whose liquid bears it: the top of those it rises through, or the first it sinks to (n: none)
	const auto borne = [&](double own, size_t k) {
		const auto floats = [&](size_t j) { return rho[j] > 0.0 && buoyant(own, rho[j], true) > 0.0; };
		size_t from = k;
		if (floats(k)) {
			while (from > 0 && floats(from - 1)) {
				--from;
			}
			return from;
		}
		while (from < n && !floats(from)) {
			++from;
		}
		return from;
	};
	const auto own_of = [&](size_t s) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		return static_cast<double>(table().molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-9 / def.molar_volume;
	};
	// (GAME_SPEC §11 What floats) a pile a liquid bears sinks into it until what it displaces weighs what it does, its pores
	// full to there: its solids' volume times (its density less what is over it) / (the liquid's less that), and (1 - packing)
	// / packing of liquid to each of those. With less liquid than that down to the floor, it stands on the floor
	out.aground.assign(n, false);
	const Graded graded = graded_of(x); // (Stage 508: a lump in a rotor's gradient by the gradient itself)
	const auto by_gradient = [&](size_t s) { return s < graded.at.size() && graded.lump[s]; };
	std::vector<double> needs(n, 0.0), deep(n + 1, 0.0);
	const double packing = x.grown > 0.0 ? x.grown : flocs::constants().packing; // (Stage 554)
	for (size_t k = 0; k < n; ++k) {
		const CellState &state = state_of(k);
		for (size_t s = state.amount.first(); s < state.amount.size() && s < out.m3.size(); s = state.amount.after(s)) {
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
			if (state.amount[s] <= 0 || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0) || by_gradient(s)) {
				continue;
			}
			const double own = own_of(s);
			if (const size_t from = borne(own, k); from < n) {
				const double over = from > 0 ? rho[from - 1] : 0.0;
				needs[from] += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume * std::clamp((own - over) / (rho[from] - over), 0.0, 1.0) * (1.0 - packing) / packing;
			}
		}
	}
	for (size_t k = n; k-- > 0;) {
		deep[k] = deep[k + 1] + draw::solution_m3(table(), state_of(k), one ? kelvin(cells[k]) : kelvin(x));
		out.aground[k] = needs[k] > deep[k] || (block(x) && !x.let_go); // (Stage 554: one piece from glass to glass is held where it froze; 661: until it lets go)
	}
	for (size_t k = 0; k < n; ++k) {
		const CellState &state = state_of(k);
		const double before = out.off_m3;
		for (size_t s = state.amount.first(); s < state.amount.size() && s < out.m3.size(); s = state.amount.after(s)) {
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
			if (state.amount[s] <= 0 || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0)) {
				continue;
			}
			const double own = own_of(s);
			const size_t from = borne(own, k);
			const bool floor = by_gradient(s) ? graded.at[s] == Graded::Floor : from >= n || out.aground[from];
			const double m3 = static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
			out.m3[s] += floor ? m3 : 0.0;
			out.off_m3 += floor ? 0.0 : m3;
			out.rising_m3 += !floor && rho[k] > 0.0 && buoyant(own, rho[k], true) > 0.0 ? m3 : 0.0;
		}
		if (one && out.off_m3 > before) {
			out.off.emplace_back(cells[k], out.off_m3 - before);
		}
	}
	return out;
}

auto Lab::Impl::slabs_of(const Item &x, ItemView &v) const -> void {
	const Floored off = floored_of(x);
	// (Stage 650) what is rising from its floor is drawn as far as it has risen; the rest with its floor's strata as they lay
	if (!(off.off_m3 > 0.0)) {
		return;
	}
	// (each solid's share of what is off its floor drawn there: all but what has yet to rise)
	double yet = 0.0;
	std::vector<double> risen;
	if (!(x.afloat.m3 > 0.0) || x.lift.running()) {
		const CellState every = layered(x) ? whole(x) : world().snapshot_cell(x.cell);
		risen.assign(every.amount.size(), 1.0);
		for (size_t s = every.amount.first(); s < every.amount.size(); s = every.amount.after(s)) {
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
			if (def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0)) {
				continue;
			}
			const double up = static_cast<double>(every.amount[s]) * MOL_PER_QUANTUM * def.molar_volume - (s < off.m3.size() ? off.m3[s] : 0.0);
			const double still = yet_to_rise(x, def.id, up);
			yet += still;
			risen[s] = up > 0.0 ? std::clamp(1.0 - still / up, 0.0, 1.0) : 1.0;
		}
	}
	const double drawn = std::max(off.off_m3 - yet, 0.0), rose = drawn / off.off_m3;
	if (!(drawn > 0.0)) {
		return;
	}
	v.off_ml = drawn * 1e6;
	if (!off.off.empty() && v.layers.size() > 1) { // (its layers are its surface's cell and each cell under it that holds anything)
		size_t layer = 0;
		const auto into = [&](CellId c) {
			for (const auto &[of, m3] : off.off) {
				v.layers[layer].off_ml += of.index == c.index ? rose * m3 * 1e6 : 0.0;
			}
			++layer;
		};
		into(x.cell);
		const std::vector<std::vector<CellId>> its = chains_of(x);
		for (const CellId c : its[0]) {
			if (layered_cell(c) && layer < v.layers.size()) {
				into(c);
			}
		}
	}
	// what lies of each set: a cream's share of what rises, a bed's of what sinks (a lump lies whole)
	const Whole all = whole_of(x);
	Set up;
	Whole region;
	const Zones rising = zoned(x, all, true, up, region), sinking = zones_of(x, all);
	const double creamed = rising.solids > 0.0 ? 1.0 - rising.held / rising.solids : 1.0, lies = sinking.solids > 0.0 ? 1.0 - sinking.held / sinking.solids : 1.0;
	v.rise_held = rising.held + sinking.held > 0.0 ? rising.held / (rising.held + sinking.held) : 0.0;
	// its column's cells from its floor up: each one's span of its contents, its liquid's density (0: none)
	std::vector<CellId> cells;
	const std::vector<std::vector<CellId>> chains = layered(x) ? chains_of(x) : std::vector<std::vector<CellId>>{};
	const bool one = chains.size() == 1;
	if (one) {
		cells.assign(chains[0].rbegin(), chains[0].rend());
		cells.push_back(x.cell);
	}
	const size_t n = one ? cells.size() : 1;
	const auto state_of = [&](size_t k) -> const CellState & { return one ? world().snapshot_cell(cells[k]) : all.state; };
	std::vector<double> foot(n + 1, 0.0), rho(n, 0.0);
	for (size_t k = 0; k < n; ++k) {
		const double kel = one ? kelvin(cells[k]) : all.kelvin;
		foot[k + 1] = foot[k] + draw::solution_m3(table(), state_of(k), kel) + solid_m3(state_of(k));
		double d = 0.0;
		rho[k] = liquid_m3(state_of(k), kel) > 0.0 && chem::liquid_density(table(), state_of(k), kel, d) ? d : 0.0;
	}
	struct Place {
		double mark = 0.0, bulk = 0.0; // (m^3)
		double m3 = 0.0, kg = 0.0, rho = 0.0; // (Stage 645) its solids' own volume and mass, its liquid's density
		bool hangs = false, surface = false;
		std::vector<std::pair<std::string, double>> solids;
	};
	std::vector<Place> places;
	const double packing = flocs::constants().packing;
	const Graded graded = graded_of(x);
	for (size_t k = 0; k < n; ++k) {
		const CellState &state = state_of(k);
		for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
			if (s < graded.at.size() && graded.lump[s]) {
				continue; // (below)
			}
			const SpeciesId id{ static_cast<int32_t>(s) };
			const SpeciesDef &def = table().species(id);
			if (state.amount[s] <= 0 || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0) || !(rho[k] > 0.0)) {
				continue;
			}
			const double own = static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume;
			const auto floats = [&](size_t j) { return rho[j] > 0.0 && buoyant(own, rho[j], true) > 0.0; };
			// where it comes to rest: up through what is denser than it, or down through what is lighter
			size_t at = k;
			const bool hangs = floats(k);
			while (hangs && at + 1 < n && floats(at + 1)) {
				++at;
			}
			while (!hangs && at > 0 && !floats(at - 1)) {
				--at;
			}
			if (!hangs && at == 0) {
				continue; // (its floor's)
			}
			if (const size_t bears = n - 1 - (hangs ? at : at - 1); bears < off.aground.size() && off.aground[bears]) {
				continue; // (too little liquid to bear it: it stands on the floor)
			}
			const bool whole = lump(state, s);
			const double m3 = static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume * (whole ? 1.0 : hangs ? creamed : lies) * (s < risen.size() ? risen[s] : 1.0);
			if (!(m3 > 0.0)) {
				continue;
			}
			const double mark = hangs ? foot[at + 1] : foot[at], bulk = m3 / (whole ? packing : hangs ? rising.bed_share : sinking.bed_share);
			auto there = std::find_if(places.begin(), places.end(), [&](const Place &q) { return q.hangs == hangs && std::abs(q.mark - mark) <= 1e-9 * foot[n]; });
			if (there == places.end()) {
				places.push_back(Place{ mark, 0.0, 0.0, 0.0, rho[at], hangs, hangs && at + 1 == n, {} });
				there = places.end() - 1;
			}
			there->bulk += bulk;
			there->m3 += m3;
			there->kg += m3 * own;
			const auto same = std::find_if(there->solids.begin(), there->solids.end(), [&](const auto &e) { return e.first == def.id; });
			if (same != there->solids.end()) {
				same->second += m3 * 1e6;
			} else {
				there->solids.emplace_back(std::string(def.id), m3 * 1e6);
			}
		}
	}
	for (const Place &q : places) {
		if (q.surface && q.rho > 0.0 && q.m3 > 0.0) {
			// (Stage 645) at its surface, about its waterline: its solids' share under it their weight over their volume of
			// its liquid's (Archimedes), the rest over it. At the depth that first bears it, its liquid fills the pores of its
			// part under just to there: its underside is on what lies under it, where it stood
			const double under = std::clamp(q.kg / (q.rho * q.m3), 0.0, 1.0), over = (1.0 - under) * q.m3, waterline = q.mark - over;
			const double from = waterline - under * q.bulk;
			if (from >= 0.0) {
				v.over_ml += over * 1e6;
				v.slabs.push_back(ItemView::Slab{ from * 1e6, (from + q.bulk) * 1e6, q.solids, x.afloat.rain ? 0.0 : x.afloat.u, x.afloat.rain ? 0.0 : x.afloat.slope });
				continue;
			}
			// (Stage 1752, SM1) what would reach under the floor stands on it, its liquid in its pores as high as it goes there: the
			// rest of it over that, as it was the moment it touched. What a liquid freezes on to from there (Item::grown) fills its
			// pores: what stands over its liquid goes evenly, to none as it comes to be a block, its packing then the block's
			const double loose_share = rising.bed_share, block_share = 1.0 - flocs::constants().porosity, touch_share = 1.0 / (under / loose_share + 1.0 - under);
			const double loose = loose_share / (1.0 - loose_share), liquid_m3 = foot[n] - q.m3; // (a solid's volume to its pores')
			const double left = x.grown > touch_share && block_share > touch_share ? std::max(1.0 - (x.grown - touch_share) / (block_share - touch_share), 0.0) : -1.0;
			const double stands_m3 = left >= 0.0 ? left * foot[n] * (touch_share - loose * (1.0 - touch_share)) : q.m3 - loose * liquid_m3;
			const double packed = liquid_m3 > 0.0 ? (q.m3 - stands_m3) / liquid_m3 : 0.0, share = packed > 0.0 ? packed / (1.0 + packed) : loose_share;
			const double bulk = q.m3 / share, fills = liquid_m3 / (1.0 - share); // (m^3: its own; its liquid's height in it)
			if (n == 1 && fills > 0.0 && fills < bulk) {
				v.over_ml += (bulk - fills) * share * 1e6;
				v.slabs.push_back(ItemView::Slab{ 0.0, bulk * 1e6, q.solids, x.afloat.rain ? 0.0 : x.afloat.u, x.afloat.rain ? 0.0 : x.afloat.slope });
				continue;
			}
		}
		v.slabs.push_back(ItemView::Slab{ (q.hangs ? std::max(q.mark - q.bulk, 0.0) : q.mark) * 1e6, (q.hangs ? q.mark : std::min(q.mark + q.bulk, foot[n])) * 1e6, q.solids });
	}
	// (Stage 508) a rotor's gradient: each lump about its band's middle, those at the surface one cream under it
	ItemView::Slab cream;
	double creamed_m3 = 0.0;
	for (size_t s = 0; s < graded.at.size(); ++s) {
		if (!graded.lump[s] || graded.at[s] == Graded::None || graded.at[s] == Graded::Floor) {
			continue;
		}
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		const double m3 = static_cast<double>(all.state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume, bulk = std::min(m3 / packing, graded.m3);
		if (graded.at[s] == Graded::Surface) {
			creamed_m3 += bulk;
			cream.solids.emplace_back(std::string(def.id), m3 * 1e6);
		} else {
			const double from = std::clamp(graded.centre_m3[s] - 0.5 * bulk, 0.0, graded.m3 - bulk);
			v.slabs.push_back(ItemView::Slab{ from * 1e6, (from + bulk) * 1e6, { { std::string(def.id), m3 * 1e6 } } });
		}
	}
	if (!cream.solids.empty()) {
		cream.from_ml = std::max(graded.m3 - creamed_m3, 0.0) * 1e6;
		cream.to_ml = graded.m3 * 1e6;
		v.slabs.push_back(cream);
	}
	std::sort(v.slabs.begin(), v.slabs.end(), [](const ItemView::Slab &a, const ItemView::Slab &b) { return a.from_ml < b.from_ml; });
}

auto Lab::Impl::rise_seconds(const Item &x, double *depth_m) const -> double {
	// (Stage 650, GAME_SPEC §11 What floats) its grains rise through its liquid's depth at their terminal speed (Ferguson
	// and Church's, Stokes's drag and Newton's together: flocs::fall_m_s, its own grains' diameter); the heap the mean of
	// their times by volume
	const Whole all = whole_of(x);
	if (!(all.liquid_m3 > 0.0) || !(all.density > 0.0)) {
		return 0.0;
	}
	const double viscosity = chem::cell_liquid_viscosity(table(), all.state, all.kelvin);
	// (Stage 661) a block let go of its glass rises as the one piece it is: a sphere of its bulk across, not its grains
	const double piece = x.let_go && block(x) && x.grown > 0.0 ? chem::portable::cbrt(6.0 / PI * solid_m3(all.state) / x.grown) : 0.0;
	double m3 = 0.0, slow = 0.0; // (m^3, and m^3 s/m)
	for (size_t s = all.state.amount.first(); s < all.state.amount.size(); s = all.state.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table().species(id);
		if (all.state.amount[s] <= 0 || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0)) {
			continue;
		}
		const double up = buoyant(static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume, all.density, true);
		const double v = up > 0.0 ? flocs::fall_m_s(up, piece > 0.0 ? piece : particle_diameter(table(), all.state, id), all.density, viscosity) : 0.0;
		if (v > 0.0) {
			const double own = static_cast<double>(all.state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
			m3 += own;
			slow += own / v;
		}
	}
	const chem::CellMeta &column = world().meta(x.cell);
	const double bulk = all.liquid_m3 + solid_m3(all.state);
	const glass::Vessel *shape = column.column_area > 0.0 ? nullptr : glass::find(x.glassware, x.nominal_ml);
	const double depth = column.column_area > 0.0 ? chem::column_height(column, bulk) : shape != nullptr ? shape->level(bulk * 1e6) * 1e-2 : 0.0;
	if (depth_m != nullptr) {
		*depth_m = depth;
	}
	return m3 > 0.0 && depth > 0.0 ? depth * slow / m3 : 0.0;
}

auto Lab::Impl::yet_to_rise(const Item &x, std::string_view species, double off_m3) const -> double {
	const auto held = [&](const std::vector<Item::Stratum> &strata) {
		double m3 = 0.0;
		for (const Item::Stratum &d : strata) {
			for (const Item::Stratum::Solid &in : d.solids) {
				m3 += in.species == species ? in.m3 : 0.0;
			}
		}
		return m3;
	};
	if (!(off_m3 > 0.0)) {
		return 0.0;
	}
	if (!(x.afloat.m3 > 0.0)) {
		return held(x.strata) > 0.0 ? off_m3 : 0.0; // (not yet followed off its floor: none of it risen)
	}
	return x.lift.running() && held(x.lift.strata) > 0.0 ? off_m3 * (1.0 - x.lift.rose()) : 0.0;
}

auto Lab::Impl::follow_strata(Item &x, bool solid, bool liquid, double held_m3) -> void {
	// (Stage 473, GAME_SPEC §11 A sediment as strata; Stage 476: each stratum its solids)
	if (!solid) {
		x.off_m3 = 0.0;
		x.lift = Item::Lift{};
		x.strata.clear();
		x.point_m3 = x.point_u = 0.0;
		x.tipped.clear();
		return;
	}
	// its solids, each species' volume; what lies of them all: their sum but what its liquid holds up (one share of all of
	// them, Stage 316's; a lump's too: what the picture draws as lying). (Stage 485) Its floor's: what floats or lies on
	// a denser liquid is no part of them, and the share held up is its sinking solids'
	const CellState state = layered(x) ? whole(x) : world().snapshot_cell(x.cell);
	const Floored floored = floored_of(x);
	Solids every;
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (state.amount[s] > 0 && def.phase == Phase::Solid && !def.wall) {
			// (Stage 500: with its grains, each share of them its volume's)
			const double m3 = static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume, grains = s < state.particles.size() ? static_cast<double>(state.particles[s]) : 0.0;
			if (!(floored.off_m3 > 0.0)) {
				every.push_back({ std::string(def.id), m3, grains });
			} else if (s < floored.m3.size() && floored.m3[s] > 0.0) {
				every.push_back({ std::string(def.id), floored.m3[s], grains * std::min(floored.m3[s] / m3, 1.0) });
			}
		}
	}
	const double sinks = volume_of(every) + floored.off_m3 - floored.rising_m3;
	// (Stage 650) a lift rises by the clock since it was last followed, no more of it between two pictures of the lab than
	// its share (Item::Lift); risen, its floor's strata as they lay let go. Back on its floor a moment
	// (its liquid at the depth that bears it) it goes on by the clock, and rises on from there if it comes off again
	// (Stage 693) a picture's share of a lift: its `share`, and no more than moves the heap it leaves or the heap it comes
	// to by SM1's reach at the bench's fit (contents::heap_passes): its solids' bulk as they lay, at the slope of the
	// deposit that held the most of them
	const auto allow_of = [&](const Item::Lift &lift) {
		double m3 = 0.0, most = 0.0, slope = 0.0;
		for (const Item::Stratum &d : lift.strata) {
			double in = 0.0;
			for (const Item::Stratum::Solid &s : d.solids) {
				in += s.m3;
			}
			m3 += in;
			if (in > most) {
				most = in;
				slope = d.rain ? 0.0 : d.slope;
			}
		}
		const double bulk = std::min(floored.off_m3 > 0.0 ? floored.off_m3 : m3, m3) * 1e6 / contents::PACKING;
		const double cm = SmoothMeasure{}.reach_px / glass::fit_px_per_cm(cols, rows);
		return std::min(lift.share, contents::heap_passes(bulk, slope, lift.rose(), cm));
	};
	const auto rises = [&] {
		const int64_t now = world().ticks();
		if (x.lift.stamp != stamp) {
			x.lift.stamp = stamp;
			x.lift.shown_s = 0.0;
			x.lift.allow = allow_of(x.lift);
		}
		const double since = static_cast<double>(std::max<int64_t>(now - x.lift.at, 0)) / chem::TICKS_PER_SECOND;
		const double by = std::clamp(since, 0.0, std::max(x.lift.allow * x.lift.rise_s - x.lift.shown_s, 0.0));
		x.lift.elapsed_s += by;
		x.lift.shown_s += by;
		x.lift.at = now;
		if (!x.lift.running()) {
			x.lift = Item::Lift{};
		}
	};
	if (!(floored.off_m3 > 0.0)) {
		x.afloat = Item::Stratum{};
		if (x.lift.rise_s > 0.0) {
			rises();
		}
	} else if (x.afloat.m3 > 0.0 && x.lift.rise_s > 0.0) {
		rises();
	} else if (!(x.afloat.m3 > 0.0)) {
		// (Stage 650) what of it lay on its floor rises from there: its floor's strata as they were, and its rise time (what
		// came to be off its floor, never on it, is where it floats at once)
		if (x.lift.rise_s > 0.0) {
			rises();
		} else {
			// (its share a picture: SM1's reach over the depth it rises through, as the bench's fit draws it)
			double depth = 0.0;
			const double rise = rise_seconds(x, &depth), px = depth * 100.0 * glass::fit_px_per_cm(cols, rows);
			x.lift = Item::Lift{ rise, 0.0, px > SmoothMeasure{}.reach_px ? SmoothMeasure{}.reach_px / px : 1.0, world().ticks(), x.strata, stamp, 0.0 };
			x.lift.allow = allow_of(x.lift);
		}
		const std::vector<Item::Stratum> &lay = x.lift.rise_s > 0.0 ? x.lift.strata : x.strata;
		// (Stage 645) it comes off its floor: the deposit that held the most of what floats now, as it lay
		const auto s_floats = [&](const std::string &id) {
			for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
				const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
				if (def.id == id) {
					return def.phase == Phase::Solid && state.amount[s] > 0 && !(s < floored.m3.size() && floored.m3[s] >= static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume * (1.0 - 1e-9));
				}
			}
			return false;
		};
		double most = 0.0;
		for (const Item::Stratum &d : lay) {
			double leaves = 0.0;
			for (const auto &in : d.solids) {
				leaves += s_floats(in.species) ? in.m3 : 0.0;
			}
			if (leaves > most) {
				most = leaves;
				x.afloat.u = d.u;
				x.afloat.slope = d.slope;
				x.afloat.rain = d.rain;
			}
		}
		x.afloat.m3 = floored.off_m3;
		if (!(most > 0.0) || !(x.lift.rise_s > 0.0)) {
			x.lift = Item::Lift{};
		}
	}
	x.off_m3 = floored.off_m3;
	const double held_up = !(floored.off_m3 > 0.0) ? std::clamp(x.suspended, 0.0, 1.0) : sinks > 0.0 ? std::clamp(held_m3 / sinks, 0.0, 1.0) : 0.0;
	if (every.empty()) {
		x.strata.clear();
		x.point_m3 = x.point_u = 0.0;
		x.tipped.clear();
		return;
	}
	const double lies = volume_of(every) * (1.0 - held_up);
	// (a stratum kept before Stage 476 has no solids: its share of them all)
	for (Item::Stratum &d : x.strata) {
		if (d.solids.empty() && d.m3 > 0.0 && volume_of(every) > 0.0) {
			add_to(d.solids, every, d.m3 / volume_of(every));
		}
		for (auto &s : d.solids) { // (Stage 500: one kept before its grains were counted: its solid's mean)
			const double all = s.grains > 0.0 ? 0.0 : amount_of(every, s.species);
			s.grains = all > 0.0 ? grains_of(every, s.species) * s.m3 / all : s.grains;
		}
	}
	// (Stage 500) its floor's solids of several kinds of grain; where some lie on a denser liquid in it (Stage 485: their one
	// front and bed their mean), they are read at their mean, as settle reads them
	CellState on_floor = state;
	for (size_t s = on_floor.amount.first(); s < on_floor.amount.size() && floored.off_m3 > 0.0; s = on_floor.amount.after(s)) {
		on_floor.amount[s] = s < floored.m3.size() && floored.m3[s] > 0.0 ? on_floor.amount[s] : 0;
	}
	const bool many = !(floored.off_m3 > floored.rising_m3 * (1.0 + 1e-9)) && several(x, on_floor);
	// (Stage 500) a stratum kept before its share was: the bed's
	const double bed = x.bed_share > 0.0 ? std::min(x.bed_share, flocs::constants().packing) : flocs::constants().packing;
	for (Item::Stratum &d : x.strata) {
		d.share = d.share > 0.0 ? d.share : bed;
	}
	// a solid of which the strata hold more than there is (dissolved, reacted) leaves the strata holding it, top down
	Solids held_now;
	for (const Item::Stratum &d : x.strata) {
		add_to(held_now, d.solids);
	}
	double lost_total = 0.0;
	std::vector<double> lost(x.strata.size(), 0.0);
	std::vector<std::vector<double>> was_m3(x.strata.size()); // (Stage 1426) each stratum's solids as they were
	for (size_t k = 0; k < x.strata.size(); ++k) {
		for (const auto &in : x.strata[k].solids) {
			was_m3[k].push_back(in.m3);
		}
	}
	for (const auto &s : held_now) {
		double loss = s.m3 - amount_of(every, s.species);
		if (loss <= 1e-12 * s.m3) {
			continue;
		}
		for (size_t k = x.strata.size(); k-- > 0 && loss > 0.0;) {
			for (auto &in : x.strata[k].solids) {
				if (in.species == s.species && in.m3 > 0.0) {
					const double taken = std::min(in.m3, loss);
					in.m3 -= taken;
					loss -= taken;
					lost[k] += taken;
					lost_total += taken;
				}
			}
		}
	}
	// (Stage 500) its grains: what dissolves shrinks them, their number kept; more than there are (poured off, or gone with
	// the last of them), taken from the strata that lost some, top down, then from any
	// (Stage 1426, GAME_SPEC §11 Each deposit its own packing) a stratum that lost some gives up no more of its grains than
	// went with it, its share of them as of its volume (all of them with the last of it); the rest from every stratum
	// alike, by its grains. Taken top down to a billionth of each, the few grains a step that came to lie over the
	// kernel's count cut every stratum above the deepest to a billionth of its grains a step: the user's nickel bottle,
	// its strata's grains 1e-300 and their size past a metre, then infinite
	for (const auto &s : held_now) {
		double over = s.grains - grains_of(every, s.species);
		for (size_t k = x.strata.size(); k-- > 0 && over > 0.0;) {
			for (size_t j = 0; j < x.strata[k].solids.size() && over > 0.0; ++j) {
				auto &in = x.strata[k].solids[j];
				const double was = j < was_m3[k].size() ? was_m3[k][j] : in.m3;
				if (in.species == s.species && lost[k] > 0.0 && was > in.m3) {
					const double taken = std::min(in.grains * (was > 0.0 ? 1.0 - in.m3 / was : 1.0), over);
					in.grains -= taken;
					over -= taken;
				}
			}
		}
		double all = 0.0;
		for (const Item::Stratum &d : x.strata) {
			all += grains_of(d.solids, s.species);
		}
		const double keeps = over > 0.0 && all > 0.0 ? std::max(1.0 - over / all, 0.0) : 1.0;
		for (Item::Stratum &d : x.strata) {
			for (auto &in : d.solids) {
				in.grains *= in.species == s.species ? keeps : 1.0;
			}
		}
	}
	double held = 0.0;
	for (const Item::Stratum &d : x.strata) {
		held += volume_of(d.solids);
	}
	// then what lies, as a whole: more than the strata hold, what arrived (of what is held up: its solids but the
	// strata's); less, what was lifted, from the top down
	Solids gains;
	double gain = 0.0;
	const double close = 1e-12 * std::max(lies, held);
	if (lies > held + close) {
		Solids up;
		for (const auto &s : every) {
			double in_strata = 0.0, in_grains = 0.0;
			for (const Item::Stratum &d : x.strata) {
				in_strata += amount_of(d.solids, s.species);
				in_grains += grains_of(d.solids, s.species);
			}
			if (s.m3 > in_strata) {
				// (Stage 500: its grains those the strata do not hold; none to count, its solid's mean)
				const double m3 = s.m3 - in_strata, left = s.grains - in_grains;
				up.push_back({ s.species, m3, left >= 1.0 ? left : s.grains * m3 / s.m3 });
			}
		}
		const double up_m3 = volume_of(up);
		gain = lies - held;
		// (Stage 513) of a cloud of several sizes, what landed is each its own: its solids and their grains, as many of them as
		// its strata do not hold yet
		double landed = 0.0;
		for (const auto &s : x.came_down) {
			landed += s.m3;
		}
		if (up_m3 > 0.0 && liquid && landed > 0.0 && gain < up_m3) {
			double short_m3 = 0.0;
			for (const auto &s : up) {
				const double came = amount_of_all(x.came_down, s.species) * gain / landed, m3 = std::min(came, s.m3);
				if (m3 > 0.0) {
					put_in(gains, s.species, m3, std::min(grains_of_all(x.came_down, s.species) * gain / landed * m3 / came, s.grains));
				}
			}
			short_m3 = gain - volume_of(gains);
			if (short_m3 > 1e-9 * gain) { // (the rest of what came to lie: as what is held up is)
				Solids rest;
				for (const auto &s : up) {
					const double left = s.m3 - amount_of(gains, s.species);
					if (left > 0.0) {
						rest.push_back({ s.species, left, std::max(s.grains - grains_of(gains, s.species), 0.0) });
					}
				}
				const double of = volume_of(rest);
				add_to(gains, rest, of > 0.0 ? std::min(short_m3 / of, 1.0) : 0.0);
			}
			gain = volume_of(gains);
		} else if (up_m3 > 0.0 && liquid && up.size() > 1 && gain < up_m3) {
			// (Stage 482) settling out of a liquid, graded: the solid that falls faster first
			const std::vector<double> falls = falls_of(x, whole_of(x));
			gains = graded(up, gain, [&](const std::string &species) {
				const SpeciesId id = table().find(species);
				return id.index >= 0 && static_cast<size_t>(id.index) < falls.size() ? falls[static_cast<size_t>(id.index)] : 0.0;
			});
			gain = volume_of(gains);
		} else if (up_m3 > 0.0) {
			add_to(gains, up, gain / up_m3);
		} else {
			gain = 0.0;
		}
	} else if (lies < held - close) {
		x.point_m3 = 0.0; // (what fell where it was tipped and was lifted again: it rains)
		double loss = held - lies;
		std::vector<double> falls;
		for (size_t k = x.strata.size(); k-- > 0 && loss > 0.0;) {
			Solids &its = x.strata[k].solids;
			const double in = volume_of(its);
			const double taken = std::min(in, loss);
			if (taken < in && liquid && its.size() > 1) {
				// (Stage 513, GAME_SPEC §6 Sizes settling) a turning liquid winnows its bed: of a stratum's solids, the slowest to
				// fall first
				if (falls.empty()) {
					falls = falls_of(x, whole_of(x));
				}
				const auto fall = [&](const Item::Stratum::Solid &s) {
					const SpeciesId id = table().find(s.species);
					return id.index >= 0 && static_cast<size_t>(id.index) < falls.size() ? falls[static_cast<size_t>(id.index)] : 0.0;
				};
				std::vector<size_t> order(its.size());
				for (size_t j = 0; j < order.size(); ++j) {
					order[j] = j;
				}
				std::stable_sort(order.begin(), order.end(), [&](size_t p, size_t q) { return fall(its[p]) < fall(its[q]); });
				double left = taken;
				for (const size_t j : order) {
					const double of = std::min(its[j].m3, left);
					its[j].grains *= its[j].m3 > 0.0 ? 1.0 - of / its[j].m3 : 0.0;
					its[j].m3 -= of;
					left -= of;
				}
			} else {
				scale(its, in > 0.0 ? 1.0 - taken / in : 0.0);
			}
			loss -= taken;
		}
		// and of one solid, its finest: what still lies is its widest classes
		for (size_t s = state.amount.first(); s < state.amount.size() && liquid; s = state.amount.after(s)) {
			const SpeciesId id{ static_cast<int32_t>(s) };
			if (state.amount[s] <= 0 || !chem::graded(state, id)) {
				continue;
			}
			const SpeciesDef &def = table().species(id);
			double lying = 0.0, grains = 0.0, left = 0.0, widest = 0.0;
			for (const Item::Stratum &d : x.strata) {
				lying += amount_of(d.solids, std::string(def.id));
				grains += grains_of(d.solids, std::string(def.id));
			}
			left = lying;
			for (const chem::Grade &g : chem::grades_of(state, id)) {
				const double m3 = g.quanta * MOL_PER_QUANTUM * def.molar_volume, of = std::min(m3, left);
				widest += m3 > 0.0 ? static_cast<double>(g.count) * of / m3 : 0.0;
				left -= of;
			}
			for (Item::Stratum &d : x.strata) {
				for (auto &in : d.solids) {
					in.grains *= in.species == def.id && grains > widest ? widest / grains : 1.0;
				}
			}
		}
	}
	if (gain > 0.0) {
		double whole_gain = gain;
		// where nothing is held up, what a stratum lost of one solid it gains of another where it lies: a change in place
		// (copper hydroxide heated to copper oxide: its blue layer turned black where it was)
		if (!(held_up > 0.0) && lost_total > 0.0) {
			for (size_t k = x.strata.size(); k-- > 0 && gain > 0.0;) {
				const double back = std::min(lost[k], gain);
				if (back > 0.0) {
					add_to(x.strata[k].solids, gains, back / whole_gain);
					gain -= back;
				}
			}
		}
		// (Stage 500: what arrived's own grains, where it holds more than one solid)
		double fine = x.fine_share, share = bed;
		const auto arrives_as = [&] {
			if (many && liquid) {
				const Mix came = mix_of(gains, whole_of(x));
				fine = came.fine;
				share = std::min(std::max(fresh_share(came.fine, came.grain_m, x.floc_m), x.gelled), flocs::constants().packing);
			}
		};
		arrives_as();
		const auto lay = [&](double m3, bool rain, double u, double slope, Solids mix) {
			Item::Stratum *top = x.strata.empty() ? nullptr : &x.strata.back();
			if (top != nullptr && top->rain == rain && (rain ? top->slope == slope : true) && alike(top->solids, mix)) {
				const double was = volume_of(top->solids);
				top->share = share_of(was, top->share, m3, share);
				top->u = rain ? 0.0 : (top->u * was + u * m3) / (was + m3);
				top->slope = std::min(top->slope, slope);
				add_to(top->solids, mix);
				return;
			}
			x.strata.push_back(Item::Stratum{ m3, rain ? 0.0 : u, slope, rain, std::move(mix), share });
		};
		const auto add = [&](double m3, bool rain, double u, double slope) {
			Solids mix;
			add_to(mix, gains, m3 / whole_gain);
			lay(m3, rain, u, slope, std::move(mix));
		};
		// (Stage 500) what was tipped in lands as its own grains, at its own packing: out of what arrived, the rest of it the
		// cloud's
		bool tip_landed = false;
		if (!x.tipped.empty() && x.point_m3 > 0.0 && many) {
			Solids came;
			for (const auto &t : x.tipped) {
				const double m3 = std::min(std::min(t.m3, amount_of(gains, t.species) - amount_of(came, t.species)), x.point_m3);
				if (m3 > 0.0) {
					put_in(came, t.species, m3, t.grains * m3 / t.m3);
				}
			}
			const Mix own = mix_of(came, whole_of(x));
			const double landed = std::min(volume_of(came), gain);
			if (landed > 0.0 && (!liquid || !(own.fine > 0.5))) {
				const double was_gain = gain;
				share = liquid ? fresh_share(own.fine, own.grain_m, x.floc_m) : share;
				lay(landed, false, x.point_u, contents::REPOSE, came);
				for (const auto &c : came) { // (what is left to arrive)
					for (auto &g : gains) {
						if (g.species == c.species) {
							g.m3 = std::max(g.m3 - c.m3, 0.0);
							g.grains = std::max(g.grains - c.grains, 0.0);
						}
					}
					double left = c.m3;
					for (auto &t : x.tipped) {
						if (t.species == c.species && left > 0.0) {
							const double taken = std::min(t.m3, left);
							t.grains *= t.m3 > 0.0 ? 1.0 - taken / t.m3 : 0.0;
							t.m3 -= taken;
							left -= taken;
						}
					}
				}
				x.point_m3 = std::max(x.point_m3 - landed, 0.0);
				gain = was_gain - landed > 1e-9 * was_gain ? was_gain - landed : 0.0;
				whole_gain = volume_of(gains) > 0.0 ? volume_of(gains) : gain;
				arrives_as(); // (the rest of it by itself: the cloud's)
				tip_landed = true;
			}
		}
		const bool sludge = fine > 0.5 && x.floc_m > 0.0; // (flocs: a sludge that flows level)
		// what was tipped in lies where it landed: dry, or its grains coarse (they fall as a clump, faster than they spread)
		const double pointed = tip_landed ? 0.0 : std::min(gain, x.point_m3);
		if (pointed > 0.0 && (!liquid || !(fine > 0.5))) {
			add(pointed, false, x.point_u, contents::REPOSE);
			gain -= pointed;
		}
		x.point_m3 = x.point_m3 > pointed ? x.point_m3 - pointed : 0.0;
		if (gain > 0.0) {
			if (!liquid) {
				add(gain, false, 0.0, contents::REPOSE); // (set out, or dry: a heap at the middle)
			} else if (!(held_up > 0.0) && !x.strata.empty()) {
				// (grown where it lies: nothing held up rained it. Stage 509: each solid in the topmost stratum whose grains of
				// it are like these, or that holds none of it: a trace growing in a sludge is none of a coarse heap's on it)
				for (const auto &s : gains) {
					Item::Stratum *in = nullptr;
					for (size_t k = x.strata.size(); k-- > 0 && in == nullptr;) {
						const double there = amount_of(x.strata[k].solids, s.species);
						in = there > 0.0 && grains_apart(grain_size(there, grains_of(x.strata[k].solids, s.species)), grain_size(s.m3, s.grains)) ? nullptr : &x.strata[k];
					}
					put_in((in != nullptr ? *in : x.strata.back()).solids, s.species, s.m3 * gain / whole_gain, s.grains * gain / whole_gain);
				}
			} else {
				add(gain, true, 0.0, sludge ? 0.0 : contents::REPOSE); // (rained out of its cloud over the floor)
			}
		}
	}
	if (liquid && !x.stirred && x.swirl > 0.0 && x.swirl_most > 0.0 && !x.strata.empty()) {
		// Tea leaves (Einstein 1926): as a turning liquid slows, its floor's boundary layer runs inward and carries what
		// lies loose to the middle, where it gathers into a mound at its repose. What lies with a slope on top (a sludge
		// over it holds it) is gathered a share 1 / TEA_TURNS of itself a turn of the liquid: its turning's speed as a solid body's
		// (its swirl's energy a quarter of its mass times its floor's radius squared times the speed squared), so a swirl
		// gathers what lies while it turns and little once it is slow. A point is moved toward the middle by as much; rain
		// gives that share to a point at the middle on top
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		const double mass_kg = liquid_g(x) * 1e-3, r_m = g != nullptr ? g->radius_inside(g->floor + 0.05 * g->height) * 1e-2 : 0.0;
		const double omega = mass_kg > 0.0 && r_m > 0.0 ? std::sqrt(4.0 * x.swirl / (mass_kg * r_m * r_m)) : 0.0; // rad/s
		const double f = std::min(sim->step_seconds() * omega / (2.0 * 3.14159265358979323846 * TEA_TURNS), 1.0);
		Solids gathered;
		double gathered_share = bed;
		for (size_t k = x.strata.size(); k-- > 0 && x.strata[k].slope > 0.0;) {
			Item::Stratum &d = x.strata[k];
			if (d.rain) {
				gathered_share = share_of(volume_of(gathered), gathered_share, f * volume_of(d.solids), d.share);
				add_to(gathered, d.solids, f);
				scale(d.solids, 1.0 - f);
			} else {
				d.u -= f * d.u;
			}
		}
		if (volume_of(gathered) > 0.0) {
			x.strata.push_back(Item::Stratum{ 0.0, 0.0, contents::REPOSE, false, std::move(gathered), gathered_share });
		}
	}
	// each stratum's volume its solids'; none left empty; like neighbours one (the same arrival and slope, the same
	// solids); a few at most (the lowest two made one, level)
	std::vector<Item::Stratum> kept;
	for (Item::Stratum &d : x.strata) {
		Solids mix;
		for (const auto &s : d.solids) {
			if (s.m3 > 1e-18) {
				mix.push_back(s);
			}
		}
		d.solids = std::move(mix);
		d.m3 = volume_of(d.solids);
		if (!(d.m3 > 1e-15)) {
			continue;
		}
		Item::Stratum *top = kept.empty() ? nullptr : &kept.back();
		if (top != nullptr && top->rain == d.rain && top->slope == d.slope && alike(top->solids, d.solids)) {
			top->u = d.rain ? 0.0 : (top->u * top->m3 + d.u * d.m3) / (top->m3 + d.m3);
			top->share = share_of(top->m3, top->share, d.m3, d.share);
			add_to(top->solids, d.solids);
			top->m3 += d.m3;
		} else {
			kept.push_back(std::move(d));
		}
	}
	x.strata = std::move(kept);
	while (x.strata.size() > STRATA_MOST) {
		// (Stage 482) the two neighbours least between them made one, as the greater of them lies (a graded bed keeps its
		// thick layers; the thin ones a slowing swirl and its rain leave turn about are what joins)
		size_t k = 0;
		for (size_t j = 1; j + 1 < x.strata.size(); ++j) {
			if (x.strata[j].m3 + x.strata[j + 1].m3 < x.strata[k].m3 + x.strata[k + 1].m3) {
				k = j;
			}
		}
		Item::Stratum &a = x.strata[k];
		Item::Stratum &b = x.strata[k + 1];
		const Item::Stratum &more = a.m3 >= b.m3 ? a : b;
		const double m3 = a.m3 + b.m3, u = more.rain ? 0.0 : (a.u * a.m3 + b.u * b.m3) / std::max(m3, 1e-300);
		const bool rain = more.rain;
		const double slope = std::min(a.slope, b.slope), share = share_of(a.m3, a.share, b.m3, b.share);
		add_to(a.solids, b.solids);
		a = Item::Stratum{ m3, u, slope, rain, std::move(a.solids), share };
		x.strata.erase(x.strata.begin() + static_cast<std::ptrdiff_t>(k) + 1);
	}
	if (!(held_up > 0.0)) {
		// (Stage 500) all of it lies: every grain the cell counts is a stratum's (what a pour took of a solid at its mean, or
		// the crystals born where they lie)
		for (const auto &s : every) {
			double in = 0.0;
			for (const Item::Stratum &d : x.strata) {
				in += grains_of(d.solids, s.species);
			}
			Item::Stratum::Solid *most = nullptr; // (the finest of it: nuclei, and a pour's, are its)
			for (Item::Stratum &d : x.strata) {
				for (auto &of : d.solids) {
					if (of.species == s.species && (most == nullptr || of.grains > most->grains)) {
						most = &of;
					}
				}
			}
			if (most != nullptr && s.grains > in) {
				most->grains += s.grains - in;
			}
		}
	}
	// (Stage 500, GAME_SPEC §11 Each deposit its own packing) of one solid, the bed's share is every stratum's (its zones',
	// settle's); of more, in a liquid, each stratum packs by its own grains, and the bed's is theirs; dry, a heap's
	if (many && x.lying_m3 >= 0.0 && x.bed_share > 0.0) {
		pack_strata(x, whole_of(x));
	} else {
		for (Item::Stratum &d : x.strata) {
			d.share = bed;
		}
	}
	if (!(held_up > 0.0) && x.lying_m3 >= 0.0) {
		x.point_m3 = 0.0; // (all of it arrived: what is still owed dissolved on the way)
	}
	if (!(x.point_m3 > 0.0)) {
		x.point_m3 = x.point_u = 0.0;
		x.tipped.clear();
	}
}

auto Lab::Impl::lip_hold_cm(const Item &x) const -> double {
	const bool whole_column = x.kind == Kind::Vessel && layered(x);
	const CellState column = whole_column ? whole(x) : CellState{};
	return surface::puddle(surface::of(table(), whole_column ? column : world().snapshot_cell(x.cell), whole_column ? kelvin(x) : kelvin(x.cell)));
}

auto Lab::Impl::lands_in(const Air &x) const -> std::string {
	if (x.lands.index < 0 || !world().edges()[static_cast<size_t>(x.lands.index)].open) {
		return {};
	}
	const CellId into = world().edges()[static_cast<size_t>(x.lands.index)].b;
	const auto at = std::find_if(items.begin(), items.end(), [&](const Item &t) { return t.kind == Kind::Vessel && t.cell == into; });
	return at == items.end() ? std::string{} : at->id;
}

auto Lab::Impl::falling(const Air::Aloft &a, std::string into) -> Air::Fell {
	const double down = GRAVITY * static_cast<double>(a.falls) / TICKS_PER_SECOND, along = a.cm_s * 1e-2;
	return Air::Fell{ a.began, a.began + a.falls, a.all_m3, std::sqrt(down * down + along * along), std::move(into) };
}

auto Lab::Impl::aired(Item &x, const Outflow &o, CellId from, int under) -> bool {
	x.plan_over = x.plan_ml_s == 0.0 || x.plan_ended;
	x.plan_room_m3 = std::max(liquid_m3(x) - std::max(x.plan_keep_m3 > 0.0 ? x.plan_keep_m3 - solid_m3(x) : 0.0, 0.0), 0.0); // (Stage 1849: the line counts what the vessel holds, its solid too, as the bar does: the liquid over a bed has the line less the bed)
	return aired(x, x.id, x.cell, o, from, under >= 0 ? poured_cell(items[static_cast<size_t>(under)]) : CellId{}, under, -1.0);
}

auto Lab::Impl::aired(Air &x, const std::string &name, CellId liquid, const Outflow &o, CellId from, CellId into, int under, double drop_cm) -> bool {
	const double dt = sim->step_seconds();
	const int64_t now = world().ticks(), step = sim->step_ticks();
	const bool lip = o.rim_cm < 0.0; // a pouring lip: no tip of its own, its liquid's own length the neck a drop leaves by
	x.aired = now;
	x.drips_m3_s = x.streams_m3_s = 0.0;
	x.landed_drops_m3 = x.landed_else_m3 = 0.0;
	// how long a fall from it to what is under it takes, for what leaves so: along its stream's own path (lab/stream.hpp)
	// to the liquid there, as a pour's landing has it (set_landings)
	const auto falls = [&](double all_ml_s, double from_cm_s) -> int64_t {
		double under_cm = drop_cm >= 0.0 ? drop_cm : 100.0 * LIP_GAP; // (Stage 264: a coat's foot's own fall)
		if (under >= 0 && drop_cm < 0.0) {
			const Item &t = items[static_cast<size_t>(under)];
			if (const glass::Vessel *g = glass::find(t.glassware, t.nominal_ml); g != nullptr) {
				const Fill held = fill(t);
				const double level = held.defined ? std::max(shape_of(g).level(held.condensed * 1e6), g->floor) : g->floor;
				under_cm += std::max(g->height - level, 0.0);
			} else if (t.kind == Kind::WaterTap && o.lip != nullptr) {
				under_cm += o.lip->height; // (Stage 1844) over a sink in the bench, held its own height up
			}
		}
		const stream::Exit exit = lip && o.lip != nullptr ? stream::lip(*o.lip, 1, o.turn, o.head_cm, all_ml_s) : stream::tip(o.bore_cm, all_ml_s);
		return std::max<int64_t>(std::llround(stream::seconds_to(exit, stream::along_to(exit, under_cm), from_cm_s) * TICKS_PER_SECOND), 0);
	};
	const bool was_open = !x.aloft.empty() && x.aloft.back().open;
	for (Item::Aloft &a : x.aloft) {
		a.open = false; // (what leaves this step is open again, below)
	}
	// (Stage 208) what `m3` of liquid leaving takes with it: of each liquid or dissolved species of the cell it leaves
	// from, the share of that cell's liquid it is (at its temperature, as the drain reckons it), added to what `a` is
	// made of; (Stage 345) more than that cell holds, the rest of it from the layer under it, which comes up as it
	// empties within the step, and so on down its column
	const auto made_of = [&](Item::Aloft &a, double m3) {
		CellId cell_id = from;
		for (int depth = 0; m3 > 0.0 && cell_id.index >= 0 && depth < 64; ++depth) {
			const CellState &cell = world().snapshot_cell(cell_id);
			const double t = kelvin(cell_id);
			double runs = 0.0;
			for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
				const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
				if (cell.amount[s] > 0 && def.phase == Phase::Liquid && !def.wall) {
					runs += static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * molar_volume_at(table(), def, t > 0.0 ? t : T0);
				}
			}
			runs += runs > 0.0 ? chem::volume_of_mixing(table(), cell, t > 0.0 ? t : T0, false) : 0.0; // (Stage 427)
			const double share = runs > 0.0 ? std::min(m3 / runs, 1.0) : 0.0;
			for (size_t s = cell.amount.first(); s < cell.amount.size() && share > 0.0; s = cell.amount.after(s)) {
				const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
				if (cell.amount[s] <= 0 || def.wall || (def.phase != Phase::Liquid && def.phase != Phase::Aqueous)) {
					continue;
				}
				const double mol = static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * share;
				auto part = std::find_if(a.made.begin(), a.made.end(), [&](const Item::Aloft::Part &p) { return p.species == def.id; });
				if (part == a.made.end()) {
					a.made.push_back(Item::Aloft::Part{ std::string(def.id), mol });
				} else {
					part->mol += mol;
				}
			}
			m3 -= runs;
			cell_id = column_under(cell_id);
		}
	};
	// what leaves as a stream this step: on the length that is leaving still, if it is short yet; else a new one,
	// begun where that ended
	// (a length is of one way of leaving: how it left is as its first bit did, and it is no longer than ALOFT_SLICE,
	// nor goes on once its rate or its lip's head is a tenth off what it began with; each bit of it is then where its
	// own fall has brought it, whatever leaves after it)
	const auto stream_leaves = [&](double m3, double all_m3, bool solid) {
		const double rate = all_m3 / dt;
		Item::Aloft *last = was_open && !x.aloft.empty() && !x.aloft.back().drop && x.aloft.back().solid == solid && x.aloft.back().ended == now &&
											now - x.aloft.back().began < ALOFT_SLICE && std::fabs(rate - x.aloft.back().cm_s) <= 0.1 * x.aloft.back().cm_s &&
											std::fabs(o.head_cm - x.aloft.back().head_cm) <= 0.1 * std::max(x.aloft.back().head_cm, 0.05) && std::fabs(o.turn - x.aloft.back().turn) <= 0.01
									? &x.aloft.back()
									: nullptr;
		if (last == nullptr) {
			if (x.aloft.size() >= static_cast<size_t>(ALOFT_MOST)) {
				// (more lengths than are kept: the two that left first with no time between are one from here on)
				for (size_t i = 0; i + 1 < x.aloft.size(); ++i) {
					Item::Aloft &a = x.aloft[i], &b = x.aloft[i + 1];
					if (!a.drop && !b.drop && a.solid == b.solid && a.ended == b.began) {
						a.m3 += b.m3;
						a.all_m3 += b.all_m3;
						a.ended = b.ended;
						for (const Item::Aloft::Part &p : b.made) {
							auto part = std::find_if(a.made.begin(), a.made.end(), [&](const Item::Aloft::Part &q) { return q.species == p.species; });
							if (part == a.made.end()) {
								a.made.push_back(p);
							} else {
								part->mol += p.mol;
							}
						}
						x.aloft.erase(x.aloft.begin() + static_cast<std::ptrdiff_t>(i) + 1);
						break;
					}
				}
			}
			x.aloft.push_back(Item::Aloft{});
			last = &x.aloft.back();
			last->began = now;
			last->solid = solid;
			last->falls = falls(rate * 1e6, -1.0);
			last->head_cm = o.head_cm;
			last->turn = o.turn;
			last->cm_s = rate; // (a stream's length: the rate it began at, m^3/s with what it carries; a drop's: its speed)
		}
		last->m3 += m3;
		last->all_m3 += all_m3;
		last->ended = now + step;
		last->open = true;
		if (!solid) {
			made_of(*last, m3);
		}
	};
	double exits = 0.0; // what leaves its vessel this step, m^3/s of the liquid itself
	// (Stage 264) at a lip, a drop RIM_DROP_S on its way leaves whatever it is: so long at most between drops; (Stage 265)
	// at a coat's foot as well, more coming or not (a foot held up over the floor lets the last of its coat go)
	const bool timed = lip || o.edge;
	const bool overdue = timed && x.owed_m3 > 0.0 && x.owed_began >= 0 && now - x.owed_began >= static_cast<int64_t>(RIM_DROP_S * TICKS_PER_SECOND);
	// a drop leaves, whole (a long step's several together), or, on its way so long, what it is; at the speed its liquid
	// was passed to it
	const auto drop_leaves = [&](double drop) {
		const double left = x.owed_m3 >= drop ? std::floor(x.owed_m3 / drop) * drop : x.owed_m3;
		x.owed_m3 -= left;
		x.owed_began = timed && x.owed_m3 > 0.0 ? now : -1;
		exits = left / dt;
		Item::Aloft a;
		a.m3 = o.left >= 0.0 ? std::min(left, o.left) : left; // (Stage 1794) a last drop is what is left
		a.all_m3 = a.m3 / x.drop_share;
		a.began = a.ended = now;
		a.drop = true;
		a.head_cm = o.head_cm;
		a.turn = o.turn;
		if (lip && o.lip != nullptr) {
			const stream::Exit exit = stream::lip(*o.lip, 1, o.turn, o.head_cm, 0.0);
			a.cm_s = o.law / x.drop_share * 1.0e6 / (3.14159265358979323846 * exit.a0 * exit.b0);
		}
		a.falls = falls(0.0, a.cm_s);
		made_of(a, a.m3);
		x.aloft.push_back(a);
	};
	// (Stage 1279, GAME_SPEC §4.3) the air's cell is made, and its drains joined, at a step's boundary only: after a
	// command's transfers (already the next step's, in its ledger) a vessel that has no air cell yet lets nothing leave
	// in this step; what would have left is owed, and leaves in the next, its cell made at that step's boundary
	// (Stage 1894) and where its drains are to be joined again (a tap's second use): a drain joined once the step has begun takes no
	// rate (World::set_drain refuses), and stood at "all there is": a tap's 90 L went in one step
	const auto joined_as = [&](EdgeId e, CellId a, CellId b) {
		const std::span<const Edge> all = world().edges();
		return e.index >= 0 && all[static_cast<size_t>(e.index)].open && (a.index < 0 || all[static_cast<size_t>(e.index)].a == a) && (b.index < 0 || all[static_cast<size_t>(e.index)].b == b);
	};
	// (Stage 1939) and where its last has just landed: that drain stands at "all there is" until the step has closed
	const bool waits = into.index >= 0 && world().mid_step() && (x.aloft_cell.index < 0 || !joined_as(x.exits, from, CellId{}) || !joined_as(x.lands, CellId{}, into) || world().edges()[static_cast<size_t>(x.lands.index)].rate < 0.0);
	if (o.law > 0.0) {
		// its liquid's drop and the rate it leaves as a stream at: worked out again when the liquid or the tip has changed
		const drops::Liquid of = drops::of(table(), world().snapshot_cell(liquid), kelvin(liquid));
		if (of.tension != x.drop_for[0] || of.density != x.drop_for[1] || of.viscosity != x.drop_for[2] || o.rim_cm + 1.0e3 * o.bore_cm != x.drop_for[3]) {
			x.drop_for[0] = of.tension;
			x.drop_for[1] = of.density;
			x.drop_for[2] = of.viscosity;
			x.drop_for[3] = o.rim_cm + 1.0e3 * o.bore_cm;
			// (a lip: the liquid's capillary length, sqrt(gamma / rho g), the neck a wet edge with no rim of its own gives)
			const double rim = lip ? (of.tension > 0.0 && of.density > 0.0 ? 100.0 * std::sqrt(of.tension / (of.density * GRAVITY)) : 0.0) : o.rim_cm;
			x.drop_rim_cm = drops::rim_cm(of, rim);
			x.drop_m3 = drops::drop_cm3(of, x.drop_rim_cm) * 1.0e-6;
			x.jets_m3_s = drops::jets_ml_s(of, std::min(o.bore_cm, 2.0 * x.drop_rim_cm), 2.0 * x.drop_rim_cm) * 1.0e-6;
		}
		x.drop_share = o.share > 0.0 && o.share <= 1.0 ? o.share : 1.0;
		const double drop = x.drop_m3 * x.drop_share; // (of the liquid itself)
		if (waits && (!(x.drop_m3 > 0.0) || o.law >= x.jets_m3_s * x.drop_share)) {
			x.owed_m3 += o.law * dt; // (Stage 1279) a stream begins at the next step, with this one's owed
		} else if (!(x.drop_m3 > 0.0) || o.law >= x.jets_m3_s * x.drop_share) {
			// a stream (or what is no liquid, which hangs from nothing): and with it what was owed
			// (Stage 1794) its last step's length is of what was left; the drain is asked for its law's, so that none stays
			const double asked = o.law * dt + x.owed_m3, leaves = o.left >= 0.0 ? std::min(asked, o.left) : asked;
			x.owed_m3 = 0.0;
			x.owed_began = -1;
			x.streams_m3_s = std::min(o.law, leaves / dt);
			exits = asked / dt;
			stream_leaves(leaves, leaves / x.drop_share, false);
		} else {
			x.drips_m3_s = o.law;
			if (timed && !(x.owed_m3 > 0.0)) {
				x.owed_began = now; // (Stage 264, the user 2026-12-08: a lip's drop begins, and is on its way to leaving)
			}
			x.owed_m3 += o.law * dt;
			if (!waits && (x.owed_m3 >= drop || overdue) && x.aloft.size() < static_cast<size_t>(ALOFT_MOST)) {
				drop_leaves(drop);
			}
		}
	} else if (o.edge && overdue && !waits && x.aloft.size() < static_cast<size_t>(ALOFT_MOST)) {
		drop_leaves(x.drop_m3 * x.drop_share); // (Stage 265) nothing more comes to a coat's foot: what hangs there leaves in its time
	} else if (lip && x.owed_m3 > 0.0 && x.plan_over && x.drop_m3 > 0.0 && !waits && x.aloft.size() < static_cast<size_t>(ALOFT_MOST)) {
		// (Stage 1754, the user: "the entire pour last 1.5 seconds and not any longer") a hand's plan is over: the drop in the making
		// leaves in this step, what it is (under one drop, already counted under the line), not held to LIP_HOLDS_S or drawn back
		x.owed_m3 = std::min(x.owed_m3, x.plan_room_m3); // (never beyond the line)
		drop_leaves(x.drop_m3 * x.drop_share);
	} else if (lip && x.owed_m3 > 0.0) {
		// nothing passes over a lip: what stood out over it is drawn back behind it (at a tip, what hangs, hangs)
		x.owed_m3 = x.drop_m3 > 0.0 ? std::max(x.owed_m3 - x.drop_m3 * x.drop_share * dt / LIP_BACK_S, 0.0) : 0.0;
	}
	if (!(x.owed_m3 > 0.0)) {
		x.owed_began = -1;
	}
	if (o.solids > 0.0 && !(o.law > 0.0) && !waits) {
		stream_leaves(o.solids * dt, o.solids * dt, true); // a powder alone: its stream
	}
	// the air between: a cell of its own, made when first something leaves; its drains from the vessel and into the
	// one under it (the first before the second, so that what a long step lets go can land in it)
	const bool anything = exits > 0.0 || o.solids > 0.0 || !x.aloft.empty();
	if (anything && into.index >= 0 && !waits) {
		if (x.aloft_cell.index < 0) {
			Refusal why = Refusal::None;
			CellMeta aloft_meta = world().open_meta();
			aloft_meta.passing = true; // (its liquid only passes through it: no state of the step's guide)
			x.aloft_cell = world().add_cell(name + "~aloft", aloft_meta, &why);
			CHEM_ASSERT(why == Refusal::None, refusal_text(why));
		}
		const std::span<const Edge> edges = world().edges();
		const bool exits_as_is = x.exits.index >= 0 && edges[static_cast<size_t>(x.exits.index)].open && edges[static_cast<size_t>(x.exits.index)].a == from;
		const bool lands_as_is = x.lands.index >= 0 && edges[static_cast<size_t>(x.lands.index)].open && edges[static_cast<size_t>(x.lands.index)].b == into;
		if (!exits_as_is || !lands_as_is) {
			if (x.exits.index >= 0 && edges[static_cast<size_t>(x.exits.index)].open) {
				world().disconnect(x.exits);
			}
			if (x.lands.index >= 0 && world().edges()[static_cast<size_t>(x.lands.index)].open) {
				world().disconnect(x.lands);
			}
			x.exits = x.lands = EdgeId{};
			Refusal joined = world().connect_drain(from, x.aloft_cell, &x.exits);
			CHEM_ASSERT(joined == Refusal::None, refusal_text(joined));
			joined = world().connect_drain(x.aloft_cell, into, &x.lands);
			CHEM_ASSERT(joined == Refusal::None, refusal_text(joined));
		}
		x.lands_into = under;
	}
	if (x.exits.index >= 0) {
		drain_set(world().set_drain(x.exits, exits, o.carried, o.solids));
		if (!o.first.empty() || !world().edges()[static_cast<size_t>(x.exits.index)].solids_from.empty()) {
			drain_set(world().set_drain_from(x.exits, o.first)); // (Stage 482) a sediment from its top stratum down
		}
		const chem::Edge &was = world().edges()[static_cast<size_t>(x.exits.index)];
		if (!o.carried_of.empty() || !was.carried_of.empty() || !o.carried_sizes.empty() || !was.carried_sizes.empty()) {
			drain_set(world().set_drain_carried(x.exits, o.carried_of, o.carried_sizes)); // (Stage 485) what floats, with its liquid
		}
	}
	// what lands this step: of each length the share of its fall's end that is within the step (a drop: whole, when
	// its fall is over); a length whose last has landed is gone
	double due = 0.0, due_solids = 0.0;
	const bool had = !x.aloft.empty();
	for (size_t i = 0; i < x.aloft.size();) {
		const Item::Aloft &a = x.aloft[i];
		const int64_t first = a.began + a.falls, last = a.ended + a.falls;
		double part = 0.0;
		if (last > first) {
			const int64_t lo = std::max(first, now), hi = std::min(last, now + step);
			part = hi > lo ? static_cast<double>(hi - lo) / static_cast<double>(last - first) : 0.0;
		} else {
			part = first < now + step ? 1.0 : 0.0;
		}
		(a.solid ? due_solids : due) += a.m3 * part;
		if (!a.solid) {
			(a.drop ? x.landed_drops_m3 : x.landed_else_m3) += a.m3 * part; // (Stage 1190) by how it left
		}
		if (a.drop && part > 0.0) { // (Stage 1796)
			std::erase_if(x.fell, [&](const Air::Fell &f) { return f.at < now - static_cast<int64_t>(TICKS_PER_SECOND); });
			x.fell.push_back(falling(a, lands_in(x)));
		}
		if (!a.open && last <= now + step && (last > first || part > 0.0)) {
			x.let_go = a.drop ? x.let_go : a.ended;
			x.aloft.erase(x.aloft.begin() + static_cast<std::ptrdiff_t>(i));
		} else {
			++i;
		}
	}
	if (x.lands.index >= 0) {
		if (had && x.aloft.empty()) {
			drain_set(world().set_drain(x.lands, -1.0, 1.0, 1.0e9)); // its last lands: all that is in the air, to the last of it
		} else {
			drain_set(world().set_drain(x.lands, due / dt, 1.0, due_solids / dt));
		}
	}
	return due > 0.0 || due_solids > 0.0 || (had && x.aloft.empty());
}

auto Lab::Impl::air_lands() -> void {
	const int64_t now = world().ticks();
	for (Item &x : items) {
		if (x.aired == now || (x.aloft.empty() && x.exits.index < 0 && x.lands.index < 0)) {
			continue;
		}
		// its tip or its lip is at nothing now: what of it is aloft lands where it was going (that vessel gone: on the
		// floor under it, in the puddle there: Stage 265)
		int under = x.lands_into;
		if (x.lands.index >= 0 && !world().edges()[static_cast<size_t>(x.lands.index)].open) {
			const double at_cm = x.col >= 0 ? item_x_cm(x) : 0.5 * static_cast<double>(cols) * glass::square_cm();
			const CellId onto = x.aloft.empty() ? CellId{} : puddle_at(at_cm);
			if (!x.aloft.empty() && onto.index < 0) {
				continue; // (Stage 1319) its puddle is made at the next step's boundary: aloft till then
			}
			x.lands = EdgeId{};
			if (!x.aloft.empty() && world().connect_drain(x.aloft_cell, onto, &x.lands) != Refusal::None) {
				x.lands = EdgeId{};
			}
			under = -1;
		}
		Outflow none;
		aired(x, none, x.cell, under);
		if (x.aloft.empty() && x.pours_into < 0 && x.drains_to < 0) {
			// nothing more of it is aloft (its last lands in this step, down the drain as it is set): its drains are
			// taken away at the next
			const std::span<const Edge> edges = world().edges();
			const bool idle = x.lands.index < 0 || edges[static_cast<size_t>(x.lands.index)].rate == 0.0;
			if (idle) {
				for (EdgeId *e : { &x.exits, &x.lands }) {
					if (e->index >= 0 && world().edges()[static_cast<size_t>(e->index)].open) {
						world().disconnect(*e);
					}
					*e = EdgeId{};
				}
				x.lands_into = -1;
			}
		}
	}
}

double Lab::pour_tilt(const std::string &id, double ml_s, double near, bool of_liquid) const {
	for (const Item &item : impl_->items) {
		if (item.id != id) {
			continue;
		}
		const glass::Vessel *g = glass::find(item.glassware, item.nominal_ml);
		if (g == nullptr || item.pours_into < 0 || item.inverted) {
			return -1.0;
		}
		// (its law at another tilt: the item as it is but for its tilt, its lip let go)
		Item turned = item;
		turned.runs = true;
		int asked = 0; // (Stage 1754: tilts asked, each a table of the vessel's volumes: at most MOST_ASKED a frame)
		const int MOST_ASKED = near >= 0.0 ? 5 : 1 << 20; // (a hand's frames pass their last tilt as `near`: a first ask has none and is not capped; two asks a frame, and the pour's four steps own: sixteen)
		const auto runs_at = [&](double tilt) {
			++asked;
			turned.tilt = tilt;
			turned.plan_ml_s = turned.plan_keep_m3 = -1.0; // (Stage 1754: the law alone, as the tilt for a flow asks)
			const auto p = impl_->by_hand(turned, *g);
			return (of_liquid ? p.liquid * 1e6 : p.runs_ml_s) + p.solids * 1e6 / contents::PACKING; // (Stage 475: its bed as it stands, gaps and all; Stage 1754: a plan's flow is of the liquid itself)
		};
		// (Stage 207) the least tilt that lets more than `ml_s` run, to TILT_WITHIN (a ten-thousandth of a degree): the
		// rate rises with the tilt, so it lies between a tilt that lets no more run and one that lets more. Each tilt
		// asked builds the vessel's volumes at that tilt (contents::plain_pour's table, 129 levels): forty halvings a
		// frame were 30 ms of a hand's frame. Bracketed from `near` and closed in on by false position (Illinois's: the
		// end kept twice has its value halved), halving where that would not move: four or five tilts a frame.
		constexpr double TILT_WITHIN = 1.0e-6;
		double lo = 0.0, hi = 1.0, f_lo = 0.0, f_hi = 0.0;
		bool lo_known = false, hi_known = false;
		if (near > 0.0 && near < 1.0) {
			const double f = runs_at(near) - ml_s;
			double step = 1.0 / 128.0;
			if (f > 0.0) {
				hi = near;
				f_hi = f;
				hi_known = true;
				for (;;) { // down until it lets no more run
					const double at = hi - step;
					if (asked >= MOST_ASKED) { // (Stage 1754: the rest next frame; the tilt stands where it was)
						return near;
					}
					if (!(at > 0.0)) {
						break;
					}
					const double at_f = runs_at(at) - ml_s;
					if (!(at_f > 0.0)) {
						lo = at;
						f_lo = at_f;
						lo_known = true;
						break;
					}
					hi = at;
					f_hi = at_f;
					step *= 4.0;
				}
			} else {
				lo = near;
				f_lo = f;
				lo_known = true;
				for (;;) { // up until it lets more run
					const double at = lo + step;
					if (asked >= MOST_ASKED) { // (Stage 1754: the rest next frame; the tilt stands where it was)
						return near;
					}
					if (!(at < 1.0)) {
						break;
					}
					const double at_f = runs_at(at) - ml_s;
					if (at_f > 0.0) {
						hi = at;
						f_hi = at_f;
						hi_known = true;
						break;
					}
					lo = at;
					f_lo = at_f;
					step *= 4.0;
				}
			}
		}
		if (!hi_known) {
			f_hi = runs_at(1.0) - ml_s;
			if (!(f_hi > 0.0)) {
				return 1.0; // (no tilt lets so much run)
			}
		}
		int kept = 0; // which end was kept last: -1 the low, +1 the high
		for (int i = 0; i < 80 && hi - lo > TILT_WITHIN; ++i) {
			if (asked >= MOST_ASKED && !(lo_known && f_lo < 0.0 && f_hi > 0.0)) {
				return near > 0.0 && near < 1.0 ? near : hi; // (no two ends built to cross between: where it stood)
			}
			if (asked >= MOST_ASKED) {
				// (Stage 1754, the user's pace: tables a frame are capped, the rest next frame; the tilt now stands where the two nearest built ones put it)
				return std::clamp((lo * f_hi - hi * f_lo) / (f_hi - f_lo), lo, hi);
			}
			double mid = 0.5 * (lo + hi);
			if (lo_known && f_lo < 0.0) {
				const double cut = (lo * f_hi - hi * f_lo) / (f_hi - f_lo);
				mid = cut > lo && cut < hi ? cut : mid;
			}
			const double f = runs_at(mid) - ml_s;
			if (f > 0.0) {
				hi = mid;
				f_hi = f;
				f_lo *= kept == -1 ? 0.5 : 1.0;
				kept = -1;
			} else {
				lo = mid;
				f_lo = f;
				lo_known = true;
				f_hi *= kept == 1 ? 0.5 : 1.0;
				kept = 1;
			}
		}
		return hi;
	}
	return -1.0;
}

auto Lab::Impl::film_holds(const Item &x, double runs_ml_s) const -> bool {
	double drop = x.drop_m3;
	if (!(drop > 0.0)) {
		const drops::Liquid of = drops::of(table(), world().snapshot_cell(x.cell), kelvin(x.cell));
		const double rim = of.tension > 0.0 && of.density > 0.0 ? 100.0 * std::sqrt(of.tension / (of.density * GRAVITY)) : 0.0;
		drop = drops::drop_cm3(of, drops::rim_cm(of, rim)) * 1.0e-6;
	}
	return drop > 0.0 && runs_ml_s * 1.0e-6 < drop / LIP_HOLDS_S;
}

Lab::PlanRan Lab::pour_plan_ran(const std::string &id) const {
	for (const Item &item : impl_->items) {
		if (item.id == id) {
			return PlanRan{ item.planned_m3 * 1e6, item.forced_m3 * 1e6, item.law_last_ml_s, item.owed_m3 * 1e6 };
		}
	}
	return PlanRan{};
}

double Lab::pour_starts(const std::string &id) const {
	for (const Item &item : impl_->items) {
		if (item.id != id) {
			continue;
		}
		const glass::Vessel *g = glass::find(item.glassware, item.nominal_ml);
		if (g == nullptr || item.pours_into < 0 || item.inverted) {
			return -1.0;
		}
		// (its law at another tilt: the item as it is but for its tilt, its lip as it is, and its film held as set_pours
		// holds it)
		Item turned = item;
		const auto leaves = [&](double tilt) {
			turned.tilt = tilt;
			turned.plan_ml_s = turned.plan_keep_m3 = -1.0; // (Stage 1754: the law alone, as the tilt for a flow asks)
			const auto p = impl_->by_hand(turned, *g);
			return (p.liquid > 0.0 && !impl_->film_holds(turned, p.runs_ml_s)) || p.solids > 0.0;
		};
		if (!leaves(1.0)) {
			return 1.0;
		}
		// (Stage 207: to a 65,536th of the full tilt, a seventh of a thousandth of a degree, and on the side at which
		// nothing leaves yet, so that a hand there holds it at its lip; each tilt asked builds the vessel's volumes at
		// it, and forty of them were a 30 ms frame at the press)
		double lo = 0.0, hi = 1.0;
		for (int i = 0; i < 16; ++i) {
			const double mid = 0.5 * (lo + hi);
			(leaves(mid) ? hi : lo) = mid;
		}
		return lo;
	}
	return -1.0;
}

auto Lab::Impl::by_hand(const Item &x, const glass::Vessel &g, double less_ml) const -> ByHand {
	ByHand p;
	p.turn = x.tilt * contents::full_tilt(g, 1);
	const Fill held = fill(x);
	if (!held.defined) {
		return p;
	}
	// (Stage 172) a dry lip holds its liquid back, as a floor does a puddle: nothing runs until it stands a
	// puddle's thickness over the lip; let go, it runs until none stands over it
	const auto lets_go = [&](double head) {
		if (x.runs) {
			return true;
		}
		p.hold_cm = lip_hold_cm(x);
		return head > p.hold_cm;
	};
	const double condensed = held.condensed * 1e6, solid = solid_m3(x) * 1e6;
	const double rests = x.off_m3 > 0.0 ? sediment_m3(x, solid * 1e-6) * 1e6 : (1.0 - suspended(x)) * solid;
	// (Stage 554) where some of it grew in its pores, how it lies is the heap's of the same bulk, what is more of it solid
	// counted in that heap's pores; what can run is what is there (`wet`)
	const double packed = x.grown > 0.0 ? x.grown : contents::PACKING;
	const double sediment = rests * (contents::PACKING / packed), mixture = std::max(condensed - sediment - less_ml, 0.0);
	const double wet = x.grown > 0.0 ? std::max(condensed - rests - less_ml, 0.0) : mixture;
	// what its liquid takes with it; (Stage 485) and what floats in the slice is part of what runs over the lip, its liquid
	// the less
	const auto carries = [&] {
		Carried c = carried(x, p.runs_ml_s * 1e-6 * sim->step_seconds());
		p.carried = c.share;
		p.carried_of = std::move(c.of);
		p.carried_sizes = std::move(c.sizes);
		if (!p.carried_of.empty()) {
			const double solution = std::max(wet - x.off_m3 * 1e6, liquid_m3(x) * 1e6);
			p.liquid = solution > 0.0 ? p.runs_ml_s / (1.0 + c.thick) * (liquid_m3(x) * 1e6 / solution) * 1e-6 : 0.0;
		}
		// (Stage 1754) a hand's pour is told the line: a step moves at most what is above it, however long the step, so that none goes beyond
		if (x.plan_keep_m3 >= 0.0 && p.liquid > 0.0) {
			const double most = std::max(liquid_m3(x) - std::max(x.plan_keep_m3 - solid_m3(x), 0.0) - x.owed_m3, 0.0) / sim->step_seconds(); // (what a drop in the making is owed is still in the vessel: it leaves with the drop)
			if (p.liquid > most) {
				p.runs_ml_s *= most / p.liquid;
				p.liquid = most;
			}
		}
	};
	if (!(sediment > 0.0) && !(x.swirl > 0.0)) {
		// liquid alone, at rest: from the vessel's table at this turn (Stage 33; contents::plain_pour), so that a
		// step's cost is a lookup and a frame's does not grow with the clock's speed
		const contents::PlainPour plain = contents::plain_pour(g, p.turn, mixture, 1);
		p.head_cm = mixture > 0.0 ? plain.head : 0.0;
		if (plain.head > 0.0 && mixture > 0.0 && lets_go(plain.head)) {
			const double over = std::max(mixture - plain.lip_holds, 0.0);
			p.over_ml_s = over / sim->step_seconds();
			p.law_ml_s = std::min(contents::over_brim(plain.brim, p.turn, plain.head), p.over_ml_s);
			p.runs_ml_s = x.plan_ml_s >= 0.0 ? std::min(x.plan_ml_s * mixture / (liquid_m3(x) * 1e6), over / sim->step_seconds()) : p.law_ml_s; // (Stage 1754: the plan's flow, of the liquid itself as the bar reads it, no more than stands over the lip: the vessel's mixture holds more than its liquid does, by what is dissolved in it)
			p.liquid = p.runs_ml_s * (liquid_m3(x) * 1e6 / mixture) * 1e-6;
			carries(); // (Stage 316: the slice it takes from the top)
		}
		return p;
	}
	// How the contents lie is worked out for the liquid to the nearest 256th of the vessel's capacity, the
	// sediment to the nearest 1024th and the vortex to the nearest 256th of its share (Stage 36): between, the
	// liquid's surface stands over it by what is more over the surface's area, and what is more of either runs.
	// A step's cost is then most often a lookup while a pour runs, and the answer is what the contents are,
	// whatever came before.
	// (the last sixteenth of the vessel's capacity of liquid, and of a sixteenth of that of sediment, exactly:
	// where little is left the anchor would be as much again as what lies there)
	const double unit = g.capacity() / 256.0;
	const double near_mixture = mixture < 16.0 * unit ? mixture : std::round(mixture / unit) * unit;
	const double near_sediment = sediment < 4.0 * unit ? sediment : std::round(sediment / (unit / 4.0)) * (unit / 4.0);
	// (Stage 1464: the vortex its turning makes, not the brim's cap, which is what is drawn of a cup stood near its brim:
	// a cup tipped to pour lifts what it lifts over its lip, as before)
	const double near_vortex = x.swirl > 0.0 ? std::round(256.0 * free_vortex(x)) / 256.0 : 0.0;
	// (Stage 473) as a heap at its middle, whatever its strata (they are what is seen: GAME_SPEC §20)
	const contents::Lying l = contents::lying(g, p.turn, near_mixture, near_sediment, near_vortex, 1);
	const double more = l.liquid && l.surface_area > 0.0 ? (mixture - near_mixture) / l.surface_area : 0.0; // cm, up
	const double head = l.head + more;
	p.head_cm = l.liquid && wet > 0.0 ? head : 0.0;
	const double lip_holds = contents::below(g, p.turn, l.lip_level), brim = std::fabs(l.lip_x);
	if (l.liquid && head > 0.0 && wet > 0.0 && lets_go(head)) {
		double over = std::max(contents::below(g, p.turn, l.liquid_level) - lip_holds + (mixture - near_mixture), 0.0);
		over = x.grown > 0.0 ? std::min(over, wet) : over;
		if (sediment > 0.0) { // (Stage 1167: its bed's pores keep theirs)
			over = std::min(over, std::max(wet - bed_keeps_m3(x) * 1e6, 0.0));
		}
		p.over_ml_s = over / sim->step_seconds();
		p.law_ml_s = std::min(contents::over_brim(brim, p.turn, head), p.over_ml_s);
		p.runs_ml_s = x.plan_ml_s >= 0.0 ? std::min(x.plan_ml_s * wet / (liquid_m3(x) * 1e6), over / sim->step_seconds()) : p.law_ml_s; // (of the liquid itself, as above)
		p.liquid = p.runs_ml_s * (liquid_m3(x) * 1e6 / wet) * 1e-6; // (the drain's rate is of the liquid itself)
		carries(); // (Stage 316: the slice it takes from the top)
	}
	// (Stage 475, GAME_SPEC §13; the user, 2026-12-14: "they should pour last, after all liquid layers") the bed waits
	// under its liquid while any runs over the lip (a film its tension holds there runs none)
	// (Stage 554: a block stays where it grew)
	// (Stage 1912) a hand's plan does not wait on a trickle: once the liquid over the bed's pores is less than a step of the plan's flow, what runs over the lip is the
	// last of it and the bed leaves by the plan (the lab's order stays: the liquid first, the bed when no more than its own pores' is left)
	const bool at_line = x.plan_keep_m3 < 0.0 || liquid_m3(x) <= std::max(x.plan_keep_m3 - solid_m3(x), 0.0) + x.owed_m3 + 1.2e-8; // (its liquid is down to its line, to a film of 0.012 mL that the lip holds until the steepest tilt: a line above the bed leaves the bed where it lies)
	const bool liquid_done = x.plan_ml_s > 0.0 && sediment > 0.0 && at_line && std::max(wet - bed_keeps_m3(x) * 1e6, 0.0) <= x.plan_ml_s * sim->step_seconds();
	if (l.solid && (l.solid_head > 0.0 || (x.plan_ml_s > 0.0 && liquid_done)) && !block(x) && (liquid_done || !(p.liquid > 0.0 && !film_holds(x, p.runs_ml_s)))) { // (Stage 1912: a hand's plan moves a bed that lies under the lip's level too)
		p.solid_head_cm = l.solid_head;
		const double over = std::max(contents::below(g, p.turn, l.solid_level) - lip_holds + (sediment - near_sediment) / contents::PACKING, 0.0);
		p.solids = packed * std::min(contents::over_brim(brim, p.turn, l.solid_head), over / sim->step_seconds()) * 1e-6;
		// (Stage 1912, the user, 2026-12-30: "the time and target line restrictions are strictly enforced, regardless of the animation calculations") a hand's plan carries
		// the bed as it carries a liquid: its flow, of the bar's measure (bed and liquid together), leaves in each step whatever the law lets over the lip at this tilt; the
		// tilt is the one the law asks for that flow (Lab::pour_tilt), so the plan is the law's where it can be, and what the law lacks leaves all the same. Never beyond the line (below)
		if (x.plan_ml_s > 0.0) {
			p.solids = packed * x.plan_ml_s * 1e-6;
			if (x.plan_keep_m3 >= 0.0) {
				// (the line as the bar counts it (ItemView::held_ml): the liquid and the grain together, or the bed as it lies, its gaps and all, where that is more; a heap of
				// grain alone, dry, is its bed: a grain of it takes its gaps with it, so the bed falls by the grain over the packing. A step gives at most what stands over the line)
				const double grain = solid_m3(x), liquid = liquid_m3(x), packing = x.bed_share > 0.0 ? x.bed_share : contents::PACKING, bed = sediment * 1e-6 / packing; // (a fine grain's bed is looser: the bar's own share of it, ItemView::bed_ml)
				const bool lies = bed >= liquid + grain;
				const double over_line = std::max((lies ? bed : liquid + grain) - x.plan_keep_m3 - x.owed_m3, 0.0);
				const double share = lies ? packing : (grain > 0.0 ? grain / (liquid + grain) : 0.0);
				p.solids = std::min(p.solids, over_line * share / sim->step_seconds());
			}
		}
		// (Stage 1754, the user: "target line strictly enforced") a hand given a line: the bed gives per step at most what of the
		// contents stands over it (its liquid first, so that this is the bed's own, down to the line), however quick the flow
		// (Stage 1912: a hand's plan has its line above, in the bar's measure; this one is the grain's own volume against the line, which takes the whole bed of a fine grain to be under it)
		if (x.plan_keep_m3 > 0.0 && !(x.plan_ml_s > 0.0)) {
			if (liquid_m3(x) <= std::max(x.plan_keep_m3 - solid_m3(x), 0.0) + x.owed_m3) { // (the liquid is down to the line, as the line counts it: the bed's own volume, its pores' liquid in it)
				p.solids = std::min(p.solids, std::max(sediment - x.plan_keep_m3 * 1e6, 0.0) * 1e-6 / sim->step_seconds());
			}
		}
	}
	return p;
}

auto Lab::Impl::bed_keeps_m3(const Item &x) const -> double {
	// (Stage 1167, GAME_SPEC §11 A wet solid) what lies, as the heap by_hand lays it: its grains' size by their surface (a
	// mixed bed's pores are its fine grains'); one piece alone has none, a few what gaps they have between them; a block's
	// are what grew in it
	if (x.grown > 0.0 || !(solid_m3(x) > 0.0) || !(liquid_m3(x) > 0.0)) {
		return 0.0;
	}
	const CellState state = layered(x) ? whole(x) : world().snapshot_cell(x.cell);
	double all = 0.0, m3 = 0.0, over_size = 0.0; // m^3, m^3, m^2
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table().species(id);
		if (state.amount[s] <= 0 || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0)) {
			continue;
		}
		const double of = static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume, grain = particle_diameter(table(), state, id);
		all += of;
		const double pieces = s < state.particles.size() ? static_cast<double>(state.particles[s]) : 0.0;
		if (grain > 0.0 && pieces > 1.0) {
			const double gapped = of * (1.0 - 1.0 / pieces);
			m3 += gapped;
			over_size += gapped / grain;
		}
	}
	if (!(m3 > 0.0)) {
		return 0.0;
	}
	const double t = kelvin(x.cell), rests = sediment_m3(x, all) * (m3 / all), bulk = rests / contents::PACKING;
	const double mass = liquid_g(state) * 1e-3, volume = liquid_m3(state, t), area = world().meta(x.cell).column_area;
	if (!(area > 0.0) || !(mass > 0.0) || !(volume > 0.0)) {
		return 0.0;
	}
	return (bulk - rests) * flocs::drained_share(m3 / over_size, contents::PACKING, bulk / area, chem::cell_liquid_wetting(table(), state, t), mass / volume * GRAVITY);
}

auto Lab::Impl::lip_drop_m3(const Item &x) const -> double {
	const drops::Liquid of = drops::of(table(), world().snapshot_cell(x.cell), kelvin(x.cell));
	if (!(of.tension > 0.0) || !(of.density > 0.0)) {
		return 0.0;
	}
	// (Stage 1625, GAME_SPEC §13 A pour's least) the rim a drop hangs from: a delivery outlet's (a pipette's or a burette's, whose
	// liquid is let out at its tip, to a standard's delivery time) own tip rim, its bore and the glass about it as its drops are made
	// in `set_outlets` (Stage 174); any other vessel's (a funnel's stem is no delivery outlet: a funnel tipped to pour leaves over its
	// mouth) a lip, as wide as the liquid's own length lets a drop be
	const glass::Vessel *tip = outlet_of(x);
	if (tip != nullptr && tip->delivery_s > 0.0 && tip->tip_bore > 0.0 && !(tip->frit_area > 0.0)) {
		return drops::drop_cm3(of, drops::rim_cm(of, 0.5 * tip->tip_bore + TIP_GLASS)) * 1.0e-6;
	}
	return drops::drop_cm3(of, drops::rim_cm(of, 100.0 * std::sqrt(of.tension / (of.density * GRAVITY)))) * 1.0e-6;
}

auto Lab::Impl::solids_keep_m3(const Item &x) const -> double {
	// (Stage 773, GAME_SPEC §11 A wet solid) a filter's paper and frit hold their own and their cake's pores by their
	// drain's rule (the pump's suction on a frit, Wakeman's curve); in any other vessel, its bed's by Stage 1167's
	const glass::Vessel *g = x.kind == Kind::Vessel && !x.glassware.empty() ? glass::find(x.glassware, x.nominal_ml) : nullptr;
	const double liquid = x.cell.index >= 0 ? liquid_m3(x) : 0.0;
	if (!(liquid > 0.0)) {
		return 0.0;
	}
	if (g != nullptr && (g->paper_herzberg_s > 0.0 || g->frit_area > 0.0)) {
		return std::clamp(cake_keeps_m3(x, *g) - g->holds_ml * 1e-6, 0.0, liquid); // (no more than it holds: off its pump, all its pores)
	}
	return bed_keeps_m3(x);
}

auto Lab::Impl::free_liquid_m3(const Item &x) const -> double {
	// (Stage 1689, GAME_SPEC §13 `tip`) the liquid that stands free: all it holds, less what its solids keep (Stage 773, 1167) and a
	// filter's own paper or frit keeps wet (`holds_ml`, as `Glassware::drained_ml` adds it)
	const glass::Vessel *g = x.kind == Kind::Vessel && !x.glassware.empty() ? glass::find(x.glassware, x.nominal_ml) : nullptr;
	const double paper = g != nullptr && (g->paper_herzberg_s > 0.0 || g->frit_area > 0.0) ? g->holds_ml * 1e-6 : 0.0;
	// a heap's own void at its packing is no standing layer where the pores' figure is none (a solid grown in the liquid, `bed_keeps_m3`):
	// the kernel's own packing, `flocs::constants().packing` (data/flocs.json network/packing 0.5, lab/contents.hpp PACKING; a design entry
	// in data/sources.json, not a measured source), is the share of a heap's bulk that is solid, so the liquid between its grains is the solids' volume times
	// (1 - packing) / packing: a paste of crushed ice in its meltwater, a precipitate with a little water over it
	const double packing = flocs::constants().packing;
	const double void_m3 = packing > 0.0 ? solid_m3(x) * (1.0 - packing) / packing : 0.0;
	return std::max(liquid_m3(x) - std::max(solids_keep_m3(x) + paper, void_m3), 0.0);
}

auto Lab::Impl::slurry_of(const Item &x) const -> bool {
	// (Stage 1689, GAME_SPEC §13 `tip`) the kernel's line between a piece and grains in liquid (Stage 316: `lump`, fewer than
	// SETTLING_GRAINS): a solid over it lies in the liquid as a bed, and with liquid standing free the vessel is a slurry; a lump
	// alone is a piece, which goes over the lip whole; a lump among grains is in the slurry
	if (!(free_liquid_m3(x) > ItemView::SLURRY_FREE_ML * 1e-6)) {
		return false;
	}
	const CellState state = layered(x) ? whole(x) : world().snapshot_cell(x.cell);
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (state.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && !lump(state, s)) {
			return true;
		}
	}
	return false;
}

void Lab::Impl::wet_with(const Item &x, double solids_m3, std::vector<SpeciesAmount> &moved) const {
	// (Stage 773: a filter's paper or frit keeps its own; its cake scraped off takes its pores' share, as a bed's does)
	const double all = solid_m3(x), keeps = solids_keep_m3(x), liquid = liquid_m3(x.cell);
	if (!(solids_m3 > 0.0) || !(all > 0.0) || !(keeps > 0.0) || !(liquid > 0.0)) {
		return;
	}
	const double part = keeps * std::min(solids_m3 / all, 1.0) / liquid;
	const CellState &source = world().snapshot_cell(x.cell);
	for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const Phase phase = table().species(id).phase;
		if (source.amount[s] > 0 && (phase == Phase::Liquid || phase == Phase::Aqueous) && !table().species(id).wall) {
			const int64_t moves = part >= 1.0 - 1e-6 ? source.amount[s] : static_cast<int64_t>(static_cast<double>(source.amount[s]) * part);
			if (moves > 0) {
				moved.push_back(SpeciesAmount{ id, Amount{ moves } });
			}
		}
	}
}

auto Lab::Impl::may_run_over(const Item &x, const glass::Vessel &g) const -> bool {
	if (x.swirl > 0.0) {
		return true;
	}
	const Fill held = fill(x); // (the whole vessel: a layered one's column, Stage 47)
	if (!held.defined) {
		return false; // (as by_hand: nothing runs)
	}
	struct Held {
		glass::Known vessel; // (Stage 1623: and its serial)
		double turn = 0.0, holds = 0.0;
	};
	thread_local Held last;
	const double turn = x.tilt * contents::full_tilt(g, 1);
	if (last.vessel != &g || last.turn != turn) {
		last = Held{ &g, turn, contents::held_at(g, turn, 1) };
	}
	return held.condensed * 1e6 >= last.holds * (1.0 - 1.0e-9);
}

auto Lab::Impl::set_pours() -> void {
	// what lands as a layer moves after every drain's rate is set (a drain's rate is set
	// before the step's first transfer)
	std::vector<int> lay;
	for (Item &x : items) {
		if (x.pours_into < 0) {
			continue;
		}
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		// (Stage 174, The air between) a hand's pour and an upside-down one's go through the air (`aired`): what leaves
		// lands when its fall is over, and the pour's own drain carries nothing. A script's pour is no pour through the
		// air: an amount moved at the vessel's rate within its command, down the drain as it was.
		double rate = 0.0, solids = 0.0, solids_rate = 0.0;
		bool lands = false;
		const CellId from = world().edges()[static_cast<size_t>(x.pour.index)].a;
		if (g != nullptr && !x.inverted && x.pour_left_m3 >= 0.0) {
			rate = x.tilt * g->pour_ml_s * 1e-6; // a script's pour: an amount at the vessel's rate, decanted
			if (const double keeps = bed_keeps_m3(x); keeps > 0.0) { // (Stage 1167; with no bed all runs: a volume measured to the last left a speck)
				rate = std::min(rate, std::max(liquid_m3(x) - keeps, 0.0) / sim->step_seconds());
			}
			rate = std::min(rate, x.pour_left_m3 / sim->step_seconds()); // its last step: exactly what is left
			lands = rate > 0.0;
		} else if (g != nullptr && !x.inverted && !may_run_over(x, *g)) {
			// (nothing stands over its lip: what by_hand would say, without the search)
			Outflow none;
			none.lip = g;
			lands = aired(x, none, from, x.pours_into);
			x.runs = false;
		} else if (g != nullptr && !x.inverted) {
			ByHand p = by_hand(x, *g);
			// a lip over which its liquid comes slower than a drop in LIP_HOLDS_S holds what is left: so thin a film is
			// stuck there by its tension, as a dry lip holds a puddle's thickness back (it lets go again as that does)
			if (p.liquid > 0.0 && film_holds(x, p.runs_ml_s)) {
				p.liquid = p.runs_ml_s = p.carried = 0.0;
				p.carried_of.clear();
				p.carried_sizes.clear();
			}
			// over a lip, a wet edge with no rim of its own: in drops while its law passes less than a stream's rate
			Outflow out;
			out.law = p.liquid;
			out.share = p.runs_ml_s > 0.0 ? p.liquid / (p.runs_ml_s * 1.0e-6) : 1.0;
			out.carried = p.carried;
			out.carried_of = p.carried_of;
			out.carried_sizes = p.carried_sizes;
			out.solids = p.solids;
			out.head_cm = p.runs_head_cm(); // (Stage 475: the bed's, as it runs alone)
			out.turn = p.turn;
			out.lip = g;
			if (p.solids > 0.0) {
				out.first = runs_first(x);
			}
			lands = aired(x, out, from, x.pours_into);
			x.runs = p.liquid > 0.0; // (Stage 172) its lip has let go while any runs; dry again when none does
			x.law_last_ml_s = p.law_ml_s;
			if (x.plan_ml_s >= 0.0) { // (Stage 1754) what the plan ran past what the law gave at this tilt, counted
				x.planned_m3 += p.liquid * sim->step_seconds(); // (of the liquid itself, what the plan told)
				x.forced_m3 += std::max(p.liquid * 1e6 - p.law_ml_s * (p.runs_ml_s > 0.0 ? p.liquid * 1e6 / p.runs_ml_s : 1.0), 0.0) * 1e-6 * sim->step_seconds();
			}
		} else if (g != nullptr) {
			// upside down: out of its cap's opening, a tip of that bore (what rests lies on the cap, and goes with it)
			const Fill held = fill(x);
			const double head_m = held.defined ? g->head_inverted(held.condensed * 1e6) / 100.0 : 0.0;
			const double bore_m = g->cap_bore / 100.0;
			Outflow out;
			out.law = x.cap * ORIFICE_CD * (PI * bore_m * bore_m / 4.0) * std::sqrt(2.0 * GRAVITY * head_m);
			out.carried = 1.0;
			out.bore_cm = g->cap_bore * std::sqrt(std::max(x.cap, 1.0e-6) * ORIFICE_CD);
			out.rim_cm = 0.5 * g->cap_bore + TIP_GLASS;
			lands = aired(x, out, from, x.pours_into);
		}
		// what it pours lands as a layer of its own on the liquid there (Stage 47; Stage 51: every pour, its stream
		// then mixing in what it entrains, §6): when first it lands
		if (lands && x.landed == 0) {
			lay.push_back(x.pours_into);
			x.landed = 1;
		}
		drain_set(world().set_drain(x.pour, rate, solids, solids_rate));
	}
	for (const int t : lay) {
		if (items[static_cast<size_t>(t)].kind != Kind::Vessel) {
			continue; // (Stage 1844: a sink has no layers)
		}
		push_surface(items[static_cast<size_t>(t)]);
	}
	set_landings();
}

auto Lab::Impl::set_landings() -> void {
	const auto fall = [&](const Item &t) {
		const glass::Vessel *g = glass::find(t.glassware, t.nominal_ml);
		if (g == nullptr) {
			return 0.0;
		}
		const Fill held = fill(t);
		const double level = held.defined ? std::max(shape_of(g).level(held.condensed * 1e6), g->floor) : g->floor; // (Stage 53: its table)
		return std::sqrt(2.0 * GRAVITY * (std::max(g->height - level, 0.0) / 100.0 + LIP_GAP));
	};
	std::vector<double> speed(items.size(), 0.0);
	for (const Item &x : items) {
		if (x.kind != Kind::Vessel) {
			continue;
		}
		if (x.pours_into >= 0) {
			speed[static_cast<size_t>(x.pours_into)] = std::max(speed[static_cast<size_t>(x.pours_into)], x.gentle ? 0.0 : fall(items[static_cast<size_t>(x.pours_into)]));
		}
		if (x.drains_to >= 0) {
			speed[static_cast<size_t>(x.drains_to)] = std::max(speed[static_cast<size_t>(x.drains_to)], fall(items[static_cast<size_t>(x.drains_to)]));
		}
	}
	for (size_t i = 0; i < items.size(); ++i) {
		if (items[i].kind == Kind::Vessel && !knob_on(items[i], knobs::Knob::Jet)) {
			speed[i] = 0.0; // (Stage 270, M3 off) what is poured lands as a layer, its stream entraining nothing
		}
		if (items[i].kind == Kind::Vessel && world().meta(items[i].cell).landing != speed[i]) {
			world().set_landing(items[i].cell, speed[i]);
		}
	}
}

auto Lab::Impl::column_edge(CellId lower, CellId upper) const -> EdgeId {
	const std::span<const Edge> edges = world().edges();
	for (size_t i = 0; i < edges.size(); ++i) {
		if (edges[i].open && edges[i].column && edges[i].a == lower && edges[i].b == upper) {
			return EdgeId{ static_cast<int32_t>(i) };
		}
	}
	return EdgeId{};
}

// (Stage 345) the layer under a column's cell: the cell its column edge comes up from (none: none under it)
auto Lab::Impl::column_under(CellId upper) const -> CellId {
	const std::span<const Edge> edges = world().edges();
	for (size_t i = 0; i < edges.size(); ++i) {
		if (edges[i].open && edges[i].column && edges[i].b == upper) {
			return edges[i].a;
		}
	}
	return CellId{};
}

auto Lab::Impl::push_surface(Item &t) -> void {
	if (!(world().meta(t.cell).column_volume > 0.0) || !(liquid_m3(t.cell) > 0.0) || split_share(t) > 0.0) {
		return; // (Stage 112: what lands on a split vessel is shared out into its sides by the step)
	}
	const int32_t layered_before = sim->layer_count(t.cell); // (Stage 1041, CC1: a pour landing, a layer of its own)
	std::vector<CellId> layers = layers_of(t);
	if (layers.empty() || layered_cell(layers.back())) {
		// no spare layer: the column grows a block (Stage 47: as many as it needs, a few at a time)
		CellId bottom = layers.empty() ? t.cell : layers.back();
		for (int k = 0; k < COLUMN_BLOCK; ++k) {
			bottom = world().add_layer_under(bottom);
		}
		layers = layers_of(t);
	}
	const size_t n = layers.size();
	const auto all_of = [&](CellId from, CellId to, EdgeId edge) {
		const CellState &c = world().snapshot_cell(from);
		std::vector<SpeciesAmount> amounts;
		for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
			if (c.amount[s] != 0) {
				amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ c.amount[s] } });
			}
		}
		if (!amounts.empty()) {
			const Refusal refused = world().transfer(edge, from, amounts, Energy{ c.energy });
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		}
		(void)to;
	};
	// (Stage 909, GAME_SPEC §6 "A front between two layers") each link's front goes down a place with its layers; the new
	// surface meets the old as at a sharp step
	std::vector<EdgeId> links(n);
	std::vector<double> was(n, 0.0);
	std::vector<std::vector<chem::FrontUse>> used(n); // (Stage 1045)
	for (size_t k = 0; k < n; ++k) {
		links[k] = column_edge(layers[k], k == 0 ? t.cell : layers[k - 1]);
		was[k] = links[k].index >= 0 ? world().edges()[static_cast<size_t>(links[k].index)].age : 0.0;
		used[k] = links[k].index >= 0 ? world().edges()[static_cast<size_t>(links[k].index)].front : std::vector<chem::FrontUse>{};
	}
	for (size_t k = n - 1; k >= 1; --k) {
		if (layered_cell(layers[k - 1])) {
			all_of(layers[k - 1], layers[k], column_edge(layers[k], layers[k - 1]));
		}
	}
	for (size_t k = 0; k < n; ++k) {
		const double now = k == 0 ? 0.0 : was[k - 1];
		if (links[k].index >= 0 && now != was[k]) {
			const Refusal set = world().set_age(links[k], now, k == 0 ? std::vector<chem::FrontUse>{} : used[k - 1]);
			CHEM_ASSERT(set == Refusal::None, refusal_text(set));
		}
	}
	const CellState &top = world().snapshot_cell(t.cell);
	std::vector<SpeciesAmount> down;
	for (size_t s = top.amount.first(); s < top.amount.size(); s = top.amount.after(s)) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (top.amount[s] > 0 && !def.wall && def.phase != Phase::Gas) {
			down.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ top.amount[s] } });
		}
	}
	const Refusal refused = world().transfer(column_edge(layers[0], t.cell), t.cell, down, enthalpy_carried(table(), down, kelvin(t.cell)));
	CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
	sim->layers_changed(t.cell, layered_before, LayeredBy::Pour);
	mid_step = true; // (moved before the step: a trace begun after it cannot start where the last one ended)
}

auto Lab::Impl::fade_flames() -> void {
	const double seconds = sim->step_seconds(), keep = chem::portable::exp(-seconds / flame::fade_s());
	for (Item &item : items) {
		if (!item.flame_bead.metals.empty()) {
			// (Stage 1575, GAME_SPEC §13 flame_test) a dipped loop in a gas burner's flame: its drop dries, its wire heats in
			// the burnt gas (its temperature and speed, as the safety burner's thermocouple's), its salt leaves it into the
			// flame by its vapour pressure. With no flame at its mouth, the loop is taken out
			const flame::Bunsen &b = make_of(item);
			const flame::Gas gas = gas_of(item, knob_on(item, knobs::Knob::BurnerGas) ? item.valve : 0.0);
			if (!(gas.mol_s > 0.0) || item.gas.stands != Item::AT_MOUTH) {
				item.flame_bead = flame::Bead{};
			} else {
				const double air_k = kelvin(air);
				const flame::Flame f = flame::burnt(b, gas, flame::burnt_j_mol(table(), fuel_of(item)), shimmer::bunsen_light(item.air_open()), air_k, b.gap);
				const SpeciesTable &t = table();
				const SpeciesId liquid = t.find("water"), steam = t.find("steam");
				flame::DropWater water;
				if (t.has(liquid) && t.has(steam)) {
					// (the table's own: where it boils under the burner's air, its heat of boiling there from water's and steam's)
					const SpeciesDef &l = t.species(liquid), &g = t.species(steam);
					water.boil_k = bubbles::boiling_point(pressure_pa(item), 1.0, &t);
					water.cp = l.cp;
					water.boils_j_mol = g.hf - l.hf + (g.cp - l.cp) * (water.boil_k - chem::T0);
				}
				flame::loop_after(item.flame_bead, item.flame_load, water, f.kelvin, f.speed, seconds, world().meta(room).reservoir_temperature);
				std::erase_if(item.flame_load, [](const auto &e) { return !(e.second > 1e-12); });
				continue;
			}
		}
		for (auto &[el, mol] : item.flame_load) {
			mol *= keep;
		}
		std::erase_if(item.flame_load, [](const auto &e) { return !(e.second > 1e-12); });
	}
}

auto Lab::Impl::follow_thermometers() -> void {
	if (!instruments) {
		return;
	}
	const double tau = instruments::thermometer().time_constant_s;
	for (Item &x : items) {
		if (x.kind != Kind::Vessel || x.burst) {
			continue;
		}
		const double t = kelvin(x);
		// (Stage 405, I1c off: at its contents' temperature at once)
		x.read_kelvin = std::isnan(x.read_kelvin) || !knob_on(x, knobs::Knob::ReadingLag) ? t : instruments::lagged(x.read_kelvin, t, sim->step_seconds(), tau);
	}
}

} // namespace lab
