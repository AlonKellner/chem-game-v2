// (Stage 101, GAME_SPEC §6, The room's pressure) A world's room pressure: what every open cell stands at and what a
// sealed cell's energy is reckoned from. At 70 kPa (a laboratory 3 km up): an open flask boils at the steam table's
// temperature for 70 kPa, an open vessel's air takes that pressure's volume, a flask sealed there stands at it, a free
// plunger on air sealed at one atmosphere goes out as Boyle says. Every invariant on every step.
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double ML = 1e-6, MOUNTAIN = 70000.0; // m^3, Pa

Amount mol(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a;
}

std::vector<Reaction> shipped() {
	return std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end());
}

void run(Simulation &sim, int steps) {
	sim.set_checking(false);
	for (int i = 0; i < steps; ++i) {
		const StepTrace trace = sim.step();
		const Violations v = check_all(sim.world().species(), trace, sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), "step " << i << ": " << v[0]);
	}
}

double temperature(const World &world, CellId cell) {
	double kelvin = 0.0;
	REQUIRE(world.temperature(cell, kelvin));
	return kelvin;
}

Thermal state(const World &world, CellId cell) {
	const Thermal t = thermal_state(world.species(), world.snapshot_cell(cell), &world.meta(cell));
	REQUIRE(t.defined);
	return t;
}

double gas_mol(const World &world, CellId cell) {
	double n = 0.0;
	for (int s = 0; s < world.species().species_count(); ++s) {
		n += world.species().species(SpeciesId{ s }).phase == Phase::Gas ? world.amount(cell, SpeciesId{ s }).mol() : 0.0;
	}
	return n;
}

void add_air(World::Builder &b, CellId cell, double n) {
	b.set_amount(cell, builtin::nitrogen, mol(0.79 * n)).set_amount(cell, builtin::oxygen, mol(0.21 * n));
}

// the steam table's saturation pressure (the species table's: liquid and vapour at one potential), Pa, and the
// temperature where it is a pressure
double table_saturation(double t) {
	const SpeciesDef &water = builtin_species().species(builtin::water), &steam = builtin_species().species(builtin::steam);
	const double dh = (steam.hf - water.hf) + (steam.cp - water.cp) * (t - T0);
	const double ds = (steam.s0 - water.s0) + (steam.cp - water.cp) * std::log(t / T0);
	return P_STANDARD * std::exp(-(dh - t * ds + real_gibbs_of(steam, t)) / (GAS_CONSTANT * t)); // (Stage 1042: pure steam's residual)
}
double boils_at(double pascal) {
	double lo = 280.0, hi = 450.0;
	for (int i = 0; i < 100; ++i) {
		const double middle = 0.5 * (lo + hi);
		(table_saturation(middle) < pascal ? lo : hi) = middle;
	}
	return lo;
}

} // namespace

TEST_CASE("room: a world's room pressure is one atmosphere unless its builder says another, from 1 kPa to 1 MPa; every cell carries it, and a cell made later too (Stage 101)") {
	{
		World::Builder b(builtin_species());
		b.add_cell("air");
		std::string why;
		auto w = b.build(&why);
		REQUIRE(w.has_value());
		CHECK(w->room_pressure() == P_ATMOSPHERE);
		CHECK(w->meta(CellId{ 0 }).room == P_ATMOSPHERE);
	}
	{
		World::Builder b(builtin_species());
		b.add_cell("air");
		b.add_rigid_cell("flask", 250 * ML);
		b.set_room_pressure(MOUNTAIN);
		std::string why;
		auto w = b.build(&why);
		REQUIRE(w.has_value());
		CHECK(w->room_pressure() == MOUNTAIN);
		CHECK(w->meta(CellId{ 1 }).room == MOUNTAIN);
		CellMeta m;
		m.rigid = true;
		m.volume = 1e-4;
		const CellId later = w->add_cell("later", m);
		REQUIRE(later.index >= 0);
		CHECK(w->meta(later).room == MOUNTAIN);
	}
	for (const double wrong : { 500.0, 2.0e6 }) {
		World::Builder b(builtin_species());
		b.add_cell("air");
		b.set_room_pressure(wrong);
		std::string why;
		CHECK_FALSE(b.build(&why).has_value());
		CHECK(why.find("1 kPa") != std::string::npos);
	}
}

TEST_CASE("room: at 70 kPa an open flask of water over a flame boils at the steam table's temperature for 70 kPa, 90 C, and every joule in makes vapour (Stage 101)") {
	World::Builder b(builtin_species());
	b.set_room_pressure(MOUNTAIN);
	const CellId flask = b.add_rigid_cell("flask", 250 * ML);
	const CellId air = b.add_cell("air");
	const CellId flame = b.add_reservoir("flame", 2200.0);
	const CellId room = b.add_reservoir("room", 293.15);
	b.add_edge(flask, air, PHASES_GAS);
	b.add_edge(flask, flame, PHASES_NONE, 0.2);
	b.add_edge(air, room, PHASES_NONE, 1000.0);
	const double liquid = 100.0 / 18.015;
	b.set_amount(flask, builtin::water, mol(liquid)).set_amount(flask, builtin::glass, mol(100.0 / 60.083));
	add_air(b, flask, MOUNTAIN * (250 * ML - liquid * 18.07 * ML) / (GAS_CONSTANT * 293.15));
	b.set_temperature(flask, 293.15);
	add_air(b, air, 1000.0);
	b.set_temperature(air, 293.15);
	std::string why;
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	Simulation sim(std::move(*built), shipped());
	const double boils = boils_at(MOUNTAIN);
	MESSAGE("the table boils water at " << boils - 273.15 << " C at 70 kPa, " << boils_at(P_ATMOSPHERE) - 273.15 << " C at one atmosphere");
	CHECK(boils - 273.15 == doctest::Approx(89.9).epsilon(5e-3)); // (the steam tables': 89.95 C; the table's within half a kelvin)
	int steps = 0;
	while (temperature(sim.world(), flask) < boils - 1e-6 && steps < 60 * 600) {
		run(sim, 1);
		++steps;
	}
	CHECK(steps < 60 * 300);
	run(sim, 60 * 60); // a minute: its air flushed out
	const double before = sim.world().amount(flask, builtin::water).mol();
	for (int i = 0; i < 60 * 30; ++i) { // half a minute of boiling
		run(sim, 1);
		CHECK(std::fabs(temperature(sim.world(), flask) - boils) < 1e-5);
	}
	CHECK(sim.world().amount(flask, builtin::water).mol() < before); // it boils away
	CHECK(state(sim.world(), flask).pressure == MOUNTAIN);
}

TEST_CASE("room: at 70 kPa an open vessel's air takes that pressure's volume: a litre of air at one atmosphere let open gives the room what it holds over 70 kPa's; sealed there it stands at 70 kPa, and heated sealed it rises as a gas does (Stage 101)") {
	World::Builder b(builtin_species());
	b.set_room_pressure(MOUNTAIN);
	const CellId box = b.add_rigid_cell("box", 1000 * ML);
	const CellId air = b.add_cell("air");
	const CellId room = b.add_reservoir("room", T0);
	const EdgeId mouth = b.add_edge(box, air, PHASES_GAS);
	b.add_edge(air, room, PHASES_NONE, 1000.0);
	b.add_edge(box, room, PHASES_NONE, 5.0);
	add_air(b, box, P_ATMOSPHERE * 1000 * ML / (GAS_CONSTANT * T0)); // (filled at one atmosphere)
	b.set_temperature(box, T0);
	add_air(b, air, 1000.0);
	b.set_temperature(air, T0);
	std::string why;
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	Simulation sim(std::move(*built), shipped());
	run(sim, 120);
	const double n = gas_mol(sim.world(), box), told = MOUNTAIN * 1000 * ML / (GAS_CONSTANT * temperature(sim.world(), box));
	MESSAGE("open at 70 kPa it holds " << n << " mol of air; P V / R T " << told);
	CHECK(n == doctest::Approx(told).epsilon(1e-6));
	// sealed: at 70 kPa; warmed by 30 K, as a gas at a volume
	REQUIRE(sim.world().disconnect(mouth) == Refusal::None);
	run(sim, 10);
	const double sealed_at = state(sim.world(), box).pressure, t0 = temperature(sim.world(), box);
	CHECK(sealed_at == doctest::Approx(MOUNTAIN).epsilon(1e-6));
	const CellId hot = sim.world().add_cell("hot", [] {
		CellMeta m;
		m.reservoir = true;
		m.reservoir_temperature = T0 + 30.0;
		return m;
	}());
	REQUIRE(hot.index >= 0);
	EdgeId heats;
	REQUIRE(sim.world().connect(box, hot, PHASES_NONE, &heats, 50.0) == Refusal::None);
	run(sim, 60 * 60);
	const double t1 = temperature(sim.world(), box), p1 = state(sim.world(), box).pressure;
	MESSAGE("sealed at " << sealed_at << " Pa and " << t0 << " K; at " << t1 << " K it stands at " << p1 << " Pa");
	CHECK(p1 == doctest::Approx(sealed_at * t1 / t0).epsilon(1e-5));
}

TEST_CASE("room: at 70 kPa a syringe of air sealed at one atmosphere, its plunger free, goes out until its air stands at 70 kPa (as far as its friction lets it): Boyle's, the room on its plunger's back (Stage 101)") {
	constexpr double AREA = 100.0 * ML / 0.12, FRICTION = 1.0;
	World::Builder b(builtin_species());
	b.set_room_pressure(MOUNTAIN);
	const CellId mains = b.add_reservoir("mains", WORK_KELVIN);
	const CellId room = b.add_reservoir("room", T0);
	const CellId cell = b.add_rigid_cell("syringe", 40 * ML);
	add_air(b, cell, P_ATMOSPHERE * 40 * ML / (GAS_CONSTANT * T0));
	b.set_temperature(cell, T0);
	b.add_edge(cell, room, PHASES_NONE, 5.0);
	const EdgeId work = b.add_edge(mains, cell, PHASES_NONE, 0.0);
	std::string why;
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	Simulation sim(std::move(*built), shipped());
	Piston p;
	p.area = AREA;
	p.friction = FRICTION;
	p.drag = 70.0;
	p.least = 0.5 * ML;
	p.most = 100.0 * ML;
	p.hand_most = 79.8;
	p.work = work;
	REQUIRE(sim.world().set_piston(cell, p) == Refusal::None);
	run(sim, 60 * 30);
	const double v = sim.world().piston_volume(cell), held = FRICTION / AREA; // Pa its friction holds it within
	const double pv = state(sim.world(), cell).pressure;
	MESSAGE("its plunger at " << v / ML << " mL, its air at " << pv << " Pa; Boyle's " << P_ATMOSPHERE * 40 / MOUNTAIN << " mL");
	CHECK(std::fabs(pv - MOUNTAIN) <= held * (1.0 + 1e-6));
	CHECK(v / ML == doctest::Approx(P_ATMOSPHERE * 40.0 / MOUNTAIN).epsilon(0.02));
}

namespace {

// A jar of `litres` of air at 25 C, held at the room's temperature by its glass (a strong edge to the room), a vacuum
// pump on it sweeping `sweep` m^3/s into the room's air down to `least` Pa; and, if asked, an open beaker of `water` g
// of water at `celsius` in it (open to the jar's air)
struct Jar {
	Simulation sim;
	CellId jar, air, beaker;
	EdgeId pump, work;
};

Jar jar_of(double litres, double sweep, double least, double water = 0.0, double celsius = 25.0, double efficiency = 0.5, double jar_kelvin = T0) {
	World::Builder b(builtin_species());
	const CellId mains = b.add_reservoir("mains", WORK_KELVIN);
	const CellId room = b.add_reservoir("room", T0);
	const CellId air = b.add_cell("air");
	add_air(b, air, 1000.0);
	b.set_temperature(air, T0);
	b.add_edge(air, room, PHASES_NONE, 1000.0);
	const CellId jar = b.add_rigid_cell("jar", litres * 1e-3);
	add_air(b, jar, P_ATMOSPHERE * litres * 1e-3 / (GAS_CONSTANT * jar_kelvin));
	b.set_temperature(jar, jar_kelvin);
	b.add_edge(jar, room, PHASES_NONE, 5.0);
	CellId beaker;
	if (water > 0.0) {
		beaker = b.add_rigid_cell("beaker", 250 * ML);
		const double liquid = water / 18.015, kelvin = celsius + 273.15;
		b.set_amount(beaker, builtin::water, mol(liquid));
		add_air(b, beaker, P_ATMOSPHERE * (250 * ML - liquid * 18.07 * ML) / (GAS_CONSTANT * kelvin));
		b.set_temperature(beaker, kelvin);
		b.add_edge(beaker, jar, PHASES_GAS);
		b.add_edge(beaker, jar, PHASES_NONE, 0.02); // (its glass to the jar's air)
	}
	const EdgeId pump = b.add_edge(jar, air, PHASES_NONE, 0.0), work = b.add_edge(mains, air, PHASES_NONE, 0.0);
	std::string why;
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	Jar out{ Simulation(std::move(*built), shipped()), jar, air, beaker, pump, work };
	REQUIRE(out.sim.world().set_pump(pump, sweep, least, efficiency, work) == Refusal::None);
	return out;
}

} // namespace

TEST_CASE("pump: a vacuum pump sweeping 0.5 L/s from a 3 L jar of air held at 25 C draws it down as a displacement pump does, P = P_least + (P_0 - P_least) e^(-S t / V); its work is the mains', the compression over its efficiency, heat in the room's air; every invariant on every step, U1 among them (Stage 101)") {
	constexpr double S = 0.5e-3, V = 3e-3, LEAST = 200.0;
	Jar j = jar_of(3.0, S, LEAST);
	CHECK(j.sim.world().meta(j.jar).sealed); // (a pump's edge is no gas path)
	const double p0 = state(j.sim.world(), j.jar).pressure;
	double work = 0.0;
	for (int i = 0; i < 60 * 10; ++i) {
		j.sim.set_checking(false);
		const StepTrace trace = j.sim.step();
		const Violations v = check_all(j.sim.world().species(), trace, j.sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), "step " << i << ": " << v[0]);
		for (const Pumped &x : trace.pumped) {
			work += static_cast<double>(x.work) * JOULE_PER_QUANTUM;
		}
	}
	const double p = state(j.sim.world(), j.jar).pressure, told = LEAST + (p0 - LEAST) * std::exp(-S * 10.0 / V);
	// (its gas let out cools as it goes, and is warmed back by the glass; the law is the isothermal one)
	MESSAGE("after 10 s the jar at " << p << " Pa; the displacement law " << told << " Pa; the pump's work " << work << " J");
	CHECK(p == doctest::Approx(told).epsilon(0.02));
	// what it did: the gas's isothermal compression from the jar's pressure to the room's over its efficiency, a half
	const double n = (p0 - p) * V / (GAS_CONSTANT * T0);
	CHECK(work > n * GAS_CONSTANT * T0 * std::log(P_ATMOSPHERE / p0) / 0.5);
	CHECK(work < n * GAS_CONSTANT * T0 * std::log(P_ATMOSPHERE / p) / 0.5);
	// switched off, its gas (cooled by its letting out) is warmed back to the room's by the glass, and then it holds
	REQUIRE(j.sim.world().set_pump(j.pump, 0.0, LEAST, 0.5, j.work) == Refusal::None);
	run(j.sim, 600);
	const double warmed = state(j.sim.world(), j.jar).pressure;
	CHECK(warmed > p);
	CHECK(warmed < p * 1.02);
	run(j.sim, 600);
	CHECK(state(j.sim.world(), j.jar).pressure == doctest::Approx(warmed).epsilon(1e-5));
}

TEST_CASE("pump: an ideal pump (efficiency 1, the knob W2 off) on a jar colder than the air it pumps into: its compression priced at the warmer, every invariant on every step, T2 among them (Stage 269)") {
	// priced at the jar's own temperature, its heat in the warmer air fell short of its gas's fall in entropy, and the
	// world's entropy fell: by some 5e-6 J/K a step at a bell jar's sweep
	Jar j = jar_of(3.0, 0.5e-3, 200.0, 0.0, 25.0, 1.0, 273.15);
	for (int i = 0; i < 60 * 5; ++i) {
		const StepTrace trace = j.sim.step();
		const Violations v = check_all(j.sim.world().species(), trace, j.sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), "step " << i << ": " << v[0]);
		for (const Pumped &x : trace.pumped) {
			CHECK(x.to_kelvin > x.kelvin);
			const double priced = x.mol * GAS_CONSTANT * x.to_kelvin * std::log(x.to_pa / x.left_pa);
			CHECK(std::fabs(static_cast<double>(x.work) - priced / JOULE_PER_QUANTUM) <= 0.5 + 1e-9 * priced / JOULE_PER_QUANTUM);
		}
	}
}

TEST_CASE("pump: an open beaker of water at 60 C in the jar, the jar pumped down, boils when the jar comes to its steam's pressure, 20 kPa, cooling as it boils: the jar then stands at the water's own steam pressure (Stage 101)") {
	Jar j = jar_of(3.0, 0.5e-3, 200.0, 50.0, 60.0);
	CHECK(j.sim.world().meta(j.beaker).sealed); // (open to the jar alone, sealed with it)
	run(j.sim, 60 * 40);
	double kelvin = 0.0;
	REQUIRE(j.sim.world().temperature(j.beaker, kelvin));
	const double p = state(j.sim.world(), j.jar).pressure, saturated = table_saturation(kelvin);
	MESSAGE("after 40 s the water at " << kelvin - 273.15 << " C (it began at 60), the jar at " << p << " Pa, the water's steam " << saturated << " Pa");
	CHECK(kelvin < 333.15 - 2.0); // it cooled, boiling
	CHECK(p == doctest::Approx(saturated).epsilon(0.1)); // the pump draws its steam as fast as it boils: near its saturation
}

TEST_CASE("invariant U1: what a pump moved is its giver's gas within its sweep, carrying its enthalpy, its work the compression over its efficiency; it fires on a trace corrupted in each (Stage 101)") {
	Jar j = jar_of(3.0, 0.5e-3, 200.0);
	j.sim.set_checking(false);
	const StepTrace trace = j.sim.step();
	REQUIRE(trace.pumped.size() == 1);
	{
		const Violations clean = check_U1(j.sim.world().species(), trace);
		CHECK_MESSAGE(clean.empty(), (clean.empty() ? std::string() : clean[0]));
	}
	{
		StepTrace bad = trace;
		bad.pumped[0].work += 10;
		CHECK_FALSE(check_U1(j.sim.world().species(), bad).empty());
	}
	{
		StepTrace bad = trace;
		bad.pumped[0].from_pa = 300.0; // (it said the jar stood at 300 Pa: it moved far more than that sweeps)
		CHECK_FALSE(check_U1(j.sim.world().species(), bad).empty());
	}
	{
		StepTrace bad = trace;
		bad.pumped[0].left_pa = bad.pumped[0].from_pa * 1.01; // (its sweep raised the jar's pressure)
		CHECK_FALSE(check_U1(j.sim.world().species(), bad).empty());
	}
	{
		StepTrace bad = trace;
		bad.pumped[0].carried += 5;
		CHECK_FALSE(check_U1(j.sim.world().species(), bad).empty());
	}
	{
		StepTrace bad = trace;
		bad.pumped.clear(); // (it moved what it did not report)
		CHECK_FALSE(check_U1(j.sim.world().species(), bad).empty());
	}
}
