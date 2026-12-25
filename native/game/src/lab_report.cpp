// Lab::debug, report, last_taken, digest (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13)
#include "lab_impl.hpp"
#include "chem/grades.hpp"
#include "chem/math.hpp"
#include "kinds.hpp"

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
	const double s_ratio = a / rt < 700.0 ? chem::portable::exp(a / rt) : HUGE_VAL; // the supersaturation, for crystals
	if (grows) {
		const auto in = static_cast<size_t>(k.in.index);
		if (!forward) {
			return text_of("undersaturated (S = %.4f): the crystals dissolve", s_ratio);
		}
		if (state.amount[in] == 0 || state.particles[in] == 0) {
			double liquid = 0.0;
			for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
				liquid += table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Liquid ? static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * 0.018015 : 0.0;
			}
			if (k.nucleation > 0.0 && world.ideal(chem::Ideal::Barrier, cell)) {
				return text_of("supersaturated (S = %.4f): no crystals yet, the first at once (no barrier)", s_ratio); // (Stage 270, K3 off)
			}
			const double born = k.nucleation * liquid * chem::primary_nucleation(k, a / rt); // (Stage 71: or by its barrier)
			return text_of("supersaturated (S = %.4f): no crystals yet, %.3g starting a second", s_ratio, born);
		}
		std::string growing = text_of("supersaturated (S = %.4f): growing on ", s_ratio) + text_of("%.0f crystals", static_cast<double>(state.particles[in]));
		// (Stage 66) stirred, the crystals breed: fragments the turning chips off them grow as crystals of their own
		const double dissipation = dissipation_per_kg(table, state, world.meta(cell).stirring);
		if (k.secondary > 0.0 && dissipation > 0.0 && !world.ideal(chem::Ideal::Secondary, cell)) { // (Stage 270: K4 off, none)
			const double kg = static_cast<double>(state.amount[in]) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(k.in)) * 1e-9;
			growing += text_of(", the stirring breeding %.3g more a second", k.secondary * dissipation * kg * chem::portable::pow(s_ratio - 1.0, k.secondary_order));
		}
		return growing;
	}
	if (!forward) {
		return text_of("running backwards: %.3g mol/s", -rate);
	}
	const double f = 1.0 - chem::portable::exp(-a / rt);
	const double rate_constant = k.prefactor * chem::portable::exp(-k.activation / rt);
	if (k.law == Kinetics::Law::FirstOrder) {
		const double helped = chem::catalysis(table, state, reaction); // (Stage 911)
		if (!(helped > 0.0)) {
			return "waits for its catalyst: " + chem::written(table.species(k.driver).formula);
		}
		const double thinned = k.share_order > 0.0 ? chem::portable::pow(chem::own_share(table, state, reaction), k.share_order) : 1.0; // (Stage 1037)
		if (!(thinned > 0.0)) {
			return "all gone";
		}
		const double tau = 1.0 / (rate_constant * f * helped * thinned);
		if (tau > 60.0 && k.activation > 0.0) {
			const double ln = chem::portable::log(k.prefactor * 60.0);
			return ln > 0.0 ? text_of("too cold: %.3g mol/s at %.0f C", rate, kelvin - 273.15) + text_of(", fast from about %.0f C", k.activation / (GAS_CONSTANT * ln) - 273.15)
							: text_of("too slow: %.3g mol/s, at any temperature", rate);
		}
		return text_of("fast: half of it goes in %.3g s", 0.6931471805599453 * tau);
	}
	if (k.law == Kinetics::Law::Autocatalytic) { // (Stage 914) from a clean start to half of it: ln((a + 1/2) / (a/2)) / ((1 + a) k)
		return text_of("speeds up as it goes: half of it goes in %.3g s from its start", chem::portable::log((k.nuclei_share + 0.5) / (0.5 * k.nuclei_share)) / ((1.0 + k.nuclei_share) * rate_constant * f));
	}
	if (k.law == Kinetics::Law::Scale) { // (Stage 1168) how deep a clean metal turns in an hour
		return text_of("through its own coat: %.3g um of it turns in the first hour, slower after", std::sqrt(rate_constant * f * 3600.0) * 1e6);
	}
	if (k.law == Kinetics::Law::Gas) { // (Stage 108) among the cell's gases: how fast, at its temperature
		const Thermal held = thermal_state(table, state, &world.meta(cell)); // (Stage 101: at its pressure, as the simulation's)
		const double burns = chem::gas_rate(table, state, k, kelvin, held.defined && held.pressure > 0.0 ? held.pressure : world.room_pressure()) * f;
		return text_of("among gases, %.3g mol/s", burns) + text_of(" at %.0f C", kelvin - 273.15) + (burns < 1e-12 ? std::string(": too cold to burn") : std::string());
	}
	if (k.law == Kinetics::Law::Solution) { // (Stage 87) in solution: what its rate goes with, and what catalyses it
		std::string says = text_of("in solution, %.3g mol/kg/s: ", chem::solution_rate(table, state, k, kelvin, (world.meta(cell).ideal & chem::ideal_bit(chem::Ideal::Concentrations)) == 0) * f); // (Stage 386, K6)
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
	const double area = chem::graded(state, k.in) ? chem::solid_area(table, state, k.in) // (Stage 509: each of its sizes')
													   : 4.835975862049409 * chem::portable::cbrt(static_cast<double>(state.particles[in])) * chem::portable::pow(mol * solid.molar_volume, 2.0 / 3.0); // m^2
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
		for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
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
	const CellState state = m.whole(x); // (Stage 838: its layers' with its own)
	const CellMeta &meta = world.meta(cell);
	const Thermal thermal = thermal_state(table, state, &meta);
	// its pressure, and its pour (Stage 28)
	if (x.kind == Kind::Vessel) {
		// (Stage 269, W3 off: unbreakable glass, nothing gives way unless a stopper pops)
		const double gives = m.gives_way(x);
		out.facts.push_back(m.sealed(x) ? text_of("sealed: %.1f kPa", thermal.pressure / 1000.0) + (std::isfinite(gives) ? text_of(", giving way past %.0f kPa", (gives + m.world().room_pressure()) / 1000.0) : std::string(", its glass unbreakable"))
										: text_of("open to the room: %.1f kPa", m.world().room_pressure() / 1000.0));
		// its liquid's pH, and what sets it (Stage 43)
		if (double p = 0.0; thermal.defined && chem::ph(table, m.sim->speciation(state, meta), thermal.temperature, p)) { // (Stage 161: of its cell's speciation)
			out.facts.push_back(text_of("pH %.2f", p) + text_of(" (Kw %.3g at its temperature)", chem::water_ionisation(table, thermal.temperature)));
		}
		// its column (Stage 47): each layer, from the top
		if (m.layered(x) && (m.stacked(x) || m.split_share(x) > 0.0)) {
			ItemView layered;
			m.layers_into(x, layered);
			std::string fact = text_of("layered, %.0f layers from the top:", static_cast<double>(layered.layers.size()));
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
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		const double n = static_cast<double>(state.amount[s]);
		gas += def.phase == Phase::Gas ? n : 0.0;
		solution += def.phase == Phase::Liquid || def.phase == Phase::Aqueous ? n : 0.0;
		liquid += def.phase == Phase::Liquid ? n : 0.0;
	}
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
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
	const std::vector<CellId> own = m.holding(x); // (Stage 838: its layers' with its own)
	const auto ours = [&](CellId c) { return std::find(own.begin(), own.end(), c) != own.end(); };
	for (size_t e = 0; e < edges.size() && (e + 1) * PROCESSES <= f.energy.size(); ++e) {
		if (ours(edges[e].a) == ours(edges[e].b)) {
			continue;
		}
		const double sign = ours(edges[e].b) ? 1.0 : -1.0;
		const CellId other = ours(edges[e].a) ? edges[e].b : edges[e].a;
		for (size_t p = 0; p < PROCESSES; ++p) {
			const int64_t q = f.energy[e * PROCESSES + p];
			const double g = f.grams[e * PROCESSES + p];
			if (q == 0 && g == 0.0) {
				continue;
			}
			bool poured = false; // a drain that is a pour (Stage 28)
			std::string with = world.cell_name(other);
			for (const Item &u : m.items) {
				poured = poured || (u.pours_into >= 0 && u.pour.index == static_cast<int32_t>(e));
				// (Stage 174) what lands from the air of a vessel's pour, or leaves a vessel for it, is that vessel's pour
				if (u.aloft_cell.index >= 0 && (u.lands.index == static_cast<int32_t>(e) || u.exits.index == static_cast<int32_t>(e))) {
					poured = poured || u.pours_into >= 0 || u.lands_into >= 0;
					with = other == u.aloft_cell ? u.id : with;
				}
			}
			out.flows.push_back(FlowDebug{ with, poured && p == static_cast<size_t>(Process::Drain) ? "pour" : PROCESS[p],
					sign * static_cast<double>(q) * JOULE_PER_QUANTUM / m.sim->flows_seconds(), sign * g / m.sim->flows_seconds() });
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
		if (at != SIZE_MAX && static_cast<size_t>(cell.index) < f.extent.size()) {
			d.rate_mol_s = static_cast<double>(f.extent_of(static_cast<size_t>(cell.index), at)) * MOL_PER_QUANTUM / m.sim->flows_seconds();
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
			if (item.collar >= 0.0) { // (Stage 523)
				j["collar"] = item.collar;
			}
			if (item.gas.on && item.gas.stands != Item::AT_MOUTH) { // (Stage 531)
				j["flame"] = item.gas.stands == Item::IN_BARREL ? "struck_back" : "out";
			}
			j["under"] = item.under >= 0 ? json(m.items[static_cast<size_t>(item.under)].id) : json(nullptr);
			if (item.spirit.on) { // (Stage 124) a spirit burner: its flame and what its bottle holds
				const ItemView v = m.item_view(item, false, false);
				j["spirit"] = true;
				j["lit"] = v.lit;
				j["capped"] = v.capped;
				j["celsius"] = v.celsius;
				double fuel = 0.0;
				for (const SubstanceView &r : v.contents) {
					fuel += r.species == v.fuel ? r.g : 0.0; // (Stage 587: its own fuel)
				}
				j["fuel_g"] = fuel;
				items.push_back(j);
				continue;
			}
			// (Stage 514) what a Bunsen gave the vessels over it; its gas burned
			j["given_j"] = item.gas.on ? item.gas.vessel_j : 0.0 - m.world().energy(item.cell).joule();
			if (item.gas.on) {
				j["celsius"] = m.kelvin(m.flame_cell(item)) - 273.15;
				j["released_j"] = item.gas.released_j;
			}
			items.push_back(j);
			continue;
		}
		if (const KindDef *k = kind_def(item.kind); k != nullptr && k->report != nullptr) {
			// (Stage 182) a kind written as its components: its name, where it stands, its own readouts (Stage 184: the
			// viewer, a camera, a balance, a spectrophotometer too)
			j["kind"] = k->name;
			j["place"] = PLACE_NAME[static_cast<int>(item.place)];
			if (item.place == Place::Bench) {
				j["at"] = { item.col, item.row };
			}
			k->report(m, item, j);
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
		if (item.cracked) { // (Stage 714, GAME_SPEC §6 "Glass that cracks")
			j["cracked"] = true;
			j["crack_cm"] = item.crack_cm;
		}
		j["on"] = item.on >= 0 ? json(m.items[static_cast<size_t>(item.on)].id) : json(nullptr);
		const bool layered = item.kind == Kind::Vessel && m.layered(item); // (Stage 47: as a whole)
		const CellState column = layered ? m.whole(item) : CellState{};
		const double kelvin = layered ? m.kelvin(item) : m.kelvin(item.cell);
		j["celsius"] = kelvin - 273.15;
		const CellState &cell = layered ? column : m.world().snapshot_cell(item.cell);
		const Fill fill = layered ? m.fill(item) : fill_of(table, cell, kelvin, &m.world().open_meta());
		if (layered && (m.stacked(item) || m.split_share(item) > 0.0)) {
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
			const bool limiting = (m.world().meta(item.cell).ideal & chem::ideal_bit(chem::Ideal::Kohlrausch)) != 0; // (Stage 402, S5)
			if (double kappa = 0.0, limit = 0.0; chem::conductivity(table, real, kelvin, kappa, &limit)) {
				j["us_cm"] = (limiting ? limit : kappa) * 1e4; // Stage 65
			}
		}
		j["gas_ml"] = fill.gas * 1e6;
		j["condensed_ml"] = fill.condensed * 1e6;
		json contents = json::array();
		for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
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
				if (chem::graded(cell, id)) { // (Stage 509) its sizes, the widest first: grains, how wide, the share of it
					json sizes = json::array();
					for (const chem::Grade &of : chem::grades_of(cell, id)) {
						sizes.push_back({ { "particles", of.count }, { "size_um", chem::grade_diameter(def, of) * 1e6 }, { "share", of.quanta / static_cast<double>(cell.amount[s]) } });
					}
					row["sizes"] = sizes;
				}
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

} // namespace lab
