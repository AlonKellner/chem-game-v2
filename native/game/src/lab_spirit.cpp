// A spirit burner (GAME_SPEC §13, The spirit burner; §7, Burning in a flame; Stage 124): every flow of its flame a
// process of the step. Its bottle drains into its wick's top at Spalding's rate while it is lit; the zone's heat boils
// the fuel there and its vapour passes into the zone, which draws the room's air by diffusion and burns it by the gas
// law; its plume carries heat into the room's air, its light a share of what it burns to the room, and the vessel over
// it takes Sibulkin's stagnation-point heat. A match is power into the zone from the mains for a second.
#include "lab_impl.hpp"

namespace lab {

auto Lab::Impl::spirit_heat_j_mol() const -> double {
	const SpeciesTable &t = table();
	return -(2.0 * t.species(builtin::carbon_dioxide).hf + 3.0 * t.species(builtin::steam).hf - t.species(builtin::ethanol).hf - 3.0 * t.species(builtin::oxygen).hf);
}

auto Lab::Impl::released_w(CellId cell) const -> double {
	const StepFlows &flows = sim->flows();
	double w = 0.0;
	for (size_t k = 0; k < sim->rated().size(); ++k) {
		const size_t slot = static_cast<size_t>(cell.index) * flows.reactions + k;
		if (flows.reactions == 0 || slot >= flows.extent.size() || flows.extent[slot] == 0) {
			continue;
		}
		double dh = 0.0; // J per mol of its extent, the table's
		for (const Term &t : sim->rated()[k].terms()) {
			dh += static_cast<double>(t.nu) * table().species(t.species).hf;
		}
		w -= static_cast<double>(flows.extent[slot]) * MOL_PER_QUANTUM * dh / sim->flows_seconds();
	}
	return std::max(w, 0.0);
}

auto Lab::Impl::spirit_lit(const Item &x) const -> bool {
	return x.spirit.on && !x.spirit.capped && (x.spirit.struck > 0 || kelvin(x.cell) > flame::spirit().autoignition);
}

auto Lab::Impl::set_spirits() -> void {
	const flame::Spirit &s = flame::spirit();
	const double room_k = world().meta(room).reservoir_temperature;
	const SpeciesDef &fuel = table().species(builtin::ethanol);
	const double kg_mol = static_cast<double>(table().molar_mass_ug(builtin::ethanol)) * 1e-9;
	const std::span<const Edge> edges = world().edges();
	const auto set_if = [&](EdgeId e, double conductance) {
		if (e.index >= 0 && edges[static_cast<size_t>(e.index)].open && edges[static_cast<size_t>(e.index)].conductance != conductance) {
			world().set_conductance(e, conductance);
		}
	};
	for (Item &x : items) {
		if (!x.spirit.on || x.retired) {
			continue;
		}
		const double zone = kelvin(x.cell);
		const bool lit = spirit_lit(x);
		// the wick: Spalding's rate while it is lit, at the bottle's liquid's own volume
		const double kg_s = lit ? flame::wick_kg_s(s) : 0.0;
		const double m3_s = kg_s / kg_mol * molar_volume_at(table(), fuel, kelvin(x.spirit.fuel));
		if (x.spirit.feed.index >= 0 && edges[static_cast<size_t>(x.spirit.feed.index)].rate != m3_s) {
			world().set_drain(x.spirit.feed, m3_s, 0.0);
		}
		// the match: its power for what is left of its seconds (its whole energy, whatever the steps)
		const int64_t step = sim->step_ticks();
		const double power = x.spirit.struck > 0 ? s.match_w * std::min(1.0, static_cast<double>(x.spirit.struck) / static_cast<double>(step)) : 0.0;
		if (x.spirit.match.index >= 0 && edges[static_cast<size_t>(x.spirit.match.index)].power != power) {
			world().set_power(x.spirit.match, power);
		}
		x.spirit.struck = std::max<int64_t>(0, x.spirit.struck - step);
		// its light: its radiant fraction of the heat its burning released over the last step
		const double light = zone > room_k + 1.0 ? x.spirit.radiant_fraction * released_w(x.cell) / (zone - room_k) : 0.0;
		set_if(x.spirit.radiates, light);
		// the vessel over it: Sibulkin's law, from its zone to the cell its edge joins (its floor); (Stage 271, H9 off)
		// with its plume's and its light's conductances, held off where they lead (set_knobs' masks)
		if (x.under >= 0 && x.heats.index >= 0 && edges[static_cast<size_t>(x.heats.index)].open) {
			const Edge &e = edges[static_cast<size_t>(x.heats.index)];
			const CellId floor = e.a == x.cell ? e.b : e.a;
			const double plume = !knob_on(x, knobs::Knob::BurnerLosses) && x.spirit.plume.index >= 0 ? edges[static_cast<size_t>(x.spirit.plume.index)].conductance + light : 0.0;
			set_if(x.heats, flame::to_floor_w_k(s, zone, kelvin(floor)) + plume);
		}
	}
}

} // namespace lab
