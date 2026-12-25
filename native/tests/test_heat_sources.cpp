// Heat sees its sources (GAME_SPEC §5 "Conduction", §9 "Cells and circuits", §6 "Drains"; REDESIGN T-CORE-3; Stage 1503,
// docs/TDD_1503_HEAT_SEES_ITS_SOURCES.md). A circuit's heat and a carried stream's heat enter the heat solve as sources
// over the step, as a rated reaction's far from its balance has since Stage 615: the solve starts the cell without the
// heat and takes it as released over the step, every move a whole number of quanta through the primitives, and the
// guide counts it as seen.
//
// Written before the stage is built: every case is skipped (doctest::skip) until Stage 1503's build takes the skip off
// case by case, each failing first on main as it stands (the TDD's §8 says what each reads on main).
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/circuit.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double RADIUS = 0.033; // m: a 250 mL beaker's inside
constexpr double KELVIN = 298.15;

Amount amount_of(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
	REQUIRE(ok);
	return a;
}

World build(World::Builder &b) {
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	return std::move(*world);
}

std::vector<Reaction> shipped() {
	return std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end());
}

// ---- a current through a beaker (as test_electrolysis.cpp's, Stage 139 and 1016)

struct Bath {
	CellId room, mains, air, top, anode, cathode;
	std::vector<CellId> layers;
	std::unique_ptr<Simulation> sim;
};

// a 250 mL beaker of 100 g of water, 0.5 mol/kg copper sulfate and 0.5 mol/kg sulfuric acid; two copper rods, each with
// a heat edge to the room and a work edge from the mains; `cooled`, W/K, the beaker's own heat edge to the room; `rated`:
// the table's every reaction, else its equilibria alone
Bath bath(double cooled, bool rated = true) {
	World::Builder b(builtin_species());
	Bath out;
	out.room = b.add_reservoir("room", KELVIN);
	out.mains = b.add_reservoir("mains", WORK_KELVIN);
	out.air = b.add_cell("air");
	b.set_amount(out.air, builtin::nitrogen, amount_of(10.0)).set_amount(out.air, builtin::oxygen, amount_of(2.6)).set_temperature(out.air, KELVIN);
	out.top = b.add_rigid_cell("beaker", 250e-6);
	b.add_edge(out.top, out.air, PHASES_GAS);
	b.set_amount(out.top, builtin::glass, amount_of(80.0 / 60.08));
	const double n = P_ATMOSPHERE * 250e-6 / (GAS_CONSTANT * KELVIN);
	b.set_amount(out.top, builtin::nitrogen, amount_of(0.79 * n)).set_amount(out.top, builtin::oxygen, amount_of(0.21 * n)).set_temperature(out.top, KELVIN);
	CellId over = out.top;
	for (int i = 0; i < 4; ++i) {
		const CellId layer = b.add_layer_cell("layer " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		out.layers.push_back(layer);
		over = layer;
	}
	b.set_column(out.top, PI * RADIUS * RADIUS);
	const double water = 100.0 / 18.015;
	b.set_amount(out.layers[0], builtin::water, amount_of(water)).set_temperature(out.layers[0], KELVIN);
	b.set_amount(out.layers[0], builtin::copper_ion, amount_of(0.05)).set_amount(out.layers[0], builtin::hydrogen_ion, amount_of(0.1));
	b.set_amount(out.layers[0], builtin::sulfate_ion, amount_of(0.1));
	out.anode = b.add_cell("anode");
	b.set_amount(out.anode, builtin::copper, amount_of(0.4)).set_temperature(out.anode, KELVIN);
	out.cathode = b.add_cell("cathode");
	b.set_amount(out.cathode, builtin::copper, amount_of(0.4)).set_temperature(out.cathode, KELVIN);
	for (const CellId rod : { out.anode, out.cathode }) {
		b.add_edge(rod, out.room, PHASES_NONE, 0.01);
		b.add_edge(out.mains, rod, PHASES_NONE, 0.0);
	}
	b.add_edge(out.top, out.room, PHASES_NONE, cooled);
	out.sim = std::make_unique<Simulation>(build(b), rated ? shipped() : testing::fast_equilibria());
	out.sim->set_checking(false); // (the cases hold the steps they read to every invariant themselves)
	return out;
}

// the two rods in the one beaker, a supply of `volts` with its current held under `amps` (terminal 2 its positive, on
// the anode by a lead; 3 its negative, on the cathode)
Circuit supplied(const Bath &c, double volts, double amps) {
	Circuit circuit;
	circuit.electrodes.push_back(Circuit::Electrode{ c.anode, c.top, 0, material_of("copper"), 0.003, 0.005, 0.12 });
	circuit.electrodes.push_back(Circuit::Electrode{ c.cathode, c.top, 0, material_of("copper"), 0.003, 0.005, 0.12 });
	circuit.terminals = 4;
	circuit.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Lead, 0, 2, 0.017 });
	circuit.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Lead, 1, 3, 0.017 });
	Circuit::Element supply{ Circuit::Element::Kind::Supply, 2, 3, 0.01 };
	supply.volts = volts;
	supply.amps = amps;
	circuit.elements.push_back(supply);
	circuit.room = c.room;
	circuit.mains = c.mains;
	return circuit;
}

bool in_beaker(const Bath &c, int32_t cell) {
	if (cell == c.top.index) {
		return true;
	}
	for (const CellId layer : c.layers) {
		if (layer.index == cell) {
			return true;
		}
	}
	return false;
}

// J the heat solve moved along the edges from `from` to `to` in the last step
double heat_between(const Simulation &sim, CellId from, CellId to) {
	double joules = 0.0;
	const std::span<const Edge> edges = sim.world().edges();
	const StepFlows &f = sim.flows();
	for (size_t e = 0; e < edges.size() && (e + 1) * PROCESSES <= f.energy.size(); ++e) {
		const double q = static_cast<double>(f.energy[e * PROCESSES + static_cast<size_t>(Process::Heat)]) * JOULE_PER_QUANTUM;
		if (edges[e].a == from && edges[e].b == to) {
			joules += q;
		} else if (edges[e].a == to && edges[e].b == from) {
			joules -= q;
		}
	}
	return joules;
}

// the heat the current gave the beaker's liquid in the last step, J: the supply's work less the leads' and meters'
double current_heat(const Simulation &sim) {
	REQUIRE(sim.conducted().size() == 1);
	const Conducted &k = sim.conducted()[0];
	return k.supplied - k.loads;
}

// over `seconds` at a held current, in steps of `step` s: the heat the current gave and what the beaker's edge carried
// to the room in the same steps (J); every step held to every invariant
void heated(Bath &c, double seconds, double step, double &given, double &carried) {
	const std::vector<Reaction> eq = testing::fast_equilibria();
	given = carried = 0.0;
	c.sim->set_step_seconds(step);
	const int steps = static_cast<int>(std::lround(seconds / step));
	for (int s = 0; s < steps; ++s) {
		const StepTrace trace = c.sim->step();
		const Violations v = check_all(builtin_species(), trace, eq);
		REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
		given += current_heat(*c.sim);
		carried += heat_between(*c.sim, c.top, c.room);
	}
}

// settled at the room's temperature (its ions pair as it begins: 1.4 K) by ten minutes in steps of 10 s
void settle(Bath &c) {
	c.sim->set_step_seconds(10.0);
	for (int s = 0; s < 60; ++s) {
		c.sim->step();
	}
}

// ---- a hot stream into a cold vessel (a drain, GAME_SPEC §6, Stage 27)

struct Pour {
	CellId upper, lower, room;
	EdgeId drain;
	std::unique_ptr<Simulation> sim;
};

// 60 g of water at 80 C above, 50 g at the room's 20 C below in 50 g of glass, held to the room by `cooled` W/K; the
// upper insulated; the drain runs `rate` m^3/s of the upper's liquid into the lower
Pour pour(double cooled, double rate) {
	World::Builder b(builtin_species());
	Pour out;
	out.room = b.add_reservoir("room", 293.15);
	out.upper = b.add_cell("upper");
	out.lower = b.add_cell("lower");
	b.set_amount(out.upper, builtin::water, amount_of(60.0 / 18.015)).set_temperature(out.upper, 353.15);
	b.set_amount(out.lower, builtin::water, amount_of(50.0 / 18.015)).set_amount(out.lower, builtin::glass, amount_of(50.0 / 60.083));
	b.set_temperature(out.lower, 293.15);
	out.drain = b.add_drain(out.upper, out.lower);
	b.add_edge(out.lower, out.room, PHASES_NONE, cooled);
	out.sim = std::make_unique<Simulation>(build(b), shipped());
	out.sim->set_checking(false);
	REQUIRE(out.sim->world().set_drain(out.drain, rate, 0.0) == Refusal::None);
	return out;
}

void poured(Pour &p, double seconds, double step, double &carried, double &streamed) {
	const std::vector<Reaction> eq = testing::fast_equilibria();
	carried = streamed = 0.0;
	p.sim->set_step_seconds(step);
	const int steps = static_cast<int>(std::lround(seconds / step));
	for (int s = 0; s < steps; ++s) {
		const StepTrace trace = p.sim->step();
		const Violations v = check_all(builtin_species(), trace, eq);
		REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
		carried += heat_between(*p.sim, p.lower, p.room);
		for (const auto &[cell, joules] : trace.sourced) {
			streamed += cell == p.lower.index ? joules : 0.0;
		}
	}
}

} // namespace

// ---- a circuit's heat (C1, C2; TDD §5.1)

TEST_CASE("heat sources: a current's heat in its liquid is a source the heat solve takes over the step, in the step's trace with its joules (Stage 1503)" * doctest::skip()) {
	// main: the current's heat is in the liquid before the heat solve (Stage 1016), a lump at the step's start: the trace
	// names no source in the beaker, and the solve conducts it from the temperature it brought the liquid to
	Bath c = bath(1.0);
	settle(c);
	REQUIRE(c.sim->set_circuit(supplied(c, 6.0, 0.2)) == Refusal::None);
	c.sim->set_step_seconds(1.0);
	const StepTrace trace = c.sim->step();
	const double given = current_heat(*c.sim);
	double sourced = 0.0;
	for (const auto &[cell, joules] : trace.sourced) {
		sourced += in_beaker(c, cell) ? joules : 0.0;
	}
	MESSAGE("the current gave the liquid ", given, " J; the heat solve took ", sourced, " J of the beaker's as a source");
	REQUIRE(given > 1e-3);
	CHECK(sourced == doctest::Approx(given).epsilon(0.01));
	const Violations v = check_all(builtin_species(), trace, testing::fast_equilibria());
	CHECK_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
}

TEST_CASE("heat sources: what a current's heat loses to the room in one long step is what short steps lose, its heat released over the step, not all at its start (Stage 1503)" * doctest::skip()) {
	// the beaker some 490 J/K, held to the room by 8 W/K: over a minute G h / C is about 1. A source over the step loses
	// 1 - (1 - e^-1) / 1 = 0.37 of its heat in it; a lump at the step's start 1 - e^-1 = 0.63 (main): 1.7 times as much
	Bath once = bath(8.0), often = bath(8.0);
	settle(once);
	settle(often);
	REQUIRE(once.sim->set_circuit(supplied(once, 6.0, 0.2)) == Refusal::None);
	REQUIRE(often.sim->set_circuit(supplied(often, 6.0, 0.2)) == Refusal::None);
	double given_once = 0.0, carried_once = 0.0, given_often = 0.0, carried_often = 0.0;
	heated(once, 60.0, 60.0, given_once, carried_once);
	heated(often, 60.0, 0.25, given_often, carried_often);
	const double share_once = carried_once / given_once, share_often = carried_often / given_often;
	MESSAGE("a minute at 0.2 A: one step gave ", given_once, " J and lost ", share_once, " of it; 240 steps gave ", given_often, " J and lost ", share_often);
	REQUIRE(given_once > 1.0);
	REQUIRE(given_often > 1.0);
	CHECK(share_once == doctest::Approx(share_often).epsilon(0.05));
}

TEST_CASE("invariants: HS1, a circuit's sources are its own heat, cell by cell, and it fires on a corrupted trace (Stage 1503)" * doctest::skip()) {
	Bath c = bath(1.0);
	settle(c);
	REQUIRE(c.sim->set_circuit(supplied(c, 6.0, 0.2)) == Refusal::None);
	c.sim->set_step_seconds(1.0);
	StepTrace trace = c.sim->step();
	const std::vector<Reaction> eq = testing::fast_equilibria();
	REQUIRE(check_all(builtin_species(), trace, eq).empty());
	size_t at = trace.sourced.size();
	for (size_t k = 0; k < trace.sourced.size(); ++k) {
		at = in_beaker(c, trace.sourced[k].first) ? k : at;
	}
	REQUIRE(at < trace.sourced.size());
	SUBCASE("a source twice the current's heat") {
		trace.sourced[at].second *= 2.0;
		CHECK_FALSE(check_all(builtin_species(), trace, eq).empty());
	}
	SUBCASE("a source of the current's heat dropped") {
		trace.sourced.erase(trace.sourced.begin() + static_cast<std::ptrdiff_t>(at));
		CHECK_FALSE(check_all(builtin_species(), trace, eq).empty());
	}
}

TEST_CASE("heat sources: a circuit's heat is a source in a world with no rated reaction (Stage 1503)" * doctest::skip()) {
	// main gates every source of the solve on the step's reactions (`flows_.reactions > 0 && !reactions_.empty()`): a
	// world built with the equilibria alone has a circuit and no source
	Bath c = bath(1.0, false);
	settle(c);
	REQUIRE(c.sim->set_circuit(supplied(c, 6.0, 0.2)) == Refusal::None);
	c.sim->set_step_seconds(1.0);
	const StepTrace trace = c.sim->step();
	const double given = current_heat(*c.sim);
	double sourced = 0.0;
	for (const auto &[cell, joules] : trace.sourced) {
		sourced += in_beaker(c, cell) ? joules : 0.0;
	}
	REQUIRE(given > 1e-3);
	CHECK(sourced == doctest::Approx(given).epsilon(0.01));
}

// ---- a carried stream's heat (S1, S2; TDD §5.2)

TEST_CASE("heat sources: a hot stream's heat into a cold vessel is a source of its step, in the step's trace with the heat it brought past the vessel's own (Stage 1503)" * doctest::skip()) {
	// main: the drain runs after the heat solve; what it brings is a lump at the step's end, in no source
	const double rate = 1e-7; // 0.1 mL a second
	Pour p = pour(4.0, rate);
	const double before = p.sim->world().amount(p.lower, builtin::water).mol();
	double carried = 0.0, streamed = 0.0;
	poured(p, 1.0, 1.0, carried, streamed);
	const double ran = p.sim->world().amount(p.lower, builtin::water).mol() - before; // (it evaporates nothing: no gas)
	const SpeciesDef &w = builtin_species().species(builtin::water);
	const double brought = ran * w.cp * (353.15 - 293.15); // J past what the same water holds at the vessel's temperature
	MESSAGE(ran * 18.015, " g ran in, bringing ", brought, " J past the vessel's own; the solve took ", streamed, " J as a source");
	REQUIRE(ran > 0.0);
	CHECK(streamed == doctest::Approx(brought).epsilon(0.05));
}

TEST_CASE("heat sources: what a hot stream's heat loses to the room in one long step is what short steps lose (Stage 1503)" * doctest::skip()) {
	// the lower some 250 J/K, held to the room by 4 W/K: over a minute G h / C is about 1. Short steps lose 0.37 of what
	// the stream brought, less as the vessel fills; one step on main loses none of it in its step (it arrives after the
	// heat solve), and the stream's heat is the next step's
	const double rate = 1e-7;
	Pour once = pour(4.0, rate), often = pour(4.0, rate);
	double carried_once = 0.0, carried_often = 0.0, streamed_once = 0.0, streamed_often = 0.0;
	poured(once, 60.0, 60.0, carried_once, streamed_once);
	poured(often, 60.0, 0.25, carried_often, streamed_often);
	MESSAGE("a minute of 6 mL at 80 C: one step lost ", carried_once, " J to the room, 240 steps ", carried_often, " J");
	REQUIRE(carried_often > 1.0);
	CHECK(carried_once == doctest::Approx(carried_often).epsilon(0.15));
}
