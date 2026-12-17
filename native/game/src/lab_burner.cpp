// A Bunsen burner (GAME_SPEC §13, The Bunsen burner; §7, A gas burner's flame; Stage 514): its gas from its main at its
// valve, burned in its flame's zone as it comes by the kernel (Simulation::feed_flames), its oxygen the room's air's, its
// carbon dioxide and steam given to it. The heat leaves the zone by three edges whose conductances are set here each step
// from what its burnt gas carries a kelvin: what stands over it takes a share 1 - exp(-UA / C) of that over its own
// temperature, its light its radiant share of what it burns, its plume the rest, so the zone stands at its flame's
// temperature whatever the step's length.
#include "chem/math.hpp"
#include "lab/flame.hpp"
#include "lab/shimmer.hpp"
#include "lab_impl.hpp"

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
	const flame::Bunsen &b = flame::bunsen();
	const flame::Gas gas = flame::gas_at(burns ? x.valve : 0.0, x.air_open(), x.gas.ml_min);
	if (w.edges()[static_cast<size_t>(x.gas.feed.index)].feed != gas.mol_s) {
		w.set_feed(x.gas.feed, gas.mol_s, x.gas.air);
	}
	const double air_k = kelvin(air), room_k = w.meta(room).reservoir_temperature;
	if (!(gas.mol_s > 0.0)) {
		// no flame: what stands in it comes to the air's temperature, as fast as its least gas would carry its heat away
		const flame::Gas least = flame::gas_at(1e-9, 1e-9, x.gas.ml_min);
		set_if(x.gas.plume, least.mol_s * flame::methane_j_mol(table()) / (b.adiabatic_k - T0));
		set_if(x.gas.radiates, 0.0);
		if (over) {
			set_if(x.heats, burns ? 0.0 : x.full * x.valve);
		}
		return;
	}
	const flame::Flame f = flame::burnt(gas, flame::methane_j_mol(table()), shimmer::bunsen_light(x.air_open()), air_k, b.bore, b.gap);
	const double light = f.radiant * f.released_w / (f.kelvin - room_k);
	double into = 0.0, plume = f.carries_w_k; // W/K, from the flame to what stands over it and to the air
	if (over) {
		const Item &v = items[static_cast<size_t>(x.under)];
		const double wall_k = heated_k(x);
		const glass::Vessel *g = glass::find(v.glassware, v.nominal_ml);
		const double radius = chem::portable::cbrt(std::max(v.nominal_ml, 1.0) * 1e-6 / (2.0 * PI)); // (no glassware: its volume's cylinder, as tall as it is wide)
		const double m2 = g != nullptr ? flame::reached_m2(f, *g) : flame::reached_m2(f, radius, 2.0 * radius);
		// (H10 off: its gas leaves at the temperature of what it heats)
		into = f.carries_w_k * (knob_on(x, knobs::Knob::BurnerExhaust) ? flame::taken_share(f, m2, wall_k) : 1.0);
		plume = std::max(f.carries_w_k - into * (f.kelvin - wall_k) / (f.kelvin - air_k), 0.0);
		if (!knob_on(x, knobs::Knob::BurnerLosses)) {
			into += plume + light; // (H9 off: those two held off, set_knobs' masks)
		}
		set_if(x.heats, into);
	}
	set_if(x.gas.plume, plume);
	set_if(x.gas.radiates, light);
}

auto Lab::Impl::set_burners() -> void {
	for (Item &x : items) {
		set_burner(x);
	}
}

auto Lab::Impl::follow_burners() -> void {
	for (Item &x : items) {
		if (!x.gas.on || x.retired) {
			continue;
		}
		const double seconds = sim->flows_seconds();
		x.gas.released_j += released_w(x.cell) * seconds;
		x.gas.vessel_j += vessel_w(x) * seconds;
		x.gas.plume_j += edge_w(x.gas.plume, x.cell) * seconds;
		x.gas.light_j += edge_w(x.gas.radiates, x.cell) * seconds;
	}
}

} // namespace lab
