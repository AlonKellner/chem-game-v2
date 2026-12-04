// Lab::debug, report, last_taken, digest (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13)
#include "lab_impl.hpp"

namespace lab {

namespace {

// what limits a reaction (GAME_SPEC §13.6), from its kinetics and the cell now
std::string limit_of(const SpeciesTable &table, const World &world, CellId cell, const Reaction &reaction, double a, double kelvin, double rate) {
	const std::span<const Term> terms = reaction.terms();
	const CellState &state = world.snapshot_cell(cell);
	const double rt = GAS_CONSTANT * kelvin;
	if (std::fabs(a) < 1e-3 * rt) {
		return "at equilibrium";
	}
	const bool forward = a > 0.0;
	const Kinetics &k = reaction.kinetics();
	const bool grows = k.law == Kinetics::Law::Surface && reaction.nu(k.in) > 0; // makes its solid: crystals
	// what it would consume either way, used up: forward, or both ways at once, it is short of a reactant
	SpeciesId short_forward, short_backward;
	for (const Term &t : terms) {
		SpeciesId &first = t.nu < 0 ? short_forward : short_backward;
		if (state.amount[static_cast<size_t>(t.species.index)] == 0 && !table.has(first)) {
			first = t.species;
		}
	}
	if (forward && table.has(short_forward)) {
		return "no " + named(table, short_forward) + " left";
	}
	if (!forward && table.has(short_backward)) {
		return table.has(short_forward) ? "no " + named(table, short_forward) + " left" : "would run backwards, but there is no " + named(table, short_backward);
	}
	if (k.law == Kinetics::Law::None) {
		return "it does not run on its own: no rate law";
	}
	if (k.law == Kinetics::Law::Equilibrium) {
		return "fast: held at its equilibrium every step";
	}
	const double s_ratio = a / rt < 700.0 ? std::exp(a / rt) : HUGE_VAL; // the supersaturation, for crystals
	if (grows) {
		const auto in = static_cast<size_t>(k.in.index);
		if (!forward) {
			return text_of("undersaturated (S = %.4f): the crystals dissolve", s_ratio);
		}
		if (state.amount[in] == 0 || state.particles[in] == 0) {
			double liquid = 0.0;
			for (size_t s = 0; s < state.amount.size(); ++s) {
				liquid += table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Liquid ? static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * 0.018015 : 0.0;
			}
			const double born = k.nucleation * liquid * chem::primary_nucleation(k, a / rt); // (Stage 71: or by its barrier)
			return text_of("supersaturated (S = %.4f): no crystals yet, %.3g starting a second", s_ratio, born);
		}
		std::string growing = text_of("supersaturated (S = %.4f): growing on ", s_ratio) + text_of("%.0f crystals", static_cast<double>(state.particles[in]));
		// (Stage 66) stirred, the crystals breed: fragments the turning chips off them grow as crystals of their own
		const double dissipation = dissipation_per_kg(table, state, world.meta(cell).stirring);
		if (k.secondary > 0.0 && dissipation > 0.0) {
			const double kg = static_cast<double>(state.amount[in]) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(k.in)) * 1e-9;
			growing += text_of(", the stirring breeding %.3g more a second", k.secondary * dissipation * kg * std::pow(s_ratio - 1.0, k.secondary_order));
		}
		return growing;
	}
	if (!forward) {
		return text_of("running backwards: %.3g mol/s", -rate);
	}
	const double f = 1.0 - std::exp(-a / rt);
	const double rate_constant = k.prefactor * std::exp(-k.activation / rt);
	if (k.law == Kinetics::Law::FirstOrder) {
		const double tau = 1.0 / (rate_constant * f);
		if (tau > 60.0 && k.activation > 0.0) {
			const double ln = std::log(k.prefactor * 60.0);
			return ln > 0.0 ? text_of("too cold: %.3g mol/s at %.0f C", rate, kelvin - 273.15) + text_of(", fast from about %.0f C", k.activation / (GAS_CONSTANT * ln) - 273.15)
							: text_of("too slow: %.3g mol/s, at any temperature", rate);
		}
		return text_of("fast: half of it goes in %.3g s", 0.6931471805599453 * tau);
	}
	if (k.law == Kinetics::Law::Gas) { // (Stage 108) among the cell's gases: how fast, at its temperature
		const Thermal held = thermal_state(table, state, &world.meta(cell)); // (Stage 101: at its pressure, as the simulation's)
		const double burns = chem::gas_rate(table, state, k, kelvin, held.defined && held.pressure > 0.0 ? held.pressure : world.room_pressure()) * f;
		return text_of("among gases, %.3g mol/s", burns) + text_of(" at %.0f C", kelvin - 273.15) + (burns < 1e-12 ? std::string(": too cold to burn") : std::string());
	}
	if (k.law == Kinetics::Law::Solution) { // (Stage 87) in solution: what its rate goes with, and what catalyses it
		std::string says = text_of("in solution, %.3g mol/kg/s: ", chem::solution_rate(table, state, k, kelvin) * f);
		std::string catalysts;
		for (int32_t o = 0; o < k.order_count; ++o) {
			const RateOrder &order = k.orders[static_cast<size_t>(o)];
			bool named_in_it = false;
			for (const Term &t : terms) {
				named_in_it = named_in_it || t.species == order.species;
			}
			says += (o > 0 ? ", " : "") + text_of("%.3g mol/kg of ", molality(table, state, order.species)) + named(table, order.species) + text_of(" (order %.2g)", order.order);
			catalysts += named_in_it ? std::string() : (catalysts.empty() ? "" : ", ") + named(table, order.species);
		}
		return catalysts.empty() ? says : says + "; catalysed by " + catalysts;
	}
	// the surface law, using up its solid
	const SpeciesDef &solid = table.species(k.in);
	const auto in = static_cast<size_t>(k.in.index);
	const double mol = static_cast<double>(state.amount[in]) * MOL_PER_QUANTUM;
	const double area = 4.835975862049409 * std::cbrt(static_cast<double>(state.particles[in])) * std::pow(mol * solid.molar_volume, 2.0 / 3.0); // m^2
	// which of its two steps holds it back (GAME_SPEC §7): the reaction at the surface, or transport to it
	// (Stage 57: transport by the stirring's own dissipation, Sano's)
	const double dissipation = chem::dissipation_per_kg(table, state, world.meta(cell).stirring);
	// (Stage 111) a gas driver at the cell's pressure
	const Thermal held = thermal_state(table, state, &world.meta(cell));
	const double pressure = held.defined && held.pressure > 0.0 ? held.pressure : world.room_pressure();
	const SurfaceSteps steps = surface_steps(table, state, reaction, kelvin, a, dissipation, &world.meta(cell), pressure);
	const bool by_transport = steps.transported && steps.transport < steps.surface;
	const bool alike = steps.transported && steps.transport < 3.0 * steps.surface && steps.surface < 3.0 * steps.transport;
	std::string says = alike ? "limited by its surface and by transport to it alike: " : by_transport ? "limited by transport to its surface: " : "limited at its surface: ";
	says += text_of("%.3g cm2 of ", area * 1e4) + named(table, k.in);
	if (table.has(k.driver) && table.species(k.driver).phase == Phase::Gas) { // (Stage 111) its partial pressure
		double gas = 0.0;
		for (size_t s = 0; s < state.amount.size(); ++s) {
			gas += table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas ? static_cast<double>(state.amount[s]) : 0.0;
		}
		const double share = gas > 0.0 ? static_cast<double>(state.amount[static_cast<size_t>(k.driver.index)]) / gas : 0.0;
		says += text_of(", %.3g kPa of ", share * pressure / 1000.0) + named(table, k.driver);
	} else if (table.has(k.driver)) {
		says += text_of(", %.3g mol/kg of ", molality(table, state, k.driver)) + named(table, k.driver);
	}
	if (!(dissipation > 0.0) && !(world.meta(cell).mixing > 1.0)) { // (a stirrer just switched on has dissipated nothing yet)
		const double faster = steps.both > 0.0 ? surface_steps(table, state, reaction, kelvin, a, STIRRED_W_KG, &world.meta(cell), pressure).both / steps.both : 1.0;
		says += faster < 1.05 ? std::string("; stirring would hardly speed it") : text_of("; stirring would make it %.1f times faster", faster);
	} else {
		says += "; stirred";
	}
	return says;
}

std::string equation_of(const SpeciesTable &table, const Reaction &reaction) {
	std::string left, right;
	for (const Term &t : reaction.terms()) {
		std::string &side = t.nu < 0 ? left : right;
		const int n = t.nu < 0 ? -t.nu : t.nu;
		side += (side.empty() ? "" : " + ") + (n == 1 ? std::string() : std::to_string(n) + " ") + named(table, t.species);
	}
	return left + " -> " + right;
}

} // namespace

ItemDebug Lab::debug(const std::string &id) const {
	const Impl &m = *impl_;
	const SpeciesTable &table = m.table();
	const World &world = m.world();
	ItemDebug out;
	out.item = id;
	const int i = m.find(id);
	if (i < 0 && m.find_part(id) >= 0) { // a signal part (Stage 28): what it is doing
		out.found = true;
		out.part = true;
		out.facts = m.part_facts(m.parts[static_cast<size_t>(m.find_part(id))]);
		return out;
	}
	if (i < 0 && m.find_binned(id) >= 0) { // in the trash (Stage 34): what it is set to
		out.found = true;
		out.part = true;
		out.facts = m.part_facts(m.binned[static_cast<size_t>(m.find_binned(id))]);
		out.facts.insert(out.facts.begin(), "in the trash: it signals nothing");
		return out;
	}
	if (i < 0 || (!holds_matter(m.items[static_cast<size_t>(i)]) && !m.items[static_cast<size_t>(i)].spirit.on)) { // (Stage 124: a spirit burner's zone)
		return out;
	}
	out.found = true;
	const Item &x = m.items[static_cast<size_t>(i)];
	const CellId cell = x.cell;
	const CellState &state = world.snapshot_cell(cell);
	const CellMeta &meta = world.meta(cell);
	const Thermal thermal = thermal_state(table, state, &meta);
	// its pressure, and its pour (Stage 28)
	if (x.kind == Kind::Vessel) {
		out.facts.push_back(m.sealed(x) ? text_of("sealed: %.1f kPa", thermal.pressure / 1000.0) + text_of(", giving way past %.0f kPa", (m.gives_way(x) + m.world().room_pressure()) / 1000.0)
										: text_of("open to the room: %.1f kPa", m.world().room_pressure() / 1000.0));
		// its liquid's pH, and what sets it (Stage 43)
		if (double p = 0.0; thermal.defined && chem::ph(table, m.sim->speciation(state, meta), thermal.temperature, p)) { // (Stage 161: of its cell's speciation)
			out.facts.push_back(text_of("pH %.2f", p) + text_of(" (Kw %.3g at its temperature)", chem::water_ionisation(table, thermal.temperature)));
		}
		// its column (Stage 47): each layer, from the top
		if (m.layered(x)) {
			ItemView layered;
			m.layers_into(x, layered);
			std::string fact = text_of("layered, %d layers from the top:", static_cast<int>(layered.layers.size()));
			for (const LayerView &l : layered.layers) {
				fact += text_of(" %.2f mL", l.liquid_ml) + text_of(" at %.1f C;", l.celsius);
			}
			out.facts.push_back(fact);
		}
		// its floor and its bubbles (Stage 45)
		if (thermal.defined) {
			ItemView b;
			m.bubbles_into(x, thermal.temperature, b);
			if (b.depth_cm > 0.0 && (b.floor_c > thermal.temperature - 273.15 + 0.05 || b.boiling || b.gas_extinction > 0.0)) {
				std::string fact = text_of("its floor %.1f C (it boils at %.2f C there, ", b.floor_c, b.floor_boils_c) + text_of("under %.1f cm of liquid)", b.depth_cm);
				if (b.boiling) {
					fact += text_of(": bubbles of %.1f mm leave it", b.bubble_mm) + (b.bubbles_surface ? std::string(" and reach the surface") : text_of(" and are gone %.1f mm up, condensing in the cooler liquid", b.bubbles_end_cm * 10.0));
				}
				if (b.gas_extinction > 0.0) {
					fact += "; a gas rises through it in bubbles";
				}
				out.facts.push_back(fact);
			}
		}
		if (x.pours_into >= 0 && x.pour.index >= 0) {
			const double rate = world.edges()[static_cast<size_t>(x.pour.index)].rate * 1e6;
			const std::string into = m.items[static_cast<size_t>(x.pours_into)].id;
			if (x.inverted) {
				const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
				const Fill fill = fill_of(table, state, thermal.temperature, &meta);
				const double head = g != nullptr && fill.defined ? g->head_inverted(fill.condensed * 1e6) : 0.0;
				out.facts.push_back("pours into " + into + text_of(" upside down: its cap %.0f%% open", 100.0 * x.cap) + text_of(" under %.1f cm of liquid", head) + text_of(": %.2f mL/s", rate));
			} else {
				const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
				const Lab::Impl::ByHand p = g != nullptr ? m.by_hand(x, *g) : Lab::Impl::ByHand{};
				out.facts.push_back("pours into " + into + text_of(" held, turned %.0f degrees", p.turn * 180.0 / PI) +
						(p.head_cm > 0.0 ? text_of(", its liquid %.1f mm over the lip", 10.0 * p.head_cm) : std::string(", its liquid not at the lip")) + text_of(": %.2f mL/s", rate));
			}
		}
	}
	out.has_temperature = thermal.defined;
	out.celsius = thermal.temperature - 273.15;
	out.heat_capacity = thermal.heat_capacity;
	// what it holds
	double gas = 0.0, solution = 0.0, liquid = 0.0;
	for (size_t s = 0; s < state.amount.size(); ++s) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		const double n = static_cast<double>(state.amount[s]);
		gas += def.phase == Phase::Gas ? n : 0.0;
		solution += def.phase == Phase::Liquid || def.phase == Phase::Aqueous ? n : 0.0;
		liquid += def.phase == Phase::Liquid ? n : 0.0;
	}
	for (size_t s = 0; s < state.amount.size(); ++s) {
		const SpeciesId sid{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table.species(sid);
		if (state.amount[s] == 0 || def.wall) {
			continue;
		}
		static const char PHASE[] = { 's', 'l', 'g', 'a' };
		SpeciesDebug d;
		d.species = std::string(def.id);
		d.formula = named(table, sid);
		d.phase = PHASE[static_cast<int>(def.phase)];
		const double n = static_cast<double>(state.amount[s]);
		d.mol = n * MOL_PER_QUANTUM;
		d.g = d.mol * static_cast<double>(table.molar_mass_ug(sid)) * 1e-6;
		d.fraction = def.phase == Phase::Gas ? n / gas : def.phase == Phase::Solid ? 1.0 : n / solution;
		d.molality = def.phase == Phase::Aqueous && liquid > 0.0 ? n / (liquid * MOL_PER_QUANTUM * 0.018015) * MOL_PER_QUANTUM : 0.0;
		d.activity = activity(table, state, sid, &meta);
		out.species.push_back(d);
	}
	// its flows in the last step, into it
	const StepFlows &f = m.sim->flows();
	const std::span<const Edge> edges = world.edges();
	static const char *const PROCESS[] = { "reaction", "heat", "drain", "settle", "overflow", "work", "column", "exchange" };
	for (size_t e = 0; e < edges.size() && (e + 1) * PROCESSES <= f.energy.size(); ++e) {
		if (edges[e].a != cell && edges[e].b != cell) {
			continue;
		}
		const double sign = edges[e].b == cell ? 1.0 : -1.0;
		const CellId other = edges[e].a == cell ? edges[e].b : edges[e].a;
		for (size_t p = 0; p < PROCESSES; ++p) {
			const int64_t q = f.energy[e * PROCESSES + p];
			const double g = f.grams[e * PROCESSES + p];
			if (q == 0 && g == 0.0) {
				continue;
			}
			bool poured = false; // a drain that is a pour (Stage 28)
			for (const Item &u : m.items) {
				poured = poured || (u.pours_into >= 0 && u.pour.index == static_cast<int32_t>(e));
			}
			out.flows.push_back(FlowDebug{ world.cell_name(other), poured && p == static_cast<size_t>(Process::Drain) ? "pour" : PROCESS[p],
					sign * static_cast<double>(q) * JOULE_PER_QUANTUM / m.sim->step_seconds(), sign * g / m.sim->step_seconds() });
		}
	}
	// each reaction that names a species it holds
	// (Stage 148) the lab's own, in their order; what the game says of each found by its id (lab/tables.hpp)
	for (const Reaction &reaction : m.reactions()) {
		bool names = false;
		for (const Term &t : reaction.terms()) {
			names = names || state.amount[static_cast<size_t>(t.species.index)] > 0;
		}
		if (!names) {
			continue;
		}
		ReactionDebug d;
		d.id = std::string(reaction.id());
		d.equation = equation_of(table, reaction);
		const ReactionNote *said = reaction_note(reaction);
		d.explain = said != nullptr ? std::string(said->explain) : std::string();
		// the last step's extent: the simulation's rated reactions, then its equilibria
		size_t at = SIZE_MAX;
		for (size_t k = 0; k < m.sim->rated().size(); ++k) {
			at = m.sim->rated()[k].id() == reaction.id() ? k : at;
		}
		for (size_t k = 0; k < m.sim->equilibria().size(); ++k) {
			at = m.sim->equilibria()[k].id() == reaction.id() ? m.sim->rated().size() + k : at;
		}
		const size_t slot = static_cast<size_t>(cell.index) * f.reactions + at;
		if (at != SIZE_MAX && slot < f.extent.size()) {
			d.rate_mol_s = static_cast<double>(f.extent[slot]) * MOL_PER_QUANTUM / m.sim->step_seconds();
		}
		if (!thermal.defined) {
			d.limit = "no temperature to weigh it at";
		} else {
			bool defined = false;
			const double a = affinity(table, state, reaction.terms(), thermal.temperature, defined, &meta);
			d.weighed = defined;
			d.affinity_kj = a / 1000.0;
			if (defined) {
				d.limit = limit_of(table, world, cell, reaction, a, thermal.temperature, d.rate_mol_s);
			} else { // not weighed: still short of a reactant, or with no rate law; else why it cannot be
				bool solute = false;
				for (const Term &t : reaction.terms()) {
					if (d.limit.empty() && t.nu < 0 && state.amount[static_cast<size_t>(t.species.index)] == 0) {
						d.limit = "no " + named(table, t.species) + " left";
					}
					solute = solute || table.species(t.species).phase == Phase::Aqueous;
				}
				if (d.limit.empty()) {
					d.limit = reaction.kinetics().law == Kinetics::Law::None ? "it does not run on its own: no rate law"
							: solute && liquid == 0.0								 ? "it cannot be weighed here: a solute with no liquid to hold it"
																					 : "it cannot be weighed here: a species it names has no thermodynamic data";
				}
			}
		}
		out.reactions.push_back(d);
	}
	return out;
}

std::string Lab::report() const {
	const Impl &m = *impl_;
	const SpeciesTable &table = m.table();
	static const char *const PHASE[] = { "s", "l", "g", "aq" };
	json out;
	out["step"] = step();
	out["seconds"] = seconds_of_ticks(impl_->world().ticks());
	json items = json::array();
	for (const Item &item : m.items) {
		json j;
		j["id"] = item.id;
		if (item.kind == Kind::Burner) {
			j["kind"] = "burner";
			j["place"] = PLACE_NAME[static_cast<int>(item.place)];
			if (item.place == Place::Bench) {
				j["at"] = { item.col, item.row };
			}
			j["valve"] = item.valve;
			j["under"] = item.under >= 0 ? json(m.items[static_cast<size_t>(item.under)].id) : json(nullptr);
			if (item.spirit.on) { // (Stage 124) a spirit burner: its flame and what its bottle holds
				const ItemView v = m.item_view(item, false, false);
				j["spirit"] = true;
				j["lit"] = v.lit;
				j["capped"] = v.capped;
				j["celsius"] = v.celsius;
				double fuel = 0.0;
				for (const SubstanceView &r : v.contents) {
					fuel += r.species == "ethanol" ? r.g : 0.0;
				}
				j["fuel_g"] = fuel;
				items.push_back(j);
				continue;
			}
			j["given_j"] = 0.0 - m.world().energy(item.cell).joule();
			items.push_back(j);
			continue;
		}
		if (item.kind == Kind::Meter) {
			// (Stage 110) a multimeter: where it stands, the truth across its terminals, what it shows
			j["kind"] = "multimeter";
			j["place"] = PLACE_NAME[static_cast<int>(item.place)];
			if (item.place == Place::Bench) {
				j["at"] = { item.col, item.row };
			}
			const std::optional<double> truth = m.meter_volts(item), shown = m.meter_reading(item);
			j["volts"] = truth ? json(*truth) : json(nullptr);
			j["display_v"] = shown ? json(*shown) : json(nullptr);
			const std::optional<double> amps = m.meter_amps(item), shown_a = m.meter_amps_reading(item); // (Stage 151)
			j["amps"] = amps ? json(*amps) : json(nullptr);
			j["display_a"] = shown_a ? json(*shown_a) : json(nullptr);
			items.push_back(j);
			continue;
		}
		if (item.kind == Kind::Led || item.kind == Kind::Resistor) {
			// (Stage 140) an LED or a resistor: where it stands, the current through it
			j["kind"] = item.kind == Kind::Led ? "led" : "resistor";
			j["place"] = PLACE_NAME[static_cast<int>(item.place)];
			if (item.place == Place::Bench) {
				j["at"] = { item.col, item.row };
			}
			const std::optional<double> amps = m.element_amps(item);
			j["amps"] = amps ? json(*amps) : json(nullptr);
			if (item.kind == Kind::Resistor) {
				j["ohms"] = item.ohms;
			}
			items.push_back(j);
			continue;
		}
		if (item.kind == Kind::Supply) {
			// (Stage 151) a supply: its settings, its output as it is, what it reads back
			j["kind"] = "supply";
			j["place"] = PLACE_NAME[static_cast<int>(item.place)];
			if (item.place == Place::Bench) {
				j["at"] = { item.col, item.row };
			}
			double out_v = 0.0, limit = 0.0, now_v = 0.0, now_a = 0.0, read_v = 0.0, read_a = 0.0;
			m.supply_output(item, out_v, limit);
			m.supply_now(item, now_v, now_a);
			m.supply_reading(item, read_v, read_a);
			j["set_volts"] = item.set_volts;
			j["set_amps"] = item.set_amps;
			j["volts"] = now_v;
			j["amps"] = now_a;
			j["display_v"] = read_v;
			j["display_a"] = read_a;
			j["constant_current"] = now_a >= 0.99 * limit; // (its current at its limit: its CC lamp)
			items.push_back(j);
			continue;
		}
		if (item.kind == Kind::Electrode) {
			// (Stage 110) an electrode: its metal, where it stands, its metal's grams
			j["kind"] = "electrode";
			j["material"] = item.material;
			j["place"] = PLACE_NAME[static_cast<int>(item.place)];
			if (item.place == Place::Bench) {
				j["at"] = { item.col, item.row };
			}
			j["in"] = item.place == Place::In && item.stands_in >= 0 ? json(m.items[static_cast<size_t>(item.stands_in)].id) : json(nullptr);
			double grams = 0.0;
			const CellState &cell = m.world().snapshot_cell(item.cell);
			for (size_t s = 0; s < cell.amount.size(); ++s) {
				grams += static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(m.table().molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-6;
			}
			j["metal_g"] = grams;
			items.push_back(j);
			continue;
		}
		if (item.kind == Kind::Balance) {
			// a balance (Stage 50): where it stands, what it is under, its load's conventional mass, its tare, its display
			const ItemView v = m.item_view(item, false, false);
			j["kind"] = "balance";
			j["place"] = PLACE_NAME[static_cast<int>(item.place)];
			if (item.place == Place::Bench) {
				j["at"] = { item.col, item.row };
			}
			j["model"] = item.model;
			j["under"] = item.under >= 0 ? json(m.items[static_cast<size_t>(item.under)].id) : json(nullptr);
			j["gross_g"] = v.gross_g;
			j["tare_g"] = item.tare;
			j["display_g"] = v.display_g ? json(*v.display_g) : json(nullptr);
			items.push_back(j);
			continue;
		}
		if (item.kind == Kind::Spectro) {
			// a spectrophotometer (Stage 55): where it stands, what is in its well, its wavelength, its blank's, what it reads
			const ItemView v = m.item_view(item, false, false);
			j["kind"] = "spectrophotometer";
			j["place"] = PLACE_NAME[static_cast<int>(item.place)];
			if (item.place == Place::Bench) {
				j["at"] = { item.col, item.row };
			}
			j["under"] = item.under >= 0 ? json(m.items[static_cast<size_t>(item.under)].id) : json(nullptr);
			j["nm"] = item.nm;
			j["blank_nm"] = v.blanked ? json(item.blank_nm) : json(nullptr);
			j["absorbance"] = v.absorbance ? json(*v.absorbance) : json(nullptr);
			items.push_back(j);
			continue;
		}
		if (item.kind == Kind::Thermal) {
			// a thermal camera (Stage 48): where it stands, where its frame is, its settings
			const ThermalSettings &t = item.thermal;
			j["kind"] = "thermal";
			j["place"] = PLACE_NAME[static_cast<int>(item.place)];
			if (item.place == Place::Bench) {
				j["at"] = { item.col, item.row };
			}
			j["frame"] = t.frame_room ? json{ { "room", { t.frame_x, t.frame_y } } } : json("home");
			j["settings"] = { { "palette", t.palette }, { "emissivity", t.emissivity }, { "reflected_c", t.reflected_c ? json(*t.reflected_c) : json("room") }, { "markers", t.markers },
				{ "range", t.locked ? "lock" : "auto" }, { "level_c", t.level_c }, { "span_c", t.span_c }, { "gain", t.gain } };
			items.push_back(j);
			continue;
		}
		if (item.kind == Kind::Viewer) {
			// the spectral viewer (Stage 42): where it stands, and where its probe is fixed
			j["kind"] = "viewer";
			j["place"] = PLACE_NAME[static_cast<int>(item.place)];
			if (item.place == Place::Bench) {
				j["at"] = { item.col, item.row };
			}
			j["probe"] = !item.probe_on.empty() ? json{ { "on", item.probe_on }, { "at", { item.probe_u, item.probe_v } } }
						 : item.probe_room		? json{ { "at", { item.probe_u, item.probe_v } } }
												: json("holder");
			items.push_back(j);
			continue;
		}
		j["kind"] = KIND_NAME[static_cast<int>(item.kind)];
		j["place"] = PLACE_NAME[static_cast<int>(item.place)];
		if (item.place == Place::Bench && item.kind != Kind::Tray) {
			j["at"] = { item.col, item.row };
		}
		if (item.kind == Kind::Bag) {
			j["burst"] = item.burst;
			j["capacity_ml"] = item.capacity * 1e6;
		}
		j["submitted"] = item.submitted;
		if (item.slot > 0) {
			j["slot"] = item.slot;
		}
		j["stirred"] = item.stirred;
		j["on"] = item.on >= 0 ? json(m.items[static_cast<size_t>(item.on)].id) : json(nullptr);
		const bool layered = item.kind == Kind::Vessel && m.layered(item); // (Stage 47: as a whole)
		const CellState column = layered ? m.whole(item) : CellState{};
		const double kelvin = layered ? m.kelvin(item) : m.kelvin(item.cell);
		j["celsius"] = kelvin - 273.15;
		const CellState &cell = layered ? column : m.world().snapshot_cell(item.cell);
		const Fill fill = layered ? m.fill(item) : fill_of(table, cell, kelvin, &m.world().open_meta());
		if (layered) {
			int used = 1; // its own cell, and each layer that holds something
			for (const CellId c : m.layers_of(item)) {
				used += m.layered_cell(c) ? 1 : 0;
			}
			j["layers"] = used;
		}
		if (item.kind == Kind::Vessel) { // (Stage 161: of its speciation)
			const std::vector<double> &real = m.speciation(item, cell);
			if (double p = 0.0; chem::ph(table, real, kelvin, p)) {
				j["ph"] = p; // Stage 43
			}
			if (double kappa = 0.0; chem::conductivity(table, real, kelvin, kappa)) {
				j["us_cm"] = kappa * 1e4; // Stage 65
			}
		}
		j["gas_ml"] = fill.gas * 1e6;
		j["condensed_ml"] = fill.condensed * 1e6;
		json contents = json::array();
		for (size_t s = 0; s < cell.amount.size(); ++s) {
			if (cell.amount[s] == 0) {
				continue;
			}
			const SpeciesId id{ static_cast<int32_t>(s) };
			const SpeciesDef &def = table.species(id);
			json row;
			row["species"] = std::string(def.id);
			row["formula"] = std::string(def.formula);
			row["written"] = chem::written(def.formula); // (Stage 63) as a reader writes it: Cu2+, SO4 2-
			row["phase"] = PHASE[static_cast<int>(def.phase)];
			row["wall"] = def.wall;
			row["mol"] = static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM;
			row["g"] = m.grams(item, id);
			if (def.phase == Phase::Solid && !def.wall) {
				row["particles"] = cell.particles[s];
				row["size_um"] = particle_diameter(table, cell, id) * 1e6;
			}
			contents.push_back(row);
		}
		j["contents"] = contents;
		items.push_back(j);
	}
	out["items"] = items;
	json supplies = json::array(); // (Stage 61) what Supplies hold: each a template, and its copies so far
	for (const Impl::Supply &sup : m.supplies) {
		supplies.push_back({ { "id", sup.id }, { "kind", sup.spec.value("kind", "") }, { "copies", sup.copies } });
	}
	out["supplies"] = std::move(supplies);
	json tubings = json::array(); // (Stage 97) the glass tubing laid: a lab with none reports as before
	for (const Impl::Tubing &t : m.tubings) {
		if (t.off) {
			continue;
		}
		const TubingView v = m.tubing_view(t);
		const auto end = [&](const TubingView::End &e) {
			return e.item >= 0 ? json{ { "in", m.items[static_cast<size_t>(e.item)].id }, { "port_cm", e.port_cm } } : json{ { "in", nullptr } };
		};
		json slugs = json::array();
		for (const TubingView::Slug &s : v.slugs) {
			slugs.push_back({ { "to_cm", s.to_cm }, { "liquid", s.liquid }, { "ml", s.ml }, { "celsius", s.celsius }, { "kpa", s.kpa } });
		}
		tubings.push_back({ { "id", v.id }, { "path", v.path }, { "length_cm", v.length_cm }, { "a", end(v.a) }, { "b", end(v.b) }, { "layer", v.layer }, { "liquid_ml", v.liquid_ml }, { "slugs", slugs } });
	}
	if (!tubings.empty()) {
		out["tubings"] = std::move(tubings);
	}

	out["grid"] = { m.cols, m.rows };
	json events = json::array();
	for (const Event &e : m.events) {
		events.push_back({ { "step", e.step }, { "what", e.what }, { "item", e.item } });
	}
	out["events"] = events;
	out["signals"] = m.signals_json(false);
	if (!m.trash.empty()) { // Stage 34
		out["trash"] = m.trash_json(false);
	}
	out["notices"] = m.notices_json(false);
	out["goals"] = m.goals_json(false);
	// the conservation laws, as integers
	const Totals now = totals(table, m.world().snapshot());
	json conserved;
	conserved["unchanged"] = check_C9(m.genesis, m.supplied, m.retired, now).empty();
	conserved["mass_g"] = now.mass.grams();
	conserved["energy_quanta"] = now.energy;
	json elements;
	for (int e = 0; e < table.element_count(); ++e) {
		elements[std::string(table.element(e).symbol)] = now.atoms[static_cast<size_t>(e)];
	}
	conserved["atom_quanta"] = elements;
	// (Stage 61) what it should hold: its start, plus what was supplied to it, less what was retired from it (C9)
	const Totals should = minus(plus(m.genesis, m.supplied), m.retired);
	json expected_elements;
	for (int e = 0; e < table.element_count(); ++e) {
		expected_elements[std::string(table.element(e).symbol)] = should.atoms[static_cast<size_t>(e)];
	}
	conserved["expected"] = { { "atom_quanta", expected_elements }, { "energy_quanta", should.energy }, { "mass_g", should.mass.grams() } };
	conserved["supplied_g"] = m.supplied.mass.grams();
	conserved["retired_g"] = m.retired.mass.grams();
	out["conserved"] = conserved;
	return out.dump();
}

std::string Lab::last_taken() const {
	return impl_->last_taken;
}

std::string Lab::digest() const {
	const Impl &m = *impl_;
	const World &world = m.world();
	Sha256 hash;
	hash.update_u64(world.step());
	if (world.ticks() != static_cast<int64_t>(world.step()) * STEP_TICKS) { // (Stage 115) a clock slowed at some step: a lab of 1/60 s steps digests as before
		hash.update_u64(0x7469636b00000000u);
		hash.update_i64(world.ticks());
	}
	if (m.seed != 0) { // what a hand misses by is drawn from it (Stage 50): a bench without one digests as before
		hash.update_u64(m.seed);
	}
	for (const Item &item : m.items) { // (Stage 82) what is in a flame: a lab with none digests as before
		hash.update(item.lamp.data(), item.lamp.size()); // (Stage 85) a lamp's gas (a burner's: none)
		if (item.owed_m3 != 0.0 || !item.falling.empty()) { // (Stage 174) its drops: a lab with none digests as before
			hash.update("drops", 5);
			hash.update(&item.owed_m3, sizeof item.owed_m3);
			for (const Item::Falling &drop : item.falling) {
				hash.update(&drop.m3, sizeof drop.m3);
				hash.update_i64(drop.left);
				hash.update_i64(drop.lands);
			}
		}
		if (item.oven) {
			hash.update("oven", 4);
		}
		if (item.spirit.on) { // (Stage 124) a spirit burner: its match, its cap (a lab with none digests as before)
			hash.update("spirit", 6);
			hash.update_i64(item.spirit.struck);
			hash.update_u64(item.spirit.capped ? 1u : 0u);
		}
		for (const auto &[el, mol] : item.flame_load) {
			hash.update(el.data(), el.size());
			hash.update_double(mol);
		}
	}
	for (int32_t c = 0; c < world.cell_count(); ++c) {
		const CellState &cell = world.snapshot_cell(CellId{ c });
		// (Stage 118) the species a cell holds, each by its name, its amount and its grains: a species added to the
		// table, which no bench holds, moves no digest (a solid's grains are nought where its amount is, tend_particles)
		int64_t held = 0;
		for (size_t k = 0; k < cell.amount.size(); ++k) {
			held += (cell.amount[k] != 0 || (k < cell.particles.size() && cell.particles[k] != 0)) ? 1 : 0;
		}
		hash.update_i64(held);
		for (size_t k = 0; k < cell.amount.size(); ++k) {
			const int64_t grains = k < cell.particles.size() ? cell.particles[k] : 0;
			if (cell.amount[k] == 0 && grains == 0) {
				continue;
			}
			const std::string_view name = world.species().species(SpeciesId{ static_cast<int32_t>(k) }).id;
			hash.update_u64(name.size());
			hash.update(name.data(), name.size());
			hash.update_i64(cell.amount[k]);
			hash.update_i64(grains);
		}
		hash.update_i64(cell.energy);
		hash.update_double(world.meta(CellId{ c }).mixing);
	}
	for (const Edge &e : world.edges()) {
		hash.update_i64(e.a.index);
		hash.update_i64(e.b.index);
		hash.update_u64(static_cast<uint64_t>(e.phases) | (e.open ? 0x100u : 0u) | (e.drain ? 0x200u : 0u));
		hash.update_double(e.conductance);
		if (e.rate >= 0.0) { // a pour's (Stage 27): a lab without one digests as before
			hash.update_double(e.rate);
		}
		if (e.solids_rate > 0.0 || (e.carried > 0.0 && e.carried < 1.0)) { // a pour by hand's (Stage 31)
			hash.update_double(e.carried);
			hash.update_double(e.solids_rate);
		}
		if (e.power != 0.0) { // a stirrer's work (Stage 32)
			hash.update_double(e.power);
		}
		if (e.convection > 0.0) { // (Stage 111) by buoyancy: a lab with none digests as before
			hash.update("convection", 10);
			hash.update_double(e.convection);
		}
		if (e.exchange > 0.0) { // gas exchanged at a mouth (Stage 50)
			hash.update_double(e.exchange);
		}
		if (e.conduit.count > 0) { // a conduit's pieces (Stage 89; Stage 79's tube)
			for (int k = 0; k < e.conduit.count; ++k) {
				hash.update_double(e.conduit.pieces[static_cast<size_t>(k)].bore);
				hash.update_double(e.conduit.pieces[static_cast<size_t>(k)].length);
			}
			hash.update_double(e.port_a); // (Stage 94: its ports' heights; Stage 79's foot bits were 0 and the top)
			hash.update_double(e.port_b);
		}
	}
	for (const Impl::Tubing &t : m.tubings) { // (Stage 97) glass tubing, and each slug's span: a lab with none digests as before
		hash.update_u64(0x747562696e670000u | (t.off ? 1u : 0u));
		hash.update(t.id.data(), t.id.size());
		for (const tubing::Point &p : t.points) {
			hash.update_double(p.x);
			hash.update_double(p.z);
		}
		for (const CellId c : world.tubes()[static_cast<size_t>(t.tube)].cells) {
			hash.update_double(world.meta(c).volume);
		}
		hash.update_i64(t.a.item);
		hash.update_i64(t.b.item);
		hash.update_double(t.a.port);
		hash.update_double(t.b.port);
		if (t.from >= 0) { // (Stage 98) flexible tubing: the syringes its ends are on
			hash.update_i64(t.from);
			hash.update_i64(t.to);
		}
	}
	for (int c = 0; c < world.cell_count(); ++c) { // (Stage 112) a split vessel's sides: a lab with none digests as before
		const CellMeta &meta = world.meta(CellId{ c });
		if (meta.share > 0.0) {
			hash.update_u64(0x7369646500000000u | static_cast<uint64_t>(c) | (static_cast<uint64_t>(meta.side) << 24) | (meta.held ? 1ull << 28 : 0ull));
			hash.update_double(meta.share);
			if (meta.divider.thickness > 0.0) {
				hash.update_double(meta.divider.thickness);
				hash.update_double(meta.divider.formation);
				hash.update_double(meta.divider.conductivity);
			}
		}
	}
	for (size_t i = 0; i < world.edges().size(); ++i) {
		if (world.edges()[i].side) {
			hash.update_u64(0x7369646565000000u | static_cast<uint64_t>(i));
			hash.update_double(world.edges()[i].age);
		}
	}
	for (int c = 0; c < world.cell_count(); ++c) { // (Stage 88) a sealed vessel's layers at its pressure: a lab with none digests as before
		const CellMeta &meta = world.meta(CellId{ c });
		if (meta.pressed && (meta.over != 0.0 || meta.volume != 0.0 || meta.cushion != 0.0)) {
			hash.update_u64(0x7072657373000000u | static_cast<uint64_t>(c));
			hash.update_double(meta.over);
			hash.update_double(meta.volume);
			hash.update_double(meta.cushion);
		}
	}
	for (const Item &x : m.items) { // a liquid's turning, and what it holds up (Stage 32)
		if (x.swirl > 0.0 || x.suspended > 0.0) {
			hash.update_double(x.swirl);
			hash.update_double(x.suspended);
		}
		if (x.floor_nucleating) { // (Stage 53) its floor nucleating
			hash.update_u64(0x6e75636c00000000u | static_cast<uint64_t>(&x - m.items.data()));
		}
		if (std::isfinite(x.holder_c)) { // a cell holder's temperature (Stage 56): what it will heat to
			hash.update_double(x.holder_c);
		}
		if (x.plunges.index >= 0) { // (Stage 79) a syringe's plunger: where it stands, held toward where
			const Piston &p = world.meta(x.cell).piston;
			hash.update_double(world.piston_volume(x.cell));
			hash.update_u64(p.held ? 1u : 0u);
			hash.update_double(p.target);
		}
	}
	for (const Lab::Impl::Lead &l : m.leads) { // (Stage 110) a lab with none digests as before
		hash.update(l.a.data(), l.a.size());
		hash.update(l.b.data(), l.b.size());
	}
	if (!m.sim->work_remainders().empty()) {
		hash.update_u64(m.sim->work_remainders().size());
		for (const double v : m.sim->work_remainders()) {
			hash.update_double(v);
		}
	}
	// the processes' carried remainders are state too (GAME_SPEC §4.5)
	for (const std::vector<double> *carried : { &m.sim->heat_remainders(), &m.sim->reaction_remainders(), &m.sim->nucleation_remainders() }) {
		hash.update_u64(carried->size());
		for (const double v : *carried) {
			hash.update_double(v);
		}
	}
	if (!m.sim->carried().empty()) { // (Stage 116) what is under a quantum of each flow: a lab carrying none digests as before
		hash.update_u64(0x6361727279000000u | m.sim->carried().size());
		for (const auto &[key, rest] : m.sim->carried()) {
			hash.update_u64(key);
			hash.update_double(rest);
		}
	}
	if (m.guide != STEP_TICKS) { // (Stage 117) the guide's next step: a lab at 1/60 s digests as before
		hash.update_u64(0x6775696465000000u);
		hash.update_i64(m.guide);
	}
	// the signals, once there is a part (§13.3): what they will do is state too
	const auto text = [&hash](const std::string &t) {
		hash.update_u64(t.size());
		hash.update(t.data(), t.size());
	};
	const auto maybe = [&hash](const std::optional<double> &v) {
		hash.update_u64(v ? 1 : 0);
		hash.update_double(v ? *v : 0.0);
	};
	const auto links = [&](const std::vector<Part> &parts, const std::vector<Wire> &wires, const std::vector<Rig> &rigs) {
		for (const Part &p : parts) {
			if (p.kind == PartKind::Circuit) {
				continue; // where parts are kept, as where things stand, is not the world
			}
			text(p.id);
			hash.update_i64(static_cast<int64_t>(p.kind));
			hash.update_u64((p.watching ? 1u : 0u) | (p.own ? 2u : 0u) | (p.out ? 4u : 0u) | (p.ringing ? 8u : 0u));
			text(p.quantity.item);
			text(p.quantity.what);
			text(p.quantity.measure);
			hash.update_i64(p.comparison.op);
			hash.update_double(p.comparison.a);
			hash.update_double(p.comparison.b);
			hash.update_i64(p.preset);
			hash.update_i64(p.left);
			maybe(p.last);
			hash.update_i64(p.rang_at);
			if (p.kind == PartKind::Notice || p.kind == PartKind::Writer) {
				hash.update_i64(p.notice_level); // what it hears, or writes, decides what is signalled
			}
			if (p.kind == PartKind::Notice && (!p.contains.empty() || p.hold != 1 || p.held != 0)) { // Stage 28: a part as before digests as before
				text(p.contains);
				hash.update_i64(p.hold);
				hash.update_i64(p.held);
			}
			if (p.kind == PartKind::Writer && p.writes != 0) {
				hash.update_i64(p.writes);
			}
			if (p.kind == PartKind::Controller) { // a bench without one digests as before (Stage 26)
				for (const double v : { p.target, p.gain, p.tau, p.theta, p.kc, p.ti, p.integral, p.level, p.duty }) {
					hash.update_double(v);
				}
				for (const int64_t v : { static_cast<int64_t>(p.speed), p.period, p.phase, p.on_ticks }) {
					hash.update_i64(v);
				}
				hash.update_u64((p.tuned ? 1u : 0u) | (p.pulse ? 2u : 0u));
			}
		}
		for (const Wire &w : wires) {
			text(w.from);
			text(w.to);
		}
		for (const Rig &r : rigs) {
			text(r.from);
			text(r.item);
			text(r.control);
			hash.update_u64((r.change ? 1u : 0u) | (r.seen ? 2u : 0u) | (r.follow ? 4u : 0u));
			maybe(r.on);
			maybe(r.off);
			maybe(r.any);
		}
	};
	if (!m.parts.empty()) {
		links(m.parts, m.wires, m.rigs);
	}
	// a controller's trial as it runs (Stage 39): what it has read and its copies' own digests; a lab with
	// none digests as before
	for (const Lab::Impl::Trial &t : m.trials) {
		text("trial");
		text(t.part);
		for (const std::vector<double> *v : { &t.t, &t.r }) {
			hash.update_u64(v->size());
			for (const double x : *v) {
				hash.update_double(x);
			}
		}
		for (const double x : { t.distance, t.basis_g, t.basis_cp }) {
			hash.update_double(x);
		}
		hash.update_u64(t.basis_has);
		hash.update_u64(t.again ? 1 : 0);
		text(t.copies[0]->digest());
		text(t.copies[1]->digest());
	}
	// the trash, once it holds something (Stage 34): its order, where each element goes back to, and its
	// parts as they will be restored; a lab with an empty trash digests as before
	if (!m.trash.empty()) {
		text("trash");
		hash.update_u64(m.trash.size());
		for (const Binned &b : m.trash) {
			text(b.id);
			hash.update_u64(b.part ? 1 : 0);
			hash.update_i64(b.col);
			hash.update_i64(b.row);
		}
		hash.update_u64(m.binned.size());
		for (const Part &p : m.binned) { // a part's remembered place: its square, and the circuit it lies in
			text(p.id);
			text(p.in);
			hash.update_i64(p.col);
			hash.update_i64(p.row);
		}
		links(m.binned, m.binned_wires, m.binned_rigs);
	}
	return hash.hex();
}

} // namespace lab
