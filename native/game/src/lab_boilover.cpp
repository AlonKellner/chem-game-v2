// Boiling over (GAME_SPEC §11 Boiling over, Stage 768; T-MISHAP-2, R-MISHAP-1): a boiling liquid swells with its own
// vapour (Zuber and Findlay's drift flux, lab/bubbles.hpp: vapour_share), and what that lifts past its brim runs over it,
// down Stage 264's way (the kernel's overflow less the swell's room, CellMeta::swell). Warned of before it boils, as it
// comes near its brim, and when it boils over; never refused.
#include "lab_impl.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/math.hpp"

#include "chem/emulsion.hpp"
#include "chem/quantity.hpp"
#include "lab/bubbles.hpp"
#include "lab/contents.hpp"
#include "lab/glassware.hpp"

#include <algorithm>
#include <cmath>

namespace lab {

using namespace chem;

namespace {

constexpr double PI_ = 3.14159265358979323846;
constexpr int SLICES = glass::Vessel::SWELL_SLICES; // the walk up a vessel's inside
constexpr double NEAR_CM = 1.0; // (q222: "1 cm from its brim") warned of as its swollen level comes this near
constexpr double CLEAR_CM = 2.0; // and again only once it has fallen this far from it
constexpr double FOAM_TRACE_M3 = 1e-12; // (Stage 881) a foam under a thousandth of a microlitre: none
constexpr double FOAM_NEAR_M3 = 1e-7; // and one of a tenth of a millilitre or more, near its brim, is warned of

} // namespace

auto Lab::Impl::swell_walk(const glass::Vessel &g, double liquid_cm3, double vapour_cm3_s, double bubbles_cm3, double celsius) const -> Swell {
	// up its inside from its floor, a slice at a time: each holds its volume of liquid less the vapour's share there
	// (its bore's, the vapour crossing it at its volume a second over its section), the vapour rising only as far as
	// the bubbles do (`bubbles_cm3` of the liquid under where they end); where the liquid is all placed, its level
	Swell out;
	const double top = g.height, floor = g.floor;
	if (!(liquid_cm3 > 0.0) || !(top > floor)) {
		return out;
	}
	double placed = 0.0, below = 0.0;
	const double bubbly = bubbles::drift(0.0, celsius, &table()), c0 = bubbles::distribution(); // (its liquid read once)
	const bool tabled = g.swell_below.size() == static_cast<size_t>(SLICES) && g.swell_radius.size() == static_cast<size_t>(SLICES); // (Stage 1110: made with it)
	for (int i = 0; i < SLICES; ++i) {
		const double y0 = floor + (top - floor) * i / SLICES, y1 = floor + (top - floor) * (i + 1) / SLICES;
		const double space = (tabled ? g.swell_below[static_cast<size_t>(i)] : g.volume_below(y1)) - below;
		const double r = tabled ? g.swell_radius[static_cast<size_t>(i)] : g.radius_inside(0.5 * (y0 + y1)); // cm
		const double section = PI_ * r * r; // cm^2
		const double j = section > 0.0 ? vapour_cm3_s / section * 1e-2 : 0.0; // m/s
		const double share = placed < bubbles_cm3 && j > 0.0 ? j / (c0 * j + std::max(bubbly, bubbles::slug_drift(2.0 * r * 1e-2))) : 0.0;
		const double holds = space * (1.0 - share);
		if (placed + holds >= liquid_cm3) {
			const double part = holds > 0.0 ? (liquid_cm3 - placed) / holds : 0.0;
			out.level_cm = y0 + part * (y1 - y0);
			out.swell_cm3 = below + part * space - liquid_cm3;
			return out;
		}
		placed += holds;
		below += space;
	}
	// past its brim: what is left over runs over, the room its vapour takes in it the swell (Stage 802: not more by what runs
	// over, which the kernel then ran over twice)
	out.level_cm = top;
	out.over_cm3 = liquid_cm3 - placed;
	out.swell_cm3 = below - placed;
	return out;
}

auto Lab::Impl::swell_liquids() -> void {
	for (size_t i = 0; i < items.size(); ++i) {
		Item &x = items[i];
		double swell = 0.0;
		const glass::Vessel *g = x.kind == Kind::Vessel && !x.retired && x.cell.index >= 0 && !x.glassware.empty() && syringe_of(x) == nullptr && thermometer_of(x) == nullptr ? glass::find(x.glassware, x.nominal_ml) : nullptr;
		const CellMeta *meta = g != nullptr ? &world().meta(x.cell) : nullptr;
		double kelvin = 0.0;
		bubbles::Floor f;
		// (its cost) under 60 C (a floor boils under a bulk below its boiling point) and not swollen, only what it would do once it boils, a quarter of a lab-second at a time
		const bool known = meta != nullptr && sim->temperature(x.cell, kelvin);
		const bool hot = known && kelvin > 333.15;
		const bool quarter = world().ticks() / (READ_EVERY * STEP_TICKS) != (world().ticks() - sim->step_ticks()) / (READ_EVERY * STEP_TICKS);
		// (Stage 881) a soap's foam on it collapses in its own time, so a vessel with foam on it is read on
		const bool foamy = x.foam > 0.0;
		if (!hot && !(x.swell > 0.0) && !foamy && (x.boil_warned || !quarter)) {
			x.swell = 0.0;
			x.foam_swell = 0.0;
			continue;
		}
		// (Stage 867, its cost: at 100x a step is a quarter of a lab-second or more, so the quarter above saves nothing) cool
		// and not swollen, all it can do is warn, and only with heat coming in: that heat read first, as the warning reads
		// it (its floor's, then its walls'), and its floor (floor_now, its liquid's activity) read only then
		if (!hot && !(x.swell > 0.0) && !foamy) {
			x.swell = 0.0;
			x.foam_swell = 0.0;
			const double in_w = known && meta->rigid && !meta->sealed && !meta->frozen && !x.burst && x.place == Place::Bench && !x.inverted && x.pours_into < 0 ? heat_in(x) : 0.0;
			if (in_w > 0.0 && world().snapshot_cell(x.cell).amount[static_cast<size_t>(builtin::water.index)] > 0) {
				const Fill fill = this->fill(x);
				const double liquid_cm3 = fill.defined ? fill.condensed * 1e6 : 0.0;
				if (liquid_cm3 > 0.0) {
					warn_boil_over(x, *g, liquid_cm3, in_w);
				}
			}
			continue;
		}
		double steam_m3_s = 0.0; // (Stage 881) what rises out of its surface, for its foam
		if (known && meta->rigid && !meta->sealed && !meta->frozen && !x.burst && floor_now(x, kelvin, f)) {
			const Fill fill = this->fill(x);
			const double liquid_cm3 = fill.defined ? fill.condensed * 1e6 : 0.0;
			const bubbles::Bubbles b = hot ? bubbles::boil(f) : bubbles::Bubbles{};
			if (hot) {
				x.boil_read_step = static_cast<int64_t>(world().step());
				x.floor_read = f;
				x.boil_read = b;
			}
			if (b.boiling && b.vapour_m3_s > 0.0 && !x.bump_held) { // (Stage 802: held, it does not boil)
				const double reach = b.surface || !(f.depth_m > 0.0) ? 1.0 : std::clamp(b.end_m / f.depth_m, 0.0, 1.0);
				// as far as its bubbles reach toward its surface (its bulk at its boiling point: all the way), all the heat its
				// glass passes into it boils it, its walls' as its floor's (a test tube takes most of a flame through its wall)
				double vapour_m3_s = b.vapour_m3_s;
				{
					const StepFlows &flows = sim->flows();
					const std::span<const Edge> edges = world().edges();
					double in_w = 0.0;
					for (const Item::Contact &c : x.contacts) {
						const size_t slot = static_cast<size_t>(c.edge.index) * PROCESSES + static_cast<size_t>(Process::Heat);
						if (c.edge.index >= 0 && slot < flows.energy.size()) {
							const Edge &e = edges[static_cast<size_t>(c.edge.index)];
							in_w += (e.b == c.cell ? 1.0 : -1.0) * static_cast<double>(flows.energy[slot]) * JOULE_PER_QUANTUM / sim->flows_seconds();
						}
					}
					vapour_m3_s += reach * std::max(std::max(in_w, f.heat_w) * bubbles::steam_per_joule(f.bulk_c, &table()) - vapour_m3_s, 0.0);
				}
				steam_m3_s = b.surface ? vapour_m3_s : 0.0; // (what rises out of its surface: none where its bubbles condense under it)
				const Swell s = swell_walk(*g, liquid_cm3, vapour_m3_s * 1e6, reach * liquid_cm3, f.bulk_c);
				// it swells as its bubbles rise through it: toward the walk's, over the time one takes up its column at the
				// drift (a bubble's rise through it), not at once
				const double rise_s = std::max(s.level_cm - g->floor, 0.1) * 1e-2 / std::max(bubbles::drift(2.0 * g->radius_inside(0.5 * (g->floor + s.level_cm)) * 1e-2, f.bulk_c, &table()), 1e-3);
				const double toward = 1.0 - chem::portable::exp(-sim->step_seconds() / rise_s);
				const double was = x.swell - x.foam_swell; // (Stage 881: its own, not its foam's)
				swell = was + (s.swell_cm3 * 1e-6 - was) * toward;
				const std::string reads = text_of("%.1f", chem::ticks_seconds(world().ticks()));
				// where it stands as it has swollen so far: over its brim's hold, it boils over
				const double over_cm3 = (fill.condensed + swell - meta->volume - meta->brim) * 1e6;
				// how far under its brim it stands: the room left over its liquid (its cell's, less what stands in it) across
				// its mouth (not its own liquid's level alone: a flask stood in a bath raises it)
				const double mouth_cm2 = PI_ * g->radius_inside(g->height) * g->radius_inside(g->height);
				const double under_cm = mouth_cm2 > 0.0 ? std::max(-over_cm3, 0.0) / mouth_cm2 : 0.0;
				if (over_cm3 > 0.0 && !x.boiled_over) {
					x.boiled_over = true;
					events.push_back(Event{ static_cast<int64_t>(world().step()), world().ticks(), "boiled over", x.id });
					note(Notice::Danger, x.id, x.id + " boiled over at " + reads + " s: its liquid, swollen by its boiling, runs over its brim and down its outside");
				} else if (!x.boil_near && under_cm < NEAR_CM && over_cm3 <= 0.0) {
					x.boil_near = true;
					note(Notice::Warning, x.id, "the boiling " + x.id + text_of(" is %.1f cm from its brim", under_cm));
				} else if (under_cm > CLEAR_CM) {
					x.boil_near = false;
					x.boiled_over = false;
				}
			} else if (!x.boil_warned && liquid_cm3 > 0.0 && quarter) {
				// before it boils: what the heat its glass passes into it now would boil off once it boils, and the most it
				// could hold so heated that would not swell past its brim
				warn_boil_over(x, *g, liquid_cm3, walls_heat_in(x, f.heat_w));
			}
			if (!(f.heat_w > 0.0) && !b.boiling) {
				x.boil_warned = false;
			}
		}
		// (Stage 802) a swell its boiling no longer holds up subsides; (Stage 881) its foam on it, apart
		const Fill now = g != nullptr ? this->fill(x) : Fill{};
		const double liquid_m3 = now.defined ? now.condensed : 0.0;
		if (g != nullptr && x.swell_ratio > 0.0 && swell < x.swell_ratio * liquid_m3) {
			// (Stage 802) a swell its boiling no longer holds up (a bump's, a flame turned off) subsides over a bubble's rise
			// up its height, not at once: its vapour's share of what liquid it has (what ran over its brim took its own)
			const double rise_s = std::max(g->height - g->floor, 0.1) * 1e-2 / std::max(bubbles::drift(2.0 * g->radius_inside(0.5 * (g->floor + g->height)) * 1e-2, 100.0, &table()), 1e-3);
			swell = std::max(swell, x.swell_ratio * chem::portable::exp(-sim->step_seconds() / (x.swell_s > 0.0 ? x.swell_s : rise_s)) * liquid_m3);
			if (swell < 1e-9) {
				swell = 0.0;
			}
		} else {
			x.swell_s = 0.0; // (its boiling's own swell over a burst's)
		}
		x.swell_ratio = liquid_m3 > 0.0 ? swell / liquid_m3 : 0.0; // (its own, not its foam's)
		if (known && g != nullptr && (steam_m3_s > 0.0 || foamy)) {
			swell = foam_step(x, *g, liquid_m3, swell, steam_m3_s, kelvin);
		} else {
			x.foam_swell = 0.0;
		}
		x.swell = swell;
	}
}

auto Lab::Impl::foam_life_s(const Item &x, double liquid_m3, double kelvin) const -> double {
	// (Stage 881, GAME_SPEC §11 Foam) as far as its soap reaches its critical micelle concentration in this water (Stage
	// 605's: its counter-ions', its temperature's), the foam's lifetime; a soap past it, all of it (a simplification)
	const chem::emulsion::Film film = chem::emulsion::film_of(table(), world().snapshot_cell(x.cell), liquid_m3, kelvin);
	if (!film.any()) {
		return 0.0;
	}
	const double cmc = chem::emulsion::cmc_mol_m3(film);
	return cmc > 0.0 ? std::min(film.soap_mol_m3 / cmc, 1.0) * bubbles::foam_lifetime_s() : 0.0;
}

auto Lab::Impl::foam_step(Item &x, const glass::Vessel &g, double liquid_m3, double swell_m3, double steam_m3_s, double kelvin) -> double {
	// (Stage 881, GAME_SPEC §11 Foam) its foam fed by the steam rising out of its surface and collapsing at its lifetime's
	// rate: toward the steam's flow times its lifetime (Bikerman's foaminess, a steady foam's), at that rate; where it
	// has no soap, or none is left, none
	const double life = foam_life_s(x, liquid_m3, kelvin);
	double foam = 0.0;
	if (life > 0.0) {
		const double most = steam_m3_s * life;
		foam = most + (x.foam - most) * chem::portable::exp(-sim->step_seconds() / life);
	}
	foam = foam > FOAM_TRACE_M3 ? foam : 0.0;
	// on its swollen liquid, under its brim's hold, its gas taking room (its films are its liquid's, already counted);
	// what has no room passes its brim and runs over: in its swell its liquid's share, all of which the kernel lets go
	const CellMeta &meta = world().meta(x.cell);
	const double gas = bubbles::foam_gas_share();
	const double space = std::max(meta.volume + meta.brim - liquid_m3 - swell_m3, 0.0);
	const double kept = std::min(foam, space / gas), over = foam - kept;
	x.foam = kept;
	const double mouth_cm2 = PI_ * g.radius_inside(g.height) * g.radius_inside(g.height);
	const double under_cm = mouth_cm2 > 0.0 ? (space - gas * kept) * 1e6 / mouth_cm2 : 0.0;
	if (over > FOAM_TRACE_M3 && !x.foamed_over) {
		x.foamed_over = true;
		events.push_back(Event{ static_cast<int64_t>(world().step()), world().ticks(), "foamed over", x.id });
		note(Notice::Danger, x.id, x.id + " foamed over at " + text_of("%.1f", chem::ticks_seconds(world().ticks())) + " s: the foam its soap holds up on its boiling liquid runs over its brim and down its outside");
	} else if (!x.foam_near && kept > FOAM_NEAR_M3 && under_cm < NEAR_CM && !(over > FOAM_TRACE_M3)) {
		x.foam_near = true;
		note(Notice::Warning, x.id, "the foam on the boiling " + x.id + text_of(" is %.1f cm from its brim", under_cm));
	} else if (under_cm > CLEAR_CM || !(kept > FOAM_NEAR_M3)) {
		x.foam_near = false;
		x.foamed_over = false;
	}
	x.foam_swell = gas * kept + (1.0 - gas) * over;
	return swell_m3 + x.foam_swell;
}

auto Lab::Impl::warn_boil_over(Item &x, const glass::Vessel &g, double liquid_cm3, double in_w) -> void {
	// (Stage 989, its cost: the walk each step a cool vessel takes any heat, a warming flask of beer's every step at 100x)
	// what runs over grows with the heat and with the liquid (and its foam with the heat): under a heat found not to run
	// over a little more liquid than this, it does not, read again only past either
	if (liquid_cm3 <= x.boil_safe_cm3 && in_w < x.boil_safe_w) {
		return;
	}
	const double steam = bubbles::steam_per_joule(100.0, &table()) * 1e6; // cm^3/s a watt
	// (Stage 881) and a soap's foam on it: its gas the steam's flow times its foam's lifetime, the same solution however
	// much of it there is
	const double life = foam_life_s(x, liquid_cm3 * 1e-6, 373.15) * bubbles::foam_gas_share();
	const double inside = g.volume_below(g.height);
	const auto runs_over = [&](double ml, double w, bool foamed) {
		const double v = std::max(w, 0.0) * steam;
		const Swell s = swell_walk(g, ml, v, ml, 100.0);
		return s.over_cm3 > 0.0 || (foamed && ml + s.swell_cm3 + v * life > inside);
	};
	const auto over = [&](double ml, bool foamed) { return runs_over(ml, in_w, foamed); };
	if (!runs_over(liquid_cm3, in_w, true)) {
		// a hundredth more liquid under twice the heat, or a watt (a flask of beer warming in the room takes microwatts): one
		// walk more, then none while it holds (the samples of a pace begin again from their saves, each its first walk)
		const double more = liquid_cm3 * 1.01, w = std::max(2.0 * in_w, 1.0);
		const bool holds = !runs_over(more, w, true);
		x.boil_safe_cm3 = holds ? more : -1.0;
		x.boil_safe_w = holds ? w : 0.0;
		return;
	}
	{
		double lo = 0.0, hi = liquid_cm3;
		for (int k = 0; k < 24; ++k) {
			const double mid = 0.5 * (lo + hi);
			(over(mid, true) ? hi : lo) = mid;
		}
		x.boil_warned = true;
		const bool foams = !over(liquid_cm3, false);
		const std::string how = foams ? " foams over once it boils" : " boils over once it boils";
		note(Notice::Warning, x.id, "heated this hard, the " + x.id + how + (lo < 0.5 ? text_of(": it holds %.0f mL, and its soap's foam runs over however little it held", liquid_cm3) : text_of(": it holds %.0f mL, and", liquid_cm3) + how.substr(0, how.find(" once")) + text_of(" past %.0f mL", lo)));
	}
}

auto Lab::Impl::walls_heat_in(const Item &x, double floor_w) const -> double {
	const StepFlows &flows = sim->flows();
	const std::span<const Edge> edges = world().edges();
	double in_w = floor_w;
	for (const Item::Contact &c : x.contacts) {
		const size_t slot = static_cast<size_t>(c.edge.index) * PROCESSES + static_cast<size_t>(Process::Heat);
		if (c.ring != 0 && c.edge.index >= 0 && slot < flows.energy.size()) {
			const Edge &e = edges[static_cast<size_t>(c.edge.index)];
			in_w += (e.b == c.cell ? 1.0 : -1.0) * static_cast<double>(flows.energy[slot]) * JOULE_PER_QUANTUM / sim->flows_seconds();
		}
	}
	return in_w;
}

auto Lab::Impl::heat_in(const Item &x) const -> double {
	return walls_heat_in(x, floor_heat_w(x));
}

// (Stage 1637, GAME_SPEC §13 A carry spills) A HAND THAT MOVES A VESSEL TILTS ITS LIQUID. Accelerated at `a`, the
// surface settles where gravity and that acceleration together stand square to it: tan(turn) = a / g, to the vessel.
// What the vessel then holds below its lip is `contents::held_at`, on its own shape -- the very function a pour asks
// (Stage 33), not a second guess at it. The difference is what it NO LONGER HOLDS, which is what the kernel's `swell`
// already means ("its liquid holds that much less under its volume and its brim"), so the kernel's own overflow()
// takes the excess over the brim, the coat runs it down the outside and the floor catches it (Stage 265). Nothing
// here carries liquid: it only says the vessel holds less.
auto Lab::Impl::carry_swell(const Item &x) const -> double {
	if (!(x.carried_m_s2 > 0.0) || shut(x)) {
		return 0.0; // (a stopper in its mouth holds it all, however it is carried: Stage 560's own refusal, now true)
	}
	const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
	if (g == nullptr) {
		return 0.0;
	}
	const double turn = chem::portable::atan(x.carried_m_s2 / chem::STANDARD_GRAVITY);
	// both from held_at, so the baseline and the tilt are one function's answers and cannot drift apart
	const double less = contents::held_at(*g, 0.0, 1) - contents::held_at(*g, turn, 1);
	return std::max(less, 0.0) * 1e-6; // cm^3 -> m^3
}

// (Stage 1663) THE ROOM WHAT CANNOT RUN OUT NEEDS. A swell asks a cell to hold less, and `spill_out` gives the room
// back by moving liquid and aqueous species -- it moves no solid, and says so where it gives up ("solids alone: nothing
// can run out (V2 reports it)"). So a swell deeper than the room above a vessel's SOLIDS puts it past its brim with no
// way back, and V2 stops the lab. Measured on two shipped benches at the key's own 20 m/s^2 (Stage 1663's probe):
// heating_curve's 109 mL of crushed ice in a 250 mL beaker, and alum's 436 mL ice bath in a litre.
//
// So the swell is capped at the room above what cannot run out. It is capped HERE, over the sum, and not inside
// carry_swell, so that every path to a swell is held to it and not the carry alone. Two things the cap is careful of:
// the liquid ABOVE that room still runs out (alum's bath loses its 60 mL of water and keeps its ice; specific_heat's
// dish loses its 3.07 mL unchanged), and a swell already standing is never cut back by it, so a boil-over that was
// under way keeps every number it had.
// (Stage 1663) the share of its own volume the solids are left to move in, above what they fill. Set AFTER measuring
// the movement, which is the honest order to say it in: a step moved heating_curve's ice by 1.4e-5 of its volume and
// alum's bath by 2.7e-6, so this is some 70 times the larger.
//
// ITS COST, measured and not guessed: the room kept back is room the liquid above the solids does not spill from. At
// 1 % -- my first figure, chosen as "invisible" without measuring it -- alum's bath lost 15.68 mL of its water where
// the uncapped tilt lost 20.04 mL, so 4.36 mL stayed in, which is 1 % of 436 mL of ice and not invisible at all. At
// 1e-3 it is 0.44 mL of that bath's 436 mL of ice, as the TDD and the changelog say, and still 70 times the drift it
// must cover. (This line read "a tenth of a millilitre", which was neither measured nor proportional: found in review.)
constexpr double SOLID_ROOM_SHARE = 1e-3;

// a glassware id as the player reads it: "measuring_cylinder" is a key, not a name (lab_save.cpp:436, lab_step.cpp:234)
static auto spaced(std::string name) -> std::string {
	std::replace(name.begin(), name.end(), '_', ' ');
	return name;
}

auto Lab::Impl::swell_room(const Item &x) const -> double {
	if (x.cell.index < 0) {
		return 0.0;
	}
	const CellMeta &meta = world().meta(x.cell);
	// volume, NOT volume + brim: a brim is the bulge a LIQUID's surface tension holds, and a cell of solids alone has
	// none, so V2 reckons such a cell by its volume less its swell. Measured: with the cap drawn at volume + brim the
	// ice beaker still stopped the lab, and the 17.67 mL of brim was room the solids never had.
	//
	// AND ROOM FOR THE SOLIDS TO MOVE IN. A cap drawn exactly at the solids leaves none, and the solids are not still
	// within a step: MATTER ARRIVES ON THEM -- water or vapour freezing on, a salt coming out of its solution. (Not
	// warming: in this kernel a solid's molar volume is the table's constant at every temperature, so ice at -10 C
	// does not grow by warming at all. The spec and this comment both said it did, found in review.)
	// Drawn exactly, heating_curve's ice grew
	// 0.0015 mL in a step and alum's 0.0012 mL, and V2 reported both -- the lab stopped for a tenth of the volume of a
	// drop. The cap leaves a share of the solids' own volume for that movement, and no more than it must: the room it
// keeps back is room the liquid above the solids does not spill from, so the share is a cost as well as a guard.
	// (the walls' own glass runs nowhere either, Stage 441, and `solid_m3` counts it with the solids)
	//
	// THE WHOLE COLUMN, not the top cell (found in review, twice). `x.cell` is only the column's top, so a vessel with
	// layers -- ice under its water, a split vessel's two sides -- had its solids counted as those of the top layer
	// alone, which is nought where the ice lies beneath. The room is the whole vessel's, and the solids are every
	// cell's.
	//
	// The room is `column_volume`, which the TOP cell carries for the whole column (world.cpp:256, 828: the top's own
	// `volume` is only what is left above the layers). Summing every cell's `volume` instead reads nearly nothing:
	// `World::refresh_sealed` (world.cpp:3586-3594) sets an unpressed layer's volume to 0, and a layer is pressed only
	// in a sealed vessel, so in an open one every layer below the top reads 0 -- the first mend made the room SMALLER
	// than the top cell alone, since it still took the layers' solids off. Found in review; the number is measured in
	// the TDD.
	double packed = solid_m3(x.cell); // (not `room`: Impl's own field of that name is the lab's room cell)
	for (const std::vector<CellId> &chain : chains_of(x)) {
		for (const CellId &c : chain) {
			packed += solid_m3(c);
		}
	}
	const double inside = meta.column_volume > 0.0 ? meta.column_volume : meta.volume;
	return std::max(inside - packed * (1.0 + SOLID_ROOM_SHARE), 0.0);
}

// does it hold any solid at all, through its whole column? (found in review: the line below said "the solids stay
// packed" of a vessel with none in it, where the cap had cut a tilt that asked for more room than the vessel has)
auto Lab::Impl::holds_solid(const Item &x) const -> bool {
	if (x.cell.index < 0) {
		return false;
	}
	if (solid_m3(x.cell) > 0.0) {
		return true;
	}
	for (const std::vector<CellId> &chain : chains_of(x)) {
		for (const CellId &c : chain) {
			if (solid_m3(c) > 0.0) {
				return true;
			}
		}
	}
	return false;
}

auto Lab::Impl::set_swells() -> void {
	for (Item &x : items) {
		// the boil's swell and the carry's stand together: a vessel carried while it foams holds less for both reasons
		const double want = x.swell + carry_swell(x);
		// never below the swell already standing: the cap holds a new tilt back, it does not undo a boil
		const double swell = std::min(want, std::max(swell_room(x), x.swell));
		if (x.kind == Kind::Vessel && !x.retired && x.cell.index >= 0 && world().meta(x.cell).swell != swell) {
			world().set_swell(x.cell, swell);
		}
		// NOT SILENTLY (the inbox, question 1809): the press did something, and the player is told what, once a shake.
		// Stage 560 refused this press without a word and Stage 1637 reversed that; a cap that says nothing would put
		// the silence back in another place.
		// and SOLIDS IN IT: a vessel with none can still have its tilt cut, by asking for more room than the vessel
		// holds, and "the solids stay packed" of an empty pot is a line that is simply untrue (found in review)
		const bool capped = x.kind == Kind::Vessel && !x.retired && swell < want - 1e-12 && holds_solid(x);
		if (capped && !x.swell_capped) {
			note(Notice::Event, x.id, "the solids stay packed in the " + spaced(x.glassware.empty() ? x.id : x.glassware));
		}
		x.swell_capped = capped;
	}
}

} // namespace lab
