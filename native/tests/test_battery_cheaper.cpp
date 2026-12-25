// The battery cheaper (Stage 1500, docs/TDD_1500_THE_BATTERY_CHEAPER.md; GAME_SPEC §3, §8, §18 P1 and RS1; ROADMAP
// T-CORE-11b): answers kept, never asked again at the same state (a split's offset by its share, a cell's excess sums by
// its matter and temperature), and a cell that lies within REST_BELOW of the state it last settled at, with no species
// its key lacked, rests: its fast equilibria are not solved again. Off is a limit: REST_BELOW nought settles as today.
// Measured on the porous-pot Daniell cells of Stage 140, whose six liquid cells each moved a little every step.
//
// Written before the stage's API (the design stage, 2026-12-25). The guard below keeps the file out of the build until
// Stage 1500 makes the API it names (`REST_BELOW`, `Simulation::set_rest_below`, `StepTrace::rested`, `Rested`,
// `check_RS1`, `chem::contrast` public, `excess_evaluations`): the build removes the `#if`, its `#endif` and the
// CHEAPER_CASE alias (each case's CHEAPER_CASE( becomes TEST_CASE( at the start of its line, so CMake's chem_add_cases
// makes each its ctest entry). Until then the file has no case and its count entry finds the nought it expects.
#if defined(CHEM_STAGE_1500)
#define CHEAPER_CASE TEST_CASE

#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/circuit.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double RADIUS = 0.033; // m: a 250 mL beaker's inside
constexpr double KELVIN = 298.15;
constexpr double STEP_S = 1.0 / 6.0; // the 10x step's cap (10 lab seconds a second at 60 frames)

Amount amount_of(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
	REQUIRE(ok);
	return a;
}

struct Pot {
	CellId top, zinc, copper;
	std::vector<CellId> left, right;
};

struct Battery {
	CellId room, mains;
	std::vector<Pot> pots;
	std::unique_ptr<Simulation> sim;
};

std::vector<CellId> chain(World::Builder &b, CellId top, const std::string &name, int layers) {
	std::vector<CellId> out;
	CellId over = top;
	for (int i = 0; i < layers; ++i) {
		const CellId layer = b.add_layer_cell(name + " " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		out.push_back(layer);
		over = layer;
	}
	return out;
}

// Stage 140's porous-pot Daniell cells (test_battery.cpp's, as they are): 1 mol/kg zinc sulfate and a zinc rod on each
// pot's left, 1 mol/kg copper sulfate and a copper rod on its right, a porous divider between
Battery battery(int count) {
	World::Builder b(builtin_species());
	Battery out;
	out.room = b.add_reservoir("room", KELVIN);
	out.mains = b.add_reservoir("mains", WORK_KELVIN);
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, amount_of(10.0)).set_amount(air, builtin::oxygen, amount_of(2.6)).set_temperature(air, KELVIN);
	CellMeta::Divider divider;
	divider.thickness = 0.003;
	divider.formation = 3.4;
	divider.conductivity = 0.9;
	for (int k = 0; k < count; ++k) {
		Pot p;
		const std::string name = "pot " + std::to_string(k + 1);
		p.top = b.add_rigid_cell(name, 250e-6);
		b.add_edge(p.top, air, PHASES_GAS);
		b.set_amount(p.top, builtin::glass, amount_of(80.0 / 60.08));
		const double n = P_ATMOSPHERE * 250e-6 / (GAS_CONSTANT * KELVIN);
		b.set_amount(p.top, builtin::nitrogen, amount_of(0.79 * n)).set_amount(p.top, builtin::oxygen, amount_of(0.21 * n)).set_temperature(p.top, KELVIN);
		p.left = chain(b, p.top, name + " left", 4);
		p.right = chain(b, p.top, name + " right", 4);
		for (const CellId c : p.left) {
			b.set_side(c, 0.5, 0, true).set_divider(c, divider);
		}
		for (const CellId c : p.right) {
			b.set_side(c, 0.5, 1, true).set_divider(c, divider);
		}
		b.set_column(p.top, PI * RADIUS * RADIUS);
		const double water = 100.0 / 18.015;
		b.set_amount(p.left[0], builtin::water, amount_of(water)).set_amount(p.left[0], builtin::zinc_ion, amount_of(0.1)).set_amount(p.left[0], builtin::sulfate_ion, amount_of(0.1)).set_temperature(p.left[0], KELVIN);
		b.set_amount(p.right[0], builtin::water, amount_of(water)).set_amount(p.right[0], builtin::copper_ion, amount_of(0.1)).set_amount(p.right[0], builtin::sulfate_ion, amount_of(0.1)).set_temperature(p.right[0], KELVIN);
		p.zinc = b.add_cell(name + " zinc");
		b.set_amount(p.zinc, builtin::zinc, amount_of(0.35)).set_temperature(p.zinc, KELVIN);
		p.copper = b.add_cell(name + " copper");
		b.set_amount(p.copper, builtin::copper, amount_of(0.4)).set_temperature(p.copper, KELVIN);
		for (const CellId rod : { p.zinc, p.copper }) {
			b.add_edge(rod, out.room, PHASES_NONE, 0.01);
			b.add_edge(out.mains, rod, PHASES_NONE, 0.0);
		}
		out.pots.push_back(p);
	}
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_checking(false);
	out.sim->set_step_seconds(STEP_S);
	return out;
}

const std::vector<Reaction> &equilibria() {
	static const std::vector<Reaction> out = [] {
		std::vector<Reaction> eq;
		for (const Reaction &r : builtin_reactions()) {
			if (r.kinetics().law == Kinetics::Law::Equilibrium) {
				eq.push_back(r);
			}
		}
		return eq;
	}();
	return out;
}

// the pots in series through a diode (test_battery.cpp's `wired`, a red LED's kind: 1e-18 A, an ideality of 2, 10 Ohm)
Circuit wired(const Battery &c) {
	Circuit circuit;
	for (const Pot &p : c.pots) {
		circuit.electrodes.push_back(Circuit::Electrode{ p.zinc, p.top, 0, material_of("zinc"), 0.003, 0.005, 0.12 });
		circuit.electrodes.push_back(Circuit::Electrode{ p.copper, p.top, 1, material_of("copper"), 0.003, 0.005, 0.12 });
	}
	const auto n = static_cast<int32_t>(circuit.electrodes.size());
	circuit.terminals = n;
	for (int32_t k = 1; k + 1 < n; k += 2) {
		circuit.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Lead, k, k + 1, 0.034 });
	}
	Circuit::Element diode{ Circuit::Element::Kind::Diode, n - 1, 0, 10.0 };
	diode.saturation = 1e-18;
	diode.ideality = 2.0;
	circuit.elements.push_back(diode);
	circuit.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Meter, n - 1, 0, 1.0e7 });
	circuit.room = c.room;
	circuit.mains = c.mains;
	return circuit;
}

bool holds_liquid(const Simulation &sim, CellId c) {
	const SpeciesTable &table = builtin_species();
	const CellState &x = sim.world().snapshot_cell(c);
	for (size_t s = 0; s < x.amount.size(); ++s) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (x.amount[s] > 0 && !d.wall && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
			return true;
		}
	}
	return false;
}

// every layer cell holding liquid (the layers a landing grew under the chains' too)
int liquid_cells(const Simulation &sim) {
	int n = 0;
	for (int i = 0; i < sim.world().cell_count(); ++i) {
		const CellId c{ i };
		n += sim.world().meta(c).layer && holds_liquid(sim, c) ? 1 : 0;
	}
	return n;
}

double mol(const Simulation &sim, CellId c, SpeciesId s) {
	return static_cast<double>(sim.world().snapshot_cell(c).amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM;
}

// what a run saw: each step's settled cells (the settle observer's), its liquid cells, and its traces' violations
struct Seen {
	std::vector<std::set<int32_t>> settled; // by step
	int64_t settles = 0, liquid = 0; // summed over the steps
};

Seen run(Battery &c, int steps, bool checked = true) {
	Seen seen;
	std::set<int32_t> now;
	c.sim->set_settle_observer([&](const Settled &s) { now.insert(s.cell.index); });
	for (int k = 0; k < steps; ++k) {
		now.clear();
		const StepTrace trace = c.sim->step();
		if (checked) {
			const Violations bad = check_all(builtin_species(), trace, equilibria());
			REQUIRE_MESSAGE(bad.empty(), "step " << k << ": " << (bad.empty() ? std::string() : bad.front()));
		}
		seen.settled.push_back(now);
		seen.settles += static_cast<int64_t>(now.size());
		seen.liquid += liquid_cells(*c.sim);
	}
	c.sim->set_settle_observer(nullptr);
	return seen;
}

// the loop's current, through the first zinc (less the voltmeter's beside the diode)
double amps(const Battery &c) {
	const Conducted &k = c.sim->conducted()[0];
	double a = 0.0;
	for (const Conducted::Interface &i : k.interfaces) {
		a += i.metal == c.pots[0].zinc ? i.amps : 0.0;
	}
	return a - (k.volts[3] - k.volts[0]) / 1.0e7;
}

// a step's trace with at least one cell rested, from a wired battery a minute on
StepTrace a_rested_trace(Battery &c) {
	REQUIRE(c.sim->set_circuit(wired(c)) == Refusal::None);
	run(c, 360, false);
	for (int k = 0; k < 120; ++k) {
		StepTrace t = c.sim->step();
		if (!t.rested.empty()) {
			return t;
		}
	}
	FAIL("no cell rested in two minutes");
	return {};
}

} // namespace

CHEAPER_CASE("cheaper: split_offset kept by its share is the bisection's, bit for bit, shares asked in turn (Stage 1500)") {
	// the share a split vessel asks every step, and others between: the kept answer is the one a fresh bisection gives
	const double shares[] = { 0.5, 0.5, 0.3, 0.5, 0.7, 0.7, 0.3, 0.5 };
	std::map<double, double> first;
	for (const double s : shares) {
		const double u = split_offset(s);
		if (first.count(s) == 0) {
			first[s] = u;
		}
		CHECK(std::memcmp(&u, &first[s], sizeof u) == 0);
	}
	CHECK(split_offset(0.5) == 0.0);
	CHECK(split_offset(0.3) == doctest::Approx(-split_offset(0.7)).epsilon(1e-15));
}

CHEAPER_CASE("cheaper: the excess model is asked once per cell state: a battery's step asks it no more than its liquid cells' solve rounds and one each (Stage 1500)") {
	// before: kept_thermal, thermal_state, activity and the solve's activities each asked a cell's Pitzer sums at the
	// same state (14.5 % of the battery's work); now one memo by (matter revision, temperature's bits) serves them
	Battery c = battery(2);
	REQUIRE(c.sim->set_circuit(wired(c)) == Refusal::None);
	run(c, 6, false);
	int64_t rounds = 0;
	c.sim->set_settle_observer([&](const Settled &s) { rounds += s.rounds; });
	const uint64_t before = excess_evaluations();
	c.sim->step();
	const uint64_t asked = excess_evaluations() - before;
	c.sim->set_settle_observer(nullptr);
	const int liquid = liquid_cells(*c.sim);
	MESSAGE("a step: the excess model asked " << asked << " times, " << liquid << " liquid cells, " << rounds << " solve rounds");
	CHECK(asked <= static_cast<uint64_t>(rounds + liquid));
}

CHEAPER_CASE("cheaper: a cell moved under REST_BELOW since its last settle is not solved again; past it, it is (Stage 1500)") {
	// the first zinc's bulk under the diode's milliamperes: some 2.6e-8 mol of 0.1 a step, a millionth of its mass in
	// some thirty steps; at a bound a millionth of REST_BELOW it is solved every step it moved
	const auto settles_of = [](double rest_below) {
		Battery c = battery(2);
		c.sim->set_rest_below(rest_below);
		REQUIRE(c.sim->set_circuit(wired(c)) == Refusal::None);
		run(c, 12, false); // (its first steps: the levels, the first trickle, the double layers)
		const Seen seen = run(c, 120);
		int n = 0;
		for (const std::set<int32_t> &s : seen.settled) {
			n += s.count(c.pots[0].left[0].index) != 0 ? 1 : 0;
		}
		return n;
	};
	const int resting = settles_of(REST_BELOW), tight = settles_of(REST_BELOW * 1e-6);
	MESSAGE("the first zinc's bulk solved " << resting << " of 120 steps at REST_BELOW, " << tight << " at a millionth of it");
	CHECK(resting <= 30);
	CHECK(tight >= 110);
}

CHEAPER_CASE("cheaper: a species absent at a cell's last settle wakes it, however little arrives (Stage 1500)") {
	// the copper side holds no zinc as it begins: the step its first zinc crosses the divider, that side is solved
	Battery c = battery(1);
	REQUIRE(c.sim->set_circuit(wired(c)) == Refusal::None);
	const CellId right = c.pots[0].right[0];
	std::set<int32_t> now;
	c.sim->set_settle_observer([&](const Settled &s) { now.insert(s.cell.index); });
	bool arrived = false;
	for (int k = 0; k < 600 && !arrived; ++k) {
		const bool had = mol(*c.sim, right, builtin::zinc_ion) > 0.0;
		now.clear();
		c.sim->step();
		if (!had && mol(*c.sim, right, builtin::zinc_ion) > 0.0) {
			arrived = true;
			MESSAGE("zinc first on the copper side at step " << k << ": " << mol(*c.sim, right, builtin::zinc_ion) << " mol");
			CHECK(now.count(right.index) == 1);
		}
	}
	c.sim->set_settle_observer(nullptr);
	CHECK(arrived);
}

CHEAPER_CASE("cheaper: REST_BELOW nought settles as today: every liquid cell that changed, each step (Stage 1500)") {
	// off is a limit (REDESIGN §3): the rest key is the same matter revision, and nothing rests that moved
	Battery c = battery(2);
	c.sim->set_rest_below(0.0);
	REQUIRE(c.sim->set_circuit(wired(c)) == Refusal::None);
	run(c, 12, false);
	for (int k = 0; k < 60; ++k) {
		const StepTrace t = c.sim->step();
		CHECK(t.rested.empty());
	}
}

CHEAPER_CASE("cheaper: the battery's two cells drive the diode the same current resting as at REST_BELOW nought, within 1e-4, and lose zinc alike (Stage 1500)") {
	const auto play = [](double rest_below, double &current, double &zinc_lost) {
		Battery c = battery(2);
		c.sim->set_rest_below(rest_below);
		REQUIRE(c.sim->set_circuit(wired(c)) == Refusal::None);
		const double before = mol(*c.sim, c.pots[0].zinc, builtin::zinc);
		run(c, 720, false); // two minutes at the 10x step
		current = amps(c);
		zinc_lost = before - mol(*c.sim, c.pots[0].zinc, builtin::zinc);
	};
	double a_rest = 0.0, z_rest = 0.0, a_off = 0.0, z_off = 0.0;
	play(REST_BELOW, a_rest, z_rest);
	play(0.0, a_off, z_off);
	MESSAGE("two minutes: " << 1000.0 * a_rest << " mA resting, " << 1000.0 * a_off << " mA at nought; zinc " << z_rest << " and " << z_off << " mol");
	CHECK(a_off > 0.0);
	CHECK(a_rest == doctest::Approx(a_off).epsilon(1e-4));
	CHECK(z_rest == doctest::Approx(z_off).epsilon(1e-4));
}

CHEAPER_CASE("cheaper: the battery settles under a quarter of its liquid cells a step over two minutes (Stage 1500)") {
	// before: every liquid cell every step (six, since Stage 704: each left a light cap over its bulk)
	Battery c = battery(2);
	REQUIRE(c.sim->set_circuit(wired(c)) == Refusal::None);
	run(c, 12, false);
	const Seen seen = run(c, 720, false);
	const double share = static_cast<double>(seen.settles) / static_cast<double>(std::max<int64_t>(seen.liquid, 1));
	MESSAGE("two minutes: " << seen.settles << " settles of " << seen.liquid << " liquid cell-steps (" << 100.0 * share << " %)");
	CHECK(share < 0.25);
}

CHEAPER_CASE("cheaper: RS1 holds over the battery's two minutes, and fires on a rested cell past its bound and on a species its key lacked (Stage 1500)") {
	Battery c = battery(2);
	const StepTrace held = a_rested_trace(c);
	CHECK(check_RS1(builtin_species(), held).empty());
	for (const Rested &r : held.rested) {
		CHECK(r.contrast < REST_BELOW);
		CHECK_FALSE(r.appeared);
	}
	StepTrace far = held;
	far.rested.front().contrast = 2.0 * REST_BELOW;
	CHECK_FALSE(check_RS1(builtin_species(), far).empty());
	StepTrace appeared = held;
	appeared.rested.front().appeared = true;
	CHECK_FALSE(check_RS1(builtin_species(), appeared).empty());
	// and over two minutes of steps, by check_all (run's)
	run(c, 720);
}

CHEAPER_CASE("cheaper: P1 restated fires on a rested cell whose affinity is past what the change since its key can move it (Stage 1500)") {
	Battery c = battery(2);
	const StepTrace held = a_rested_trace(c);
	CHECK(check_P1(builtin_species(), held, equilibria()).empty());
	// its key moved to the state the step left: no change since it, so no affinity past the rounding's is allowed, and
	// a cell left unsolved by the transfers it took holds one
	StepTrace corrupted = held;
	bool any = false;
	for (Rested &r : corrupted.rested) {
		const CellState &after = corrupted.after.cells[static_cast<size_t>(r.cell.index)];
		any = any || !(r.key == after.amount);
		r.key = after.amount;
		r.contrast = 0.0;
	}
	REQUIRE(any);
	CHECK_FALSE(check_P1(builtin_species(), corrupted, equilibria()).empty());
}

#endif // CHEM_STAGE_1500
