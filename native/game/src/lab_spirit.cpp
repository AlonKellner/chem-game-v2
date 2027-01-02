// A spirit burner (GAME_SPEC §13, The spirit burner; §7, Burning in a flame; Stage 124): every flow of its flame a
// process of the step. Its bottle drains into its wick's top at Spalding's rate while it is lit; the zone's heat boils
// the fuel there and its vapour passes into the zone, which draws the room's air by diffusion and burns it by the gas
// law; its plume carries heat into the room's air, its light a share of what it burns to the room, and the vessel over
// it takes its share of the burnt gas's heat by a gas burner's law (Stage 1096). A match is power into the zone from the mains for a second.
#include "lab_impl.hpp"
#include "lab/walls.hpp"
#include "chem/builtin_ids.hpp"

namespace lab {

auto Lab::Impl::spirit_heat_j_mol() const -> double {
	const SpeciesTable &t = table();
	return -(2.0 * t.species(builtin::carbon_dioxide).hf + 3.0 * t.species(builtin::steam).hf - t.species(builtin::ethanol).hf - 3.0 * t.species(builtin::oxygen).hf);
}

auto Lab::Impl::plume_cp() const -> double {
	return 0.79 * table().species(builtin::nitrogen).cp + 0.21 * table().species(builtin::oxygen).cp;
}

auto Lab::Impl::spirit_make(const Item &x) const -> const flame::Spirit & {
	const flame::Spirit *s = flame::spirit_of(x.spirit.fuel_name);
	return s != nullptr ? *s : flame::spirit();
}

auto Lab::Impl::spirit_fuel(const Item &x) const -> SpeciesId {
	const SpeciesId s = x.spirit.fuel_name.empty() ? builtin::ethanol : table().find(x.spirit.fuel_name);
	return s.index >= 0 ? s : builtin::ethanol;
}

auto Lab::Impl::spirit_heat_j_mol(const Item &x) const -> double {
	return x.spirit.fuel_name.empty() ? spirit_heat_j_mol() : flame::burnt_j_mol(table(), spirit_fuel(x)); // (ethanol's to its bit)
}

auto Lab::Impl::spirit_wick(const Item &x) const -> double {
	return x.spirit.wick_mm < 0.0 ? 1.0 : flame::wick_share(spirit_make(x), x.spirit.wick_mm);
}

auto Lab::Impl::edge_w(EdgeId e, CellId from) const -> double {
	const StepFlows &flows = sim->flows();
	const std::span<const Edge> edges = world().edges();
	if (e.index < 0 || static_cast<size_t>(e.index) >= edges.size() || !(sim->flows_seconds() > 0.0)) {
		return 0.0;
	}
	const size_t at = static_cast<size_t>(e.index) * PROCESSES;
	int64_t q = 0;
	for (size_t p = 0; p < PROCESSES && at + p < flows.energy.size(); ++p) {
		q += flows.energy[at + p];
	}
	return static_cast<double>(edges[static_cast<size_t>(e.index)].a == from ? q : -q) * JOULE_PER_QUANTUM / sim->flows_seconds();
}

auto Lab::Impl::vessel_w(const Item &burner) const -> double {
	if (burner.under < 0 || static_cast<size_t>(burner.under) >= items.size()) {
		return 0.0;
	}
	const Item &v = items[static_cast<size_t>(burner.under)];
	std::vector<CellId> cells = layers_of(v);
	cells.push_back(v.cell);
	cells.insert(cells.end(), v.rings.begin(), v.rings.end());
	const std::span<const Edge> edges = world().edges();
	const CellId from = flame_cell(burner); // (Stage 514)
	double w = 0.0;
	for (const int32_t e : world().edges_of(from)) {
		const Edge &edge = edges[static_cast<size_t>(e)];
		if (std::find(cells.begin(), cells.end(), edge.a == from ? edge.b : edge.a) != cells.end()) {
			w += edge_w(EdgeId{ e }, from);
		}
	}
	return w;
}

auto Lab::Impl::outside_air(const Item &x) const -> std::array<double, 3> {
	// each ring's loss to the room (its edge's), its convection's share of it: its film's coefficient against its film's and
	// its radiation's together, at its own temperature (outside_of's, Stage 53); its sides' mean temperature by their areas
	if (x.rings.empty() || x.outside.size() != x.rings.size() || x.retired || world().meta(x.cell).frozen) {
		return { 0.0, 0.0, 0.0 };
	}
	const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
	if (g == nullptr) {
		return { 0.0, 0.0, 0.0 };
	}
	const std::vector<walls::Ring> rings = rings_now(x, g); // (Stage 591: as its wall stands)
	const SpeciesDef *wall = nullptr;
	for (size_t s = world().snapshot_cell(x.rings.front()).amount.first(); s < world().snapshot_cell(x.rings.front()).amount.size() && wall == nullptr; s = world().snapshot_cell(x.rings.front()).amount.after(s)) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		wall = def.wall && world().snapshot_cell(x.rings.front()).amount[s] > 0 ? &def : nullptr;
	}
	const double room_k = world().meta(room).reservoir_temperature;
	if (wall == nullptr || rings.size() != x.rings.size() || !(room_k > 0.0)) {
		return { 0.0, 0.0, 0.0 };
	}
	double sides_w = 0.0, floor_w = 0.0, side_k = 0.0, side_cm2 = 0.0;
	for (size_t k = 0; k < rings.size(); ++k) {
		double ring_k = 0.0;
		sim->temperature(x.rings[k], ring_k);
		if (!(ring_k > 0.0)) {
			continue;
		}
		const walls::Ring &r = rings[k];
		const double rad = walls::radiation(walls::emittance(wall->id, ring_k), ring_k, room_k);
		// (Stage 1839: as outside_of has it, none of it by the air where a flame's gas covers it)
		const double bare = k < x.flame_cover.size() ? 1.0 - gridded(x.flame_cover[k], WALL_GRID_SHARE) : 1.0;
		const double side = bare * walls::into_air(g->height * 1e-2, ring_k, room_k), base = bare * walls::under_disc(2.0 * std::sqrt(r.base_cm2 / PI) * 1e-2, ring_k, room_k);
		const double side_cm2_k = std::max(r.outside_cm2 - r.base_cm2, 0.0);
		const double all = side_cm2_k * (side + rad) + r.base_cm2 * (base + rad);
		if (all > 0.0) {
			const double w = edge_w(x.outside[k], x.rings[k]);
			sides_w += w * side_cm2_k * side / all;
			floor_w += w * r.base_cm2 * base / all;
		}
		side_k += side_cm2_k * ring_k;
		side_cm2 += side_cm2_k;
	}
	return { sides_w, floor_w, side_cm2 > 0.0 ? side_k / side_cm2 : 0.0 };
}

auto Lab::Impl::released_w(CellId cell) const -> double {
	const StepFlows &flows = sim->flows();
	double w = 0.0;
	for (size_t k = 0; k < sim->rated().size(); ++k) {
		const int64_t went = flows.extent_of(static_cast<size_t>(cell.index), k);
		if (went == 0) {
			continue;
		}
		double dh = 0.0; // J per mol of its extent, the table's
		for (const Term &t : sim->rated()[k].terms()) {
			dh += static_cast<double>(t.nu) * table().species(t.species).hf;
		}
		w -= static_cast<double>(went) * MOL_PER_QUANTUM * dh / sim->flows_seconds();
	}
	return std::max(w, 0.0);
}

// (Stage 302, GAME_SPEC §13.19, H10 off) a spirit burner's gases leave its zone at the temperature of what it heats: their
// heat over that first, along the edge from its zone to it (Edge::exhaust, Simulation::exchange_gases). What it heats is
// the vessel's floor over it (its edge `heats`); where that vessel's wall holds no heat (H2 off), its column's cell the
// floor's heat passes to (the massless wall's edge from its zone with the most conductance: set_bypass's). In set_knobs,
// after the massless walls' edges are made
auto Lab::Impl::set_exhausts() -> void {
	World &w = world();
	const std::span<const Edge> edges = w.edges();
	for (Item &x : items) {
		if (!x.spirit.on || x.retired || x.spirit.air.index < 0 || !edges[static_cast<size_t>(x.spirit.air.index)].open) {
			continue;
		}
		EdgeId along{};
		if (!knob_on(x, knobs::Knob::BurnerExhaust) && x.under >= 0 && x.heats.index >= 0 && edges[static_cast<size_t>(x.heats.index)].open) {
			along = x.heats;
			const Item &v = items[static_cast<size_t>(x.under)];
			if (v.kind == Kind::Vessel && !knob_on(v, knobs::Knob::WallCapacity)) {
				double most = 0.0;
				for (const EdgeId e : v.bypass) {
					const Edge *b = e.index >= 0 && static_cast<size_t>(e.index) < edges.size() ? &edges[static_cast<size_t>(e.index)] : nullptr;
					if (b != nullptr && b->open && (b->a == x.cell || b->b == x.cell) && b->conductance > most) {
						most = b->conductance;
						along = e;
					}
				}
			}
		}
		if (edges[static_cast<size_t>(x.spirit.air.index)].exhaust != along.index) {
			w.set_exhaust(x.spirit.air, along);
		}
	}
}

auto Lab::Impl::follow_spirits() -> void {
	const StepFlows &flows = sim->flows();
	const std::span<const Edge> edges = world().edges();
	// what crossed an edge over the step, J, out of `from` (every process's)
	const auto out_of = [&](EdgeId e, CellId from) {
		if (e.index < 0 || static_cast<size_t>(e.index) >= edges.size()) {
			return 0.0;
		}
		const size_t at = static_cast<size_t>(e.index) * PROCESSES;
		int64_t q = 0;
		for (size_t p = 0; p < PROCESSES && at + p < flows.energy.size(); ++p) {
			q += flows.energy[at + p];
		}
		return static_cast<double>(edges[static_cast<size_t>(e.index)].a == from ? q : -q) * JOULE_PER_QUANTUM;
	};
	for (Item &x : items) {
		if (!x.spirit.on || x.retired) {
			continue;
		}
		x.spirit.released_j += released_w(x.cell) * sim->flows_seconds();
		// into the vessel over it: along every edge from its zone to a cell of it (its floor's, and a massless wall's, H2 off)
		if (x.under >= 0) {
			const Item &v = items[static_cast<size_t>(x.under)];
			std::vector<CellId> cells = layers_of(v); // (its column's cells and its rings)
			cells.push_back(v.cell);
			cells.insert(cells.end(), v.rings.begin(), v.rings.end());
			for (const int32_t e : world().edges_of(x.cell)) {
				const Edge &edge = edges[static_cast<size_t>(e)];
				if (std::find(cells.begin(), cells.end(), edge.a == x.cell ? edge.b : edge.a) != cells.end()) {
					x.spirit.vessel_j += out_of(EdgeId{ e }, x.cell);
				}
			}
		}
		x.spirit.plume_j += out_of(x.spirit.plume, x.cell);
		x.spirit.light_j += out_of(x.spirit.radiates, x.cell);
	}
}

auto Lab::Impl::spirit_lit(const Item &x) const -> bool {
	return x.spirit.on && !x.spirit.capped && (x.spirit.struck > 0 || kelvin(x.cell) > spirit_make(x).autoignition) && !spirit_starved(x);
}

auto Lab::Impl::spirit_flame_z(const Item &x) const -> double {
	// (Stage 783) its flame over the floor of the vessel it stands in: its outside's top and its wick out of its collar
	if (x.place != Place::In || x.stands_in < 0) {
		return 0.0;
	}
	return spirit_make(x).outside_height + (x.spirit.wick_mm < 0.0 ? spirit_make(x).wick_mm : x.spirit.wick_mm) * 1e-3;
}

auto Lab::Impl::outside_glass(const Item &x) const -> const glass::Vessel * {
	if (!x.glassware.empty()) {
		return glass::find(x.glassware, x.nominal_ml);
	}
	if (x.kind != Kind::Burner || !x.spirit.on) {
		return nullptr;
	}
	// a cylinder of its make's outside (cm, as glass's), made once
	static const glass::Vessel bottle = [] {
		const flame::Spirit &s = flame::spirit();
		const double r = 50.0 * s.outside_diameter, h = 100.0 * s.outside_height;
		glass::Vessel v;
		v.kind = "spirit_burner";
		v.diameter = 2.0 * r;
		v.height = h;
		v.floor = h;
		v.outside = glass::rounded({ glass::Corner{ { 0.0, 0.0 } }, glass::Corner{ { r, 0.0 } }, glass::Corner{ { r, h } } });
		return v;
	}();
	return &bottle;
}

auto Lab::Impl::burner_gas(const Item &x) const -> CellId {
	if (x.place == Place::In && x.stands_in >= 0) {
		const Item &o = items[static_cast<size_t>(x.stands_in)];
		if (!o.retired && o.cell.index >= 0) {
			return o.cell;
		}
	}
	return gas_around(x);
}

auto Lab::Impl::repoint_burners() -> void {
	for (Item &x : items) {
		if (x.retired || !x.spirit.on || x.spirit.air.index < 0) {
			continue;
		}
		// its zone draws the gas it stands in; its plume rises out of an open vessel's mouth into the air over it (a bell
		// jar's, under one), its heat with it
		for (EdgeId *edge : { &x.spirit.air, &x.spirit.plume }) {
			if (edge->index < 0) {
				continue;
			}
			const CellId to = edge == &x.spirit.air ? burner_gas(x) : gas_around(x);
			const Edge e = world().edges()[static_cast<size_t>(edge->index)];
			const CellId was = e.a == x.cell ? e.b : e.a;
			if (!e.open || was == to) {
				continue;
			}
			if (world().disconnect(*edge) != Refusal::None) {
				continue;
			}
			EdgeId moved;
			if (world().connect(x.cell, to, e.phases, &moved, e.conductance) != Refusal::None) {
				world().connect(x.cell, was, e.phases, edge, e.conductance);
				continue;
			}
			if (e.exchange > 0.0) {
				world().set_exchange(moved, e.exchange);
			}
			*edge = moved;
		}
	}
}

auto Lab::Impl::spirit_starved(const Item &x) const -> bool {
	if (x.spirit.air.index < 0) {
		return false;
	}
	const Edge &e = world().edges()[static_cast<size_t>(x.spirit.air.index)];
	if (!e.open) {
		return false;
	}
	const CellId drawn = e.a == x.cell ? e.b : e.a;
	// its fuel: its liquid's vapour, the table's gas of which it is the liquid
	const SpeciesId liquid = spirit_fuel(x);
	auto known = fuels_known.find(liquid.index);
	if (known == fuels_known.end()) {
		std::pair<bool, flame::Fuel> f{ false, {} };
		for (int32_t s = 0; s < table().species_count() && !f.first; ++s) {
			if (table().liquid_of(SpeciesId{ s }).index == liquid.index) {
				f.first = flame::fuel_of(table(), SpeciesId{ s }, f.second);
			}
		}
		known = fuels_known.emplace(liquid.index, f).first;
	}
	if (!known->second.first) {
		return false;
	}
	if (!(critical_known > 0.0)) {
		critical_known = flame::critical_k(table());
	}
	std::vector<double> share;
	if (!world().gas_at(drawn, world().snapshot_cell(drawn), spirit_flame_z(x), share)) {
		return false;
	}
	return flame::adiabatic_k(table(), known->second.second, share, kelvin(drawn)) < critical_known;
}

auto Lab::Impl::set_spirits() -> void {
	const double room_k = world().meta(room).reservoir_temperature;
	std::span<const Edge> edges = world().edges(); // (read again after wash_walls: it may add an edge, and they move)
	const auto set_if = [&](EdgeId e, double conductance) {
		if (e.index >= 0 && edges[static_cast<size_t>(e.index)].open && edges[static_cast<size_t>(e.index)].conductance != conductance) {
			world().set_conductance(e, conductance);
		}
	};
	for (Item &x : items) {
		if (!x.spirit.on || x.retired) {
			continue;
		}
		const flame::Spirit &s = spirit_make(x); // (Stage 587: its fuel's)
		const SpeciesDef &fuel = table().species(spirit_fuel(x));
		const double kg_mol = static_cast<double>(table().molar_mass_ug(spirit_fuel(x))) * 1e-9;
		const double zone = kelvin(x.cell);
		const bool lit = spirit_lit(x);
		// the wick: Spalding's rate while it is lit, at the bottle's liquid's own volume
		const double kg_s = lit ? flame::wick_kg_s(s) * spirit_wick(x) : 0.0; // (Stage 587: by its wick's height)
		const double m3_s = kg_s / kg_mol * molar_volume_at(table(), fuel, kelvin(x.spirit.fuel));
		if (x.spirit.feed.index >= 0 && edges[static_cast<size_t>(x.spirit.feed.index)].rate != m3_s) {
			drain_set(world().set_drain(x.spirit.feed, m3_s, 0.0));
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
		// the vessel over it (Stage 1096), by a gas burner's law (set_burner's): of the heat its burnt gas carries over the
		// wall's temperature, the share the floor and walls its gas washes take, along its edge to its floor; its plume
		// carries that much less. (H10 off: all of it, its gas leaving at the wall's temperature)
		double into = 0.0, plume = s.plume_mol_s * plume_cp();
		const bool over = x.under >= 0 && x.heats.index >= 0 && edges[static_cast<size_t>(x.heats.index)].open;
		if (over && kg_s > 0.0) {
			const double air_k = kelvin(air), wall_k = heated_k(x);
			const flame::Flame f = flame::burnt(s, kg_s / kg_mol, flame::burnt_j_mol(table(), flame::fuel_gas(table(), s.fuel)), x.spirit.radiant_fraction, air_k);
			if (f.kelvin > wall_k) {
				const double share = knob_on(x, knobs::Knob::BurnerExhaust) ? flame::taken_share(f, reached_m2(f, items[static_cast<size_t>(x.under)]), wall_k) : 1.0;
				double drawn_w = 0.0;
				into = wash_walls(items[static_cast<size_t>(x.under)], x.cell, &f, share * f.carries_w_k, wall_k, &drawn_w); // (Stage 1839)
				edges = world().edges();
				plume *= std::max(1.0 - drawn_w / (f.carries_w_k * (f.kelvin - air_k)), 0.0);
			}
			if (!(f.kelvin > wall_k)) {
				wash_walls(items[static_cast<size_t>(x.under)], x.cell, nullptr, 0.0, 0.0);
				edges = world().edges();
			}
		}
		if (over && !(kg_s > 0.0)) {
			wash_walls(items[static_cast<size_t>(x.under)], x.cell, nullptr, 0.0, 0.0);
			edges = world().edges();
		}
		set_if(x.spirit.plume, plume);
		if (over) {
			// (Stage 271, H9 off) with its plume's and its light's conductances, held off where they lead (set_knobs' masks)
			set_if(x.heats, into + (knob_on(x, knobs::Knob::BurnerLosses) ? 0.0 : plume + light));
		}
	}
}

} // namespace lab
