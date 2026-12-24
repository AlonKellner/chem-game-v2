// A Bunsen burner (GAME_SPEC §13, The Bunsen burner; §7, A gas burner's flame; Stage 514): its gas from its main at its
// valve, burned in its flame's zone as it comes by the kernel (Simulation::feed_flames), its oxygen the room's air's, its
// carbon dioxide and steam given to it. The heat leaves the zone by three edges whose conductances are set here each step
// from what its burnt gas carries a kelvin: what stands over it takes a share 1 - exp(-UA / C) of that over its own
// temperature, its light its radiant share of what it burns, its plume the rest, so the zone stands at its flame's
// temperature whatever the step's length.
#include "chem/builtin_ids.hpp"
#include "chem/math.hpp"
#include "lab/flame.hpp"
#include "lab/flame_field.hpp"
#include "lab/shimmer.hpp"
#include "lab_impl.hpp"

#include <array>
#include <vector>

namespace lab {

auto Lab::Impl::flame_cell(const Item &x) const -> CellId {
	return x.gas.on && !knob_on(x, knobs::Knob::BurnerGas) ? x.gas.ideal : x.cell;
}

auto Lab::Impl::heated_k(const Item &x) const -> double {
	if (x.under < 0) {
		return 0.0;
	}
	const Item &v = items[static_cast<size_t>(x.under)];
	return kelvin(v.rings.empty() || !knob_on(v, knobs::Knob::WallCapacity) ? lowest_cell(v) : v.rings.front());
}

// what of a vessel over a flame its gas washes, m^2: its glassware's floor and walls (none: its volume's cylinder, as tall
// as it is wide)
auto Lab::Impl::reached_m2(const flame::Flame &f, const Item &v) const -> double {
	const glass::Vessel *g = glass::find(v.glassware, v.nominal_ml);
	const double radius = chem::portable::cbrt(std::max(v.nominal_ml, 1.0) * 1e-6 / (2.0 * PI));
	return g != nullptr ? flame::reached_m2(f, *g) : flame::reached_m2(f, radius, 2.0 * radius);
}

// (Stage 531, GAME_SPEC §7, A flame's limits) where its flame is as its gas and air leave it now: its gas shut, nowhere
// (opened, it lights at its mouth); at its mouth, struck back where its stream is slower there than its flame, out where it
// is faster than its flame holds. What it has come to it stays in: a flame down its barrel burns on at its jet however its
// valve is turned, and one that is out is out, until its gas is shut or it is lit
auto Lab::Impl::hold_flame(Item &x) -> void {
	if (!x.safety.open()) {
		x.gas.stands = Item::OUT; // (Stage 608) its gas shut by its flame-failure valve: opened again by its button, unlit
		return;
	}
	const bool burns = knob_on(x, knobs::Knob::BurnerGas), limited = knob_on(x, knobs::Knob::BurnerLimits);
	if (!(x.valve > 0.0) || !burns || (!limited && x.gas.stands == Item::IN_BARREL)) {
		x.gas.stands = Item::AT_MOUTH;
	}
	if (!(x.valve > 0.0) || !burns || !limited || x.gas.stands != Item::AT_MOUTH) {
		return;
	}
	const flame::Bunsen &make = make_of(x);
	switch (flame::holds(make, flame::stream_at(make, gas_of(x, x.valve), x.gas.ml_min))) {
		case flame::Holds::StrikesBack:
			x.gas.stands = Item::IN_BARREL;
			note(Notice::Warning, x.id, x.id + "'s flame strikes back: with so little gas and so much air its stream is slower than its flame, which burns down its barrel to its jet and heats the metal; shut its gas, then open it with less air or more gas");
			break;
		case flame::Holds::BlowsOff:
			x.gas.stands = Item::OUT;
			note(Notice::Warning, x.id, x.id + "'s flame is blown off: its stream is faster than its flame holds; its gas goes unburnt into the room until it is shut or lit");
			break;
		case flame::Holds::Port:
			break;
	}
}

// (Stage 538, GAME_SPEC §11 "Soot") what its flame lays on each ring of the glass over it, carbon by the mole a second,
// along an edge from the ring to its zone the kernel lays it by (Edge::soot). The edges are found by what they join: the
// zone's own with no phase and no heat, but for its fixed ones
auto Lab::Impl::lay_soot(Item &x, const flame::Flame *f) -> void {
	World &w = world();
	const Item *v = x.under >= 0 ? &items[static_cast<size_t>(x.under)] : nullptr;
	const glass::Vessel *g = v != nullptr ? glass::find(v->glassware, v->nominal_ml) : nullptr;
	std::vector<double> rates;
	if (v != nullptr) { // (Stage 591: where its soot lies, as it lays it now; none laid, none)
		auto &laid_at = items[static_cast<size_t>(x.under)].laid_at;
		laid_at.erase(std::remove_if(laid_at.begin(), laid_at.end(), [](const auto &l) { return l.first == chem::builtin::graphite.index; }), laid_at.end());
	}
	if (f != nullptr && g != nullptr && !v->rings.empty() && knob_on(x, knobs::Knob::BurnerSoot) && x.gas.stands == Item::AT_MOUTH) {
		const flame_field::Point set{ x.valve, x.air_open() };
		// (Stage 648) solved under its bottom, at its bench's gap: the gas under its base by how far from the middle, and
		// what sweeps its side the gas that left its base's edge (the field holds the gas under the gap, not beside the
		// side over it; soot_laid takes what each piece lays from it on the way up)
		const double edge_m = g->radius_outside(0.0) * 1e-2;
		if (const auto share = [&](double along) { return flame_field::soot_under(make_of(x).kind, set, std::min(along, edge_m), v->glassware == "crucible" ? flame_field::CRUCIBLE : flame_field::GAUZE); }; share(0.0) > 0.0 || share(0.02) > 0.0 || share(0.05) > 0.0) {
			const std::vector<walls::Ring> shape = rings_now(*v, g); // (Stage 591: as its wall stands)
			std::vector<double> heights;
			for (size_t k = 1; k < shape.size(); ++k) {
				heights.push_back(shape[k].to * 1e-2);
			}
			rates = flame::soot_laid(*f, *g, heights, heated_k(x), share);
			// (Stage 591) and at its wall's knots: where on its wet and dry walls the soot it lays lies
			std::vector<double> tops;
			for (size_t j = 0; j < walls::KNOTS; ++j) {
				tops.push_back(walls::knot_from(*g, j + 1) * 1e-2);
			}
			std::vector<double> at = flame::soot_laid(*f, *g, tops, heated_k(x), share);
			at.erase(at.begin()); // (the floor's)
			auto &laid_at = items[static_cast<size_t>(x.under)].laid_at;
			const auto graphite = chem::builtin::graphite.index;
			const auto row = std::find_if(laid_at.begin(), laid_at.end(), [&](const auto &l) { return l.first == graphite; });
			if (row != laid_at.end()) {
				row->second = std::move(at);
			} else {
				laid_at.emplace_back(graphite, std::move(at));
			}
		}
	}
	std::vector<EdgeId> laid(v != nullptr ? v->rings.size() : 0), stray;
	for (const int32_t at : w.edges_of(x.cell)) {
		const Edge &e = w.edges()[static_cast<size_t>(at)];
		if (!e.open || !(e.b == x.cell) || e.phases != PHASES_NONE || e.feeds || e.conductance != 0.0 || at == x.heats.index || at == x.gas.plume.index || at == x.gas.radiates.index || at == x.gas.air.index) {
			continue;
		}
		size_t ring = 0;
		while (ring < laid.size() && !(v->rings[ring] == e.a)) {
			++ring;
		}
		(ring < laid.size() ? laid[ring] : stray.emplace_back()) = EdgeId{ at };
	}
	for (const EdgeId e : stray) { // (of a vessel taken from it)
		w.disconnect(e);
	}
	// said as it begins on clean glass: no soot on its rings yet, and none being laid
	if (std::any_of(rates.begin(), rates.end(), [](double r) { return r > 0.0; }) && std::none_of(laid.begin(), laid.end(), [&](EdgeId e) { return e.index >= 0 && w.edges()[static_cast<size_t>(e.index)].soot > 0.0; })) {
		const auto graphite = static_cast<size_t>(chem::builtin::graphite.index);
		if (std::none_of(v->rings.begin(), v->rings.end(), [&](CellId c) { return w.snapshot_cell(c).amount[graphite] > 0; })) {
			note(Notice::Event, v->id, x.id + "'s yellow flame blackens " + v->id + " with soot: open its collar, and it burns blue and lays none");
		}
	}
	constexpr double CARBON_KG_MOL = 0.012011;
	for (size_t k = 0; k < laid.size(); ++k) {
		const double mol_s = k < rates.size() ? rates[k] / CARBON_KG_MOL : 0.0;
		if (laid[k].index < 0 && (!(mol_s > 0.0) || w.connect(v->rings[k], x.cell, PHASES_NONE, &laid[k], 0.0) != Refusal::None)) {
			continue;
		}
		if (w.edges()[static_cast<size_t>(laid[k].index)].soot != mol_s) {
			w.set_soot(laid[k], mol_s);
		}
	}
}

auto Lab::Impl::heat_walls(Item &x, double wet_w_k, double dry_w_k) -> void {
	World &w = world();
	const Item *v = x.under >= 0 ? &items[static_cast<size_t>(x.under)] : nullptr;
	const bool has_walls = v != nullptr && v->rings.size() == 3;
	const CellId from = flame_cell(x);
	const std::array<EdgeId *, 2> edge{ &x.heats_wet, &x.heats_dry };
	const std::array<double, 2> want{ has_walls ? wet_w_k : 0.0, has_walls ? dry_w_k : 0.0 };
	if (!(wet_w_k > 0.0) && !(dry_w_k > 0.0)) {
		x.covers = {}; // (its flame off its walls: what it stood over set again as it heats, set_burner)
	}
	for (size_t k = 0; k < 2; ++k) {
		EdgeId &e = *edge[k];
		const bool open = e.index >= 0 && static_cast<size_t>(e.index) < w.edges().size() && w.edges()[static_cast<size_t>(e.index)].open;
		// (its own while it runs from its flame to that wall: else dropped, and made again where it is wanted)
		const bool right = open && has_walls && w.edges()[static_cast<size_t>(e.index)].a == v->rings[k + 1] && w.edges()[static_cast<size_t>(e.index)].b == from;
		if (open && (!right || !(want[k] > 0.0))) {
			w.disconnect(e);
		}
		if (!(want[k] > 0.0)) {
			e = EdgeId{};
			continue;
		}
		if (!right) {
			e = EdgeId{};
			if (w.connect(v->rings[k + 1], from, PHASES_NONE, &e, want[k]) != Refusal::None) {
				e = EdgeId{};
			}
		} else if (w.edges()[static_cast<size_t>(e.index)].conductance != want[k]) {
			w.set_conductance(e, want[k]);
		}
	}
}

// (Stage 565) a gas burner's make: a cartridge's (Stage 595: a Meker's) where it is one, else a Bunsen's (a save's from before has none)
auto Lab::Impl::make_of(const Item &x) const -> const flame::Bunsen & {
	const flame::Bunsen *b = x.gas.make.empty() ? nullptr : flame::gas_burner(x.gas.make);
	return b != nullptr ? *b : flame::bunsen();
}

auto Lab::Impl::fuel_of(const Item &x) const -> SpeciesId {
	if (x.gas.make.empty()) {
		return chem::builtin::methane;
	}
	const SpeciesId s = flame::fuel_gas(table(), make_of(x).fuel);
	return s.index >= 0 ? s : chem::builtin::methane;
}

// what it burns at `valve`: its make's at its main's pressure; a cartridge's, a jet's at its can's pressure over the
// room's (the square root of it), its fuel's vapour over its liquid, so it falls as its can cools and as it empties
auto Lab::Impl::gas_of(const Item &x, double valve) const -> flame::Gas {
	if (!x.safety.open()) {
		return {}; // (Stage 608) its flame-failure valve shut: its button not held, its tip not holding it
	}
	const flame::Bunsen &b = make_of(x);
	flame::Gas g = flame::gas_at(b, valve, x.air_open(), x.gas.ml_min);
	if (b.rated_pa > 0.0 && g.mol_s > 0.0) {
		const Thermal t = thermal_state(table(), world().snapshot_cell(x.gas.main), &world().meta(x.gas.main));
		g.mol_s *= flame::jet_share(b, t.defined ? t.pressure - world().room_pressure() : 0.0);
	}
	return g;
}

auto Lab::Impl::set_burner(Item &x) -> void {
	if (!x.gas.on || x.retired) {
		return;
	}
	World &w = world();
	const auto open = [&](EdgeId e) { return e.index >= 0 && static_cast<size_t>(e.index) < w.edges().size() && w.edges()[static_cast<size_t>(e.index)].open; };
	if (!open(x.gas.feed) || !open(x.gas.air) || !open(x.gas.plume) || !open(x.gas.radiates)) {
		return; // (frozen in the trash)
	}
	const auto set_if = [&](EdgeId e, double conductance) {
		if (w.edges()[static_cast<size_t>(e.index)].conductance != conductance) {
			w.set_conductance(e, conductance);
		}
	};
	const bool burns = knob_on(x, knobs::Knob::BurnerGas);
	hold_flame(x); // (Stage 531)
	const bool out = x.gas.stands == Item::OUT, in_barrel = x.gas.stands == Item::IN_BARREL;
	const uint16_t off = w.meta(x.cell).off, want = static_cast<uint16_t>((off & ~process_bit(Process::Reaction)) | (out ? process_bit(Process::Reaction) : 0));
	if (off != want) {
		w.set_off(x.cell, want); // (out: its gas passes its zone unburnt, to the room's air)
	}
	// its edge to the vessel over it, led from what heats it
	if (x.under >= 0 && open(x.heats)) {
		const Edge &e = w.edges()[static_cast<size_t>(x.heats.index)];
		const CellId from = flame_cell(x);
		if (!(e.b == from)) {
			const CellId over = e.a;
			w.disconnect(x.heats);
			if (w.connect(over, from, PHASES_NONE, &x.heats, 0.0) != Refusal::None) {
				x.heats = EdgeId{};
			}
		}
	}
	const bool over = x.under >= 0 && open(x.heats);
	const flame::Bunsen &b = make_of(x);
	const flame::Gas gas = gas_of(x, burns ? x.valve : 0.0);
	const double j_mol = flame::burnt_j_mol(table(), fuel_of(x));
	if (w.edges()[static_cast<size_t>(x.gas.feed.index)].feed != gas.mol_s) {
		w.set_feed(x.gas.feed, gas.mol_s, x.gas.air);
	}
	const double air_k = kelvin(air), room_k = w.meta(room).reservoir_temperature;
	if (!(gas.mol_s > 0.0) || out) {
		heat_walls(x, 0.0, 0.0);
		// no flame: what stands in it comes to the air's temperature, as fast as its least gas would carry its heat away
		const flame::Gas least = flame::gas_at(b, 1e-9, 1e-9, x.gas.ml_min);
		set_if(x.gas.plume, least.mol_s * j_mol / (b.adiabatic_k - T0));
		set_if(x.gas.radiates, 0.0);
		if (over) {
			set_if(x.heats, burns ? 0.0 : x.full * x.valve);
		}
		lay_soot(x, nullptr);
		return;
	}
	flame::Flame f = flame::burnt(b, gas, j_mol, in_barrel ? 0.0 : shimmer::bunsen_light(x.air_open()), air_k, b.gap);
	f.absorbs = in_barrel ? 0.0 : flame::absorbs_per_m(table(), fuel_of(x), b.air_per_mol, f.kelvin); // (Stage 946: its glow on what it meets)
	const double light = f.radiant * f.released_w / (f.kelvin - room_k);
	// (Stage 531: burning at its jet, what its barrel leaves of its burnt gas's heat is at its mouth, none of its light;
	// the barrel's share goes to the room's air with its plume's)
	const double left = in_barrel ? flame::left_by_barrel(f, air_k) : 1.0;
	double into = 0.0, plume = f.carries_w_k; // W/K, from the flame to what stands over it and to the air
	if (over) {
		const Item &v = items[static_cast<size_t>(x.under)];
		const glass::Vessel *g = glass::find(v.glassware, v.nominal_ml);
		const double m2 = reached_m2(f, v);
		const double mouth_k = air_k + left * (f.kelvin - air_k);
		std::array<double, 3> share{ 1.0, 0.0, 0.0 };
		// what of the flame reaches the vessel, and how it is shared, with its wall at `wall_k`
		const auto reach = [&](double wall_k) {
			// (H10 off: its gas leaves at the temperature of what it heats)
			const double over_wall = in_barrel ? std::max((mouth_k - wall_k) / (f.kelvin - wall_k), 0.0) : 1.0;
			into = over_wall * f.carries_w_k * (knob_on(x, knobs::Knob::BurnerExhaust) ? flame::taken_share(f, m2, wall_k) : 1.0);
			plume = std::max(f.carries_w_k - into * (f.kelvin - wall_k) / (f.kelvin - air_k), 0.0);
			if (!knob_on(x, knobs::Knob::BurnerLosses)) {
				into += plume + light; // (H9 off: those two held off, set_knobs' masks)
			}
			// (Stage 946) shared over what it reaches: its floor (its base and its side up to its floor's top), its wet
			// wall, its dry wall, as each takes of the flame climbing it (a test tube takes most of a flame along its side)
			share = { 1.0, 0.0, 0.0 };
			if (g != nullptr && v.rings.size() == 3) {
				const std::vector<walls::Ring> shape = rings_now(v, g);
				const std::vector<double> band = flame::taken_by(f, *g, { shape[0].to * 1e-2, shape[1].to * 1e-2 }, wall_k);
				for (size_t k = 0; k < 3 && k < band.size(); ++k) {
					share[k] = band[k];
				}
			}
		};
		// (Stage 946) those shares fall as the wall warms: taken at its temperature as the step begins, a long step's
		// flame gave a warming wall too much (an empty flask a minute over the burner 0.12 K hot in guided steps, 0.04 at
		// 1/10 s). Taken at its temperature halfway through the step, foretold from the step's start: its net heat as
		// it now stands (the flame's at its start's shares, and every other link's) over its capacity, for half the step.
		// Nothing kept from the step before; a wall standing steady is taken as it stands; never past the flame's
		reach(heated_k(x));
		const double wall_k = [&] {
			const double start = heated_k(x);
			const CellId cell = v.rings.empty() || !knob_on(v, knobs::Knob::WallCapacity) ? lowest_cell(v) : v.rings.front();
			const Thermal th = chem::thermal_state(table(), w.snapshot_cell(cell), &w.meta(cell));
			const double flame_k = kelvin(flame_cell(x));
			if (!th.defined || !(th.heat_capacity > 0.0) || !(flame_k > start)) {
				return start;
			}
			double net = into * share[0] * (flame_k - start);
			for (const int32_t k : w.edges_of(cell)) {
				const Edge &e = w.edges()[static_cast<size_t>(k)];
				if (!e.open || !(e.conductance > 0.0) || k == x.heats.index) {
					continue;
				}
				const double there = kelvin(e.a == cell ? e.b : e.a);
				net += there > 0.0 ? e.conductance * (there - start) : 0.0;
			}
			const double middle = start + 0.5 * chem::ticks_seconds(static_cast<int64_t>(sim->step_ticks())) * net / th.heat_capacity;
			return std::clamp(middle, std::min(start, air_k), flame_k);
		}();
		reach(wall_k);
		set_if(x.heats, into * share[0]);
		heat_walls(x, into * share[1], into * share[2]);
		x.covers = {};
		if (g != nullptr && v.rings.size() == 3) { // (what of its outside stands in the flame's gases)
			const std::vector<walls::Ring> shape = rings_now(v, g);
			const std::vector<double> c = flame::covered_by(f, *g, { shape[0].to * 1e-2, shape[1].to * 1e-2 });
			for (size_t k = 0; k < 3 && k < c.size(); ++k) {
				x.covers[k] = c[k];
			}
		}
	} else {
		heat_walls(x, 0.0, 0.0);
	}
	set_if(x.gas.plume, plume);
	set_if(x.gas.radiates, light);
	lay_soot(x, &f);
}

// (Stage 538, GAME_SPEC §11 "Soot") its soot burns off where its wall is hot, in the room's air: the share of a ring's gone
// a second (Edge::burnt), along the ring's face to the room (Stage 441). Less than a ten-millionth a second (a third of a
// year) is none: a wall under some 350 C keeps its soot. Said as it first goes in hours (some 490 C). (Stage 591) A wall
// cell's by its knots: each at the profile's temperature there, the cell's share the mean of its knots' by what lies at
// each (so a crucible's hot foot burns clean while its cool rim keeps its black), each knot's kept (`burnt_at`) for
// what burns off to come off where it burns (follow_knots)
auto Lab::Impl::burn_soot_off(Item &x) -> void {
	constexpr double KEEPS_K = 600.0, LEAST_PER_S = 1e-7, SAID_PER_S = 1e-4;
	World &w = world();
	double was = 0.0, now = 0.0; // (its fastest ring's)
	double oxygen_pa = -1.0;
	const auto rate = [&](double wall_k) {
		if (!(wall_k > KEEPS_K)) {
			return 0.0;
		}
		if (oxygen_pa < 0.0) {
			double gas = 0.0;
			w.snapshot_cell(air).amount.each([&](size_t s, int64_t n) { gas += table().species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas ? static_cast<double>(n) : 0.0; });
			oxygen_pa = gas > 0.0 ? 101325.0 * static_cast<double>(w.amount(air, chem::builtin::oxygen).quanta) / gas : 0.0;
		}
		const double per_s = oxygen_pa > 0.0 ? flame::soot_burnt_per_s(wall_k, oxygen_pa) : 0.0;
		return per_s >= LEAST_PER_S ? per_s : 0.0;
	};
	const glass::Vessel *g = x.rings.size() == 3 && x.profile.length() > 0.0 ? glass::find(x.glassware, x.nominal_ml) : nullptr;
	x.burnt_at.clear();
	for (size_t k = 0; k < x.rings.size(); ++k) {
		double per_s = 0.0;
		if (w.amount(x.rings[k], chem::builtin::graphite).quanta > 0) {
			find_room_faces(x);
			if (g != nullptr && k > 0) {
				// its knots' rates, each at the profile's temperature at its middle, weighed by the soot lying there
				const std::vector<double> held = knots_held(x, k, chem::builtin::graphite, 1.0);
				x.burnt_at.resize(walls::KNOTS, 0.0);
				for (size_t j = 0; j < held.size(); ++j) {
					if (held[j] > 0.0) {
						const double mid_cm = 0.5 * (walls::knot_from(*g, j) + walls::knot_from(*g, j + 1));
						x.burnt_at[j] = rate(x.profile.at((mid_cm - x.profile_from) * 1e-2));
						per_s += held[j] * x.burnt_at[j];
					}
				}
			} else {
				double wall_k = 0.0;
				w.temperature(x.rings[k], wall_k);
				per_s = rate(wall_k);
			}
		}
		if (k < x.room_faces.size()) {
			const double before = w.edges()[static_cast<size_t>(x.room_faces[k].index)].burnt;
			was = std::max(was, before);
			now = std::max(now, per_s);
			if (before != per_s) {
				w.set_burnt(x.room_faces[k], per_s);
			}
		}
	}
	if (now >= SAID_PER_S && was < SAID_PER_S) {
		note(Notice::Event, x.id, "the soot burns off " + x.id + "'s hot wall");
	}
}

auto Lab::Impl::set_burners() -> void {
	for (Item &x : items) {
		set_burner(x);
	}
}

auto Lab::Impl::burn_soots() -> void {
	// (Stage 591) after the walls' pass: a wall's profile (made again after a load there) says where its soot burns
	for (Item &x : items) {
		if (!x.retired) {
			burn_soot_off(x);
		}
	}
}

// (Stage 608, GAME_SPEC §13, The safety burner) its flame-failure device over a step: its tip in the gas over its mouth
// (its flame's burnt gas, as hot and as fast as its flame; burning in its barrel, what its barrel leaves of that; out, its
// gas's cold stream; none, still air), then its magnet: it takes hold once its tip is past its engaging temperature
// while its button holds the valve open, and lets go under its dropping one
auto Lab::Impl::follow_safety(Item &x, double seconds) -> void {
	if (!x.safety.fitted || !(seconds > 0.0)) {
		return;
	}
	const flame::Safety &s = flame::safety();
	const double air_k = kelvin(air), room_k = world().meta(room).reservoir_temperature;
	const flame::Bunsen &b = make_of(x);
	const flame::Gas gas = gas_of(x, knob_on(x, knobs::Knob::BurnerGas) ? x.valve : 0.0);
	double gas_k = air_k, speed = 0.0;
	if (gas.mol_s > 0.0 && x.gas.stands != Item::OUT) {
		const bool in_barrel = x.gas.stands == Item::IN_BARREL;
		const flame::Flame f = flame::burnt(b, gas, flame::burnt_j_mol(table(), fuel_of(x)), in_barrel ? 0.0 : shimmer::bunsen_light(x.air_open()), air_k, b.gap);
		gas_k = air_k + (in_barrel ? flame::left_by_barrel(f, air_k) : 1.0) * (f.kelvin - air_k);
		speed = f.speed;
	} else if (gas.mol_s > 0.0) {
		constexpr double R = 8.314462618, P = 101325.0, PI_ = 3.14159265358979323846;
		speed = gas.mol_s * (1.0 + gas.air * b.air_per_mol) * R * air_k / P / (0.25 * PI_ * b.bore * b.bore);
	}
	x.safety.tip_k = flame::tip_after(s, x.safety.tip_k, gas_k, speed, room_k, seconds);
	if (x.safety.held && !x.safety.holds && x.safety.tip_k >= s.engage_k) {
		x.safety.holds = true;
		note(Notice::Event, x.id, x.id + "'s thermocouple is hot enough to hold its gas's valve open: its button can be let go");
	} else if (x.safety.holds && x.safety.tip_k < s.drop_k) {
		x.safety.holds = false;
		if (!x.safety.held) {
			x.gas.stands = Item::OUT;
			note(Notice::Warning, x.id, x.id + "'s flame-failure valve shuts its gas: its thermocouple has cooled with no flame on it");
		}
	}
}

auto Lab::Impl::follow_burners() -> void {
	for (Item &x : items) {
		if (!x.gas.on || x.retired) {
			continue;
		}
		const double seconds = sim->flows_seconds();
		const double released = released_w(x.cell);
		x.gas.released_j += released * seconds;
		x.gas.vessel_j += vessel_w(x) * seconds;
		x.gas.plume_j += edge_w(x.gas.plume, x.cell) * seconds;
		x.gas.light_j += edge_w(x.gas.radiates, x.cell) * seconds;
		// (Stage 531) its gas fed from a main that holds some, and less than half of it burned: no oxygen left in the room's
		// air but what comes to it from elsewhere, and its flame is out
		const Edge &feed = world().edges()[static_cast<size_t>(x.gas.feed.index)];
		if (x.gas.stands != Item::OUT && feed.open && feed.feed > 0.0 && seconds > 0.0 && released < 0.5 * feed.feed * flame::burnt_j_mol(table(), fuel_of(x)) && knob_on(x, knobs::Knob::BurnerGas) && world().snapshot_cell(x.gas.main).amount[static_cast<size_t>(fuel_of(x).index)] > 0) {
			x.gas.stands = Item::OUT;
			note(Notice::Warning, x.id, x.id + "'s flame goes out: the room's air has too little oxygen left for it; its gas goes unburnt into the room until it is shut");
		}
		follow_safety(x, seconds); // (Stage 608)
	}
}

} // namespace lab
