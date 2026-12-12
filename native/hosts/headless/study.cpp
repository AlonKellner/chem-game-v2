// chem_tool study <name>: a stage's physics alone, printed against its closed
// form (GAME_SPEC §2, principle 7: each system validated in isolation). The
// studies drive the core directly; the game itself is played through the C API.
#include "chem/builtin_ids.hpp"
#include "chem/conduit.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

using namespace chem;

// Stage 2: 100 g of water in a 100 g glass flask at 80 C cools in a 20 C room
// through 2 W/K, against Newton's law of cooling.
int cooling() {
	bool ok = false;
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	const CellId flask = b.add_cell("flask");
	const CellId room = b.add_reservoir("room", 293.15);
	b.add_edge(flask, room, PHASES_NONE, 2.0);
	b.set_amount(flask, builtin::water, amount_from_mol(100.0 / 18.015, ok));
	b.set_amount(flask, builtin::glass, amount_from_mol(100.0 / 60.083, ok));
	b.set_temperature(flask, 353.15);
	std::string why;
	auto world = b.build(&why);
	if (!world) {
		std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
		return 1;
	}
	Simulation sim(std::move(*world));
	sim.set_checking(true);
	const double capacity = thermal_state(table, sim.world().snapshot_cell(flask)).heat_capacity;
	double start = 0.0;
	sim.world().temperature(flask, start);
	const Totals genesis = totals(table, sim.world().snapshot());

	std::printf("A flask (100 g water, 100 g glass, %.2f J/K) at 80 C in a 20 C room, 2 W/K; time constant %.1f s\n\n", capacity, capacity / 2.0);
	std::printf("%8s %14s %14s %12s %18s %18s %14s\n", "time s", "simulated C", "Newton's law C", "error K", "flask energy J", "room energy J", "entropy J/K");
	double entropy_made = 0.0;
	double worst = 0.0;
	for (int step = 0; step <= 54000; ++step) {
		if (step % 3600 == 0) {
			double t = 0.0;
			sim.world().temperature(flask, t);
			const double analytic = 293.15 + (start - 293.15) * std::exp(-2.0 * step * STEP_SECONDS / capacity);
			worst = std::fmax(worst, std::fabs(t - analytic));
			std::printf("%8.0f %14.9f %14.9f %12.2e %18.9f %18.9f %14.9f\n", step * STEP_SECONDS, t - 273.15, analytic - 273.15, t - analytic,
					sim.world().energy(flask).joule(), sim.world().energy(room).joule(), entropy_made);
		}
		entropy_made += entropy_change(table, sim.step());
	}
	const Totals end = totals(table, sim.world().snapshot());
	std::printf("\nworst error against Newton's law: %.2e K\n", worst);
	std::printf("world energy: %lld quanta at the start, %lld at the end (%s)\n", static_cast<long long>(genesis.energy), static_cast<long long>(end.energy),
			genesis == end ? "every total identical" : "TOTALS MOVED");
	std::printf("entropy made: %.6f J/K (never negative in any step: invariant T2 was checked on all 54001)\n", entropy_made);

	// the cost of a step, checking off
	Simulation timed(sim);
	timed.set_checking(false);
	const auto t0 = std::chrono::steady_clock::now();
	const int steps = 200000;
	for (int i = 0; i < steps; ++i) {
		timed.step();
	}
	const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / steps;
	std::printf("step cost (this world, checks off, trace built): %.0f ns\n", ns);
	return genesis == end ? 0 : 1;
}

// Stage 3: 5 g of malachite in a 100 g glass flask of air over a flame. One
// sealed cell: the gases stay in it (they leave for the balloon in Stage 4).
int decomposition() {
	bool ok = false;
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	const CellId flask = b.add_cell("flask");
	const CellId flame = b.add_reservoir("flame", 2200.0);
	const CellId room = b.add_reservoir("room", 293.15);
	b.add_edge(flask, flame, PHASES_NONE, 0.2);
	b.add_edge(flask, room, PHASES_NONE, 0.9);
	b.set_amount(flask, builtin::malachite, amount_from_mol(5.0 / 221.114, ok));
	b.set_amount(flask, builtin::glass, amount_from_mol(100.0 / 60.083, ok));
	b.set_amount(flask, builtin::nitrogen, amount_from_mol(0.0080, ok));
	b.set_amount(flask, builtin::oxygen, amount_from_mol(0.0022, ok));
	b.set_temperature(flask, 293.15);
	std::string why;
	auto world = b.build(&why);
	if (!world) {
		std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
		return 1;
	}
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(true);
	const Totals genesis = totals(table, sim.world().snapshot());
	const auto grams = [&](SpeciesId s) { return sim.world().amount(flask, s).mol() * static_cast<double>(table.molar_mass_ug(s)) * 1e-6; };

	std::printf("5 g of malachite in a 100 g glass flask of air; a 2200 K flame through 0.2 W/K, a 20 C room through 0.9 W/K\n");
	std::printf("Cu2CO3(OH)2(s) -> 2 CuO(s) + CO2(g) + H2O(g), first order, Ea 150 kJ/mol\n\n");
	std::printf("%7s %9s %12s %9s %9s %9s %14s %14s %12s\n", "time s", "flask C", "malachite g", "CuO g", "CO2 g", "H2O g", "from flame J", "to room J", "entropy J/K");
	double entropy_made = 0.0;
	for (int step = 0; step <= 72000; ++step) {
		if (step % 3600 == 0) {
			double t = 0.0;
			sim.world().temperature(flask, t);
			std::printf("%7.0f %9.2f %12.6f %9.6f %9.6f %9.6f %14.3f %14.3f %12.4f\n", step * STEP_SECONDS, t - 273.15, grams(builtin::malachite),
					grams(builtin::copper_oxide), grams(builtin::carbon_dioxide), grams(builtin::steam), 0.0 - sim.world().energy(flame).joule(),
					sim.world().energy(room).joule(), entropy_made);
		}
		entropy_made += entropy_change(table, sim.step());
	}
	const Totals end = totals(table, sim.world().snapshot());
	std::printf("\nmass in the world: %.9f g at the start, %.9f g at the end; every element, the mass and the energy %s\n", genesis.mass.grams(), end.mass.grams(),
			genesis == end ? "are the same integers" : "MOVED");
	std::printf("every invariant (C1-C8, T1-T3, S1) was checked on all 72001 steps\n");

	Simulation timed(sim);
	timed.set_checking(false);
	const auto t0 = std::chrono::steady_clock::now();
	const int steps = 200000;
	for (int i = 0; i < steps; ++i) {
		timed.step();
	}
	const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / steps;
	std::printf("step cost (this world: one cell, two reservoirs, seven reactions offered; checks off, trace built): %.0f ns\n", ns);
	return genesis == end ? 0 : 1;
}

// Stage 4: the demo's first stage without its player. 5 g of malachite in a
// 250 mL flask of air with a balloon on its mouth; twenty minutes over the
// flame, then twenty with the burner off.
int balloon() {
	bool ok = false;
	const SpeciesTable &table = builtin_species();
	const double volume = 250e-6;
	const double malachite = 5.0 / 221.114;
	World::Builder b(table);
	const CellId flask = b.add_rigid_cell("flask", volume);
	const CellId bag = b.add_cell("balloon");
	const CellId flame = b.add_reservoir("flame", 2200.0);
	const CellId room = b.add_reservoir("room", 293.15);
	b.add_edge(flask, bag, PHASES_GAS);
	const EdgeId burner = b.add_edge(flask, flame, PHASES_NONE, 0.2);
	b.add_edge(flask, room, PHASES_NONE, 0.9);
	b.add_edge(bag, room, PHASES_NONE, 0.5);
	const double air = P_ATMOSPHERE * (volume - malachite * table.species(builtin::malachite).molar_volume) / (GAS_CONSTANT * 293.15);
	b.set_amount(flask, builtin::malachite, amount_from_mol(malachite, ok));
	b.set_amount(flask, builtin::glass, amount_from_mol(100.0 / 60.083, ok));
	b.set_amount(flask, builtin::nitrogen, amount_from_mol(0.79 * air, ok));
	b.set_amount(flask, builtin::oxygen, amount_from_mol(0.21 * air, ok));
	b.set_temperature(flask, 293.15);
	b.set_amount(bag, builtin::latex, amount_from_mol(2.0 / 68.119, ok));
	b.set_temperature(bag, 293.15);
	std::string why;
	auto world = b.build(&why);
	if (!world) {
		std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
		return 1;
	}
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(true);
	const Totals genesis = totals(table, sim.world().snapshot());
	const auto mol = [&](CellId c, SpeciesId s) { return sim.world().amount(c, s).mol(); };
	const auto celsius = [&](CellId c) {
		double t = 0.0;
		sim.world().temperature(c, t);
		return t - 273.15;
	};

	std::printf("5 g of malachite in a 250 mL flask of air (100 g of glass), a 2 g balloon on its mouth\n");
	std::printf("flame 2200 K through 0.2 W/K for 20 minutes, then off; the room at 20 C takes 0.9 W/K from the flask, 0.5 W/K from the balloon\n\n");
	std::printf("%7s %8s %10s %12s %10s %8s %8s %8s %13s\n", "time s", "flask C", "balloon C", "malachite g", "balloon L", "CO2 %", "H2O %", "air %", "flask gas mol");
	for (int step = 0; step <= 144000; ++step) {
		if (step == 72000) {
			sim.world().set_conductance(burner, 0.0);
			std::printf("%7s burner off\n", "");
		}
		if (step % 7200 == 0) {
			const double co2 = mol(bag, builtin::carbon_dioxide), h2o = mol(bag, builtin::steam);
			const double n2o2 = mol(bag, builtin::nitrogen) + mol(bag, builtin::oxygen);
			const double all = co2 + h2o + n2o2;
			double t = 0.0;
			sim.world().temperature(bag, t);
			const double litres = fill_of(table, sim.world().snapshot_cell(bag), t).gas * 1e3;
			const double flask_gas = mol(flask, builtin::carbon_dioxide) + mol(flask, builtin::steam) + mol(flask, builtin::nitrogen) + mol(flask, builtin::oxygen);
			std::printf("%7.0f %8.2f %10.2f %12.6f %10.4f %8.2f %8.2f %8.2f %13.6f\n", step * STEP_SECONDS, celsius(flask), celsius(bag),
					mol(flask, builtin::malachite) * 221.114, litres, all > 0 ? 100 * co2 / all : 0.0, all > 0 ? 100 * h2o / all : 0.0,
					all > 0 ? 100 * n2o2 / all : 0.0, flask_gas);
		}
		sim.step();
	}
	const Totals end = totals(table, sim.world().snapshot());
	std::printf("\nCO2 made: %.6f g; in the balloon: %.6f g; left in the flask: %.6f g\n",
			(mol(bag, builtin::carbon_dioxide) + mol(flask, builtin::carbon_dioxide)) * 44.009, mol(bag, builtin::carbon_dioxide) * 44.009,
			mol(flask, builtin::carbon_dioxide) * 44.009);
	std::printf("water condensed inside the balloon: %.6f g of the %.6f g made\n", mol(bag, builtin::water) * 18.015,
			(mol(bag, builtin::water) + mol(bag, builtin::steam) + mol(flask, builtin::water) + mol(flask, builtin::steam)) * 18.015);
	std::printf("every element, the mass and the energy %s; every invariant was checked on all 144001 steps\n",
			genesis == end ? "are the same integers as at the start" : "MOVED");

	Simulation timed(sim);
	timed.set_checking(false);
	const auto t0 = std::chrono::steady_clock::now();
	const int steps = 200000;
	for (int i = 0; i < steps; ++i) {
		timed.step();
	}
	const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / steps;
	std::printf("step cost (two cells, two reservoirs, the reaction table; checks off, trace built): %.0f ns\n", ns);
	return genesis == end ? 0 : 1;
}

// Stage 5: the demo's third stage without its player or its salt. 100 g of
// water in a flask over a flame, a condenser over a beaker, the open air.
int distillation() {
	bool ok = false;
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	const CellId flask = b.add_rigid_cell("flask", 250e-6);
	const CellId condenser = b.add_rigid_cell("condenser", 50e-6);
	const CellId beaker = b.add_rigid_cell("beaker", 250e-6);
	const CellId air = b.add_cell("air");
	const CellId flame = b.add_reservoir("flame", 2200.0);
	const CellId coolant = b.add_reservoir("coolant", 288.15);
	const CellId room = b.add_reservoir("room", 293.15);
	b.add_edge(flask, condenser, PHASES_GAS);
	b.add_edge(condenser, air, PHASES_GAS);
	b.add_edge(beaker, air, PHASES_GAS);
	b.add_drain(condenser, beaker);
	b.add_edge(flask, flame, PHASES_NONE, 0.25);
	b.add_edge(flask, room, PHASES_NONE, 0.9);
	b.add_edge(condenser, coolant, PHASES_NONE, 10.0);
	b.add_edge(beaker, room, PHASES_NONE, 0.5);
	b.add_edge(air, room, PHASES_NONE, 1000.0);
	const double liquid = 100.0 / 18.015;
	const auto air_in = [&](CellId cell, double volume) {
		const double n = P_ATMOSPHERE * volume / (GAS_CONSTANT * 293.15);
		b.set_amount(cell, builtin::nitrogen, amount_from_mol(0.79 * n, ok)).set_amount(cell, builtin::oxygen, amount_from_mol(0.21 * n, ok));
	};
	b.set_amount(flask, builtin::water, amount_from_mol(liquid, ok)).set_amount(flask, builtin::glass, amount_from_mol(100.0 / 60.083, ok));
	air_in(flask, 250e-6 - liquid * table.species(builtin::water).molar_volume);
	b.set_temperature(flask, 293.15);
	b.set_amount(condenser, builtin::glass, amount_from_mol(50.0 / 60.083, ok));
	air_in(condenser, 50e-6);
	b.set_temperature(condenser, 293.15);
	b.set_amount(beaker, builtin::glass, amount_from_mol(80.0 / 60.083, ok));
	air_in(beaker, 250e-6);
	b.set_temperature(beaker, 293.15);
	b.set_amount(air, builtin::nitrogen, amount_from_mol(790.0, ok)).set_amount(air, builtin::oxygen, amount_from_mol(210.0, ok));
	b.set_temperature(air, 293.15);
	std::string why;
	auto world = b.build(&why);
	if (!world) {
		std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
		return 1;
	}
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(true);
	const Totals genesis = totals(table, sim.world().snapshot());
	const auto grams = [&](CellId c, SpeciesId s) { return sim.world().amount(c, s).mol() * 18.015; };
	const auto celsius = [&](CellId c) {
		double t = 0.0;
		sim.world().temperature(c, t);
		return t - 273.15;
	};
	const auto vapour = [&](CellId c) {
		const double w = sim.world().amount(c, builtin::steam).mol();
		const double all = w + sim.world().amount(c, builtin::nitrogen).mol() + sim.world().amount(c, builtin::oxygen).mol();
		return all > 0.0 ? 100.0 * w / all : 0.0;
	};

	std::printf("100 g of water in a 250 mL flask; flame 2200 K through 0.25 W/K; a 50 mL condenser, coolant 15 C through 10 W/K; a beaker under its outlet\n\n");
	std::printf("%7s %8s %14s %12s %12s %14s %10s %14s %16s\n", "time s", "flask C", "flask water g", "flask vap %", "condenser C", "condenser vap %", "beaker C", "beaker water g",
			"vapour to air g");
	for (int step = 0; step <= 46800; ++step) {
		if (step % 3600 == 0) {
			std::printf("%7.0f %8.2f %14.4f %12.2f %12.2f %14.2f %10.2f %14.4f %16.6f\n", step * STEP_SECONDS, celsius(flask), grams(flask, builtin::water), vapour(flask),
					celsius(condenser), vapour(condenser), celsius(beaker), grams(beaker, builtin::water), grams(air, builtin::steam) + grams(air, builtin::water));
		}
		sim.step();
	}
	const Totals end = totals(table, sim.world().snapshot());
	const double boiled = 100.0 - grams(flask, builtin::water) - grams(flask, builtin::steam);
	std::printf("\nleft the flask: %.4f g; in the beaker as liquid: %.4f g (%.2f%%); the rest is vapour in the condenser, the beaker and the air\n", boiled,
			grams(beaker, builtin::water), 100.0 * grams(beaker, builtin::water) / boiled);
	std::printf("the coolant took %.1f kJ; the flame gave %.1f kJ\n", sim.world().energy(coolant).joule() / 1000.0, (0.0 - sim.world().energy(flame).joule()) / 1000.0);
	std::printf("every element, the mass and the energy %s; every invariant (now with P1 and V2) was checked on all 46801 steps\n",
			genesis == end ? "are the same integers as at the start" : "MOVED");

	Simulation timed(sim);
	timed.set_checking(false);
	const auto t0 = std::chrono::steady_clock::now();
	const int steps = 200000;
	for (int i = 0; i < steps; ++i) {
		timed.step();
	}
	const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / steps;
	std::printf("step cost (four cells, three reservoirs, the reaction table; checks off, trace built): %.0f ns\n", ns);
	return genesis == end ? 0 : 1;
}

std::vector<Reaction> shipped() {
	return std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end());
}

double celsius_of(const World &world, CellId cell) {
	double t = 0.0;
	world.temperature(cell, t);
	return t - 273.15;
}

// mol of a dissolved species per kg of the cell's water
double molality(const World &world, CellId cell, SpeciesId solute) {
	const double kg = world.amount(cell, builtin::water).mol() * 0.018015;
	return kg > 0.0 ? world.amount(cell, solute).mol() / kg : 0.0;
}

// Stage 6: the demo's second stage without its player. 3.6 g of CuO powder
// (the malachite's 2.5 million grains) under 100 mL of 1 M sulfuric acid, in
// an open flask: cold and still, cold and stirred, warm and stirred.
int dissolution() {
	bool ok = false;
	const SpeciesTable &table = builtin_species();
	std::printf("3.597 g of CuO in 2.5 million grains under 100 mL of 1 M sulfuric acid (0.1 mol in 96.2 g of water), a 250 mL flask open to the air\n");
	std::printf("CuO(s) + H2SO4(aq) -> CuSO4(aq) + H2O(l), at the oxide's surface, proportional to the acid's molality and to the stirring\n\n");
	const struct {
		const char *name;
		double start, mixing, flame;
	} runs[] = { { "20 C, still", 293.15, 1.0, 0.0 }, { "20 C, stirred (x3)", 293.15, 3.0, 0.0 }, { "gentle flame, stirred (x3)", 293.15, 3.0, 0.05 } };
	int status = 0;
	for (const auto &run : runs) {
		World::Builder b(table);
		const CellId flask = b.add_rigid_cell("flask", 250e-6);
		const CellId air = b.add_cell("air");
		const CellId flame = b.add_reservoir("flame", 2200.0);
		const CellId room = b.add_reservoir("room", 293.15);
		b.add_edge(flask, air, PHASES_GAS);
		b.add_edge(flask, flame, PHASES_NONE, run.flame);
		b.add_edge(flask, room, PHASES_NONE, 0.9);
		b.add_edge(air, room, PHASES_NONE, 1000.0);
		const double oxide = 3.597 / 79.545, water = 96.2 / 18.015;
		b.set_amount(flask, builtin::copper_oxide, amount_from_mol(oxide, ok)).set_particles(flask, builtin::copper_oxide, 2500000);
		b.set_amount(flask, builtin::water, amount_from_mol(water, ok)).set_amount(flask, builtin::sulfuric_acid_aq, amount_from_mol(0.1, ok));
		b.set_amount(flask, builtin::glass, amount_from_mol(100.0 / 60.083, ok));
		const double gas = P_ATMOSPHERE * (250e-6 - water * table.species(builtin::water).molar_volume - oxide * table.species(builtin::copper_oxide).molar_volume) /
				(GAS_CONSTANT * run.start);
		b.set_amount(flask, builtin::nitrogen, amount_from_mol(0.79 * gas, ok)).set_amount(flask, builtin::oxygen, amount_from_mol(0.21 * gas, ok));
		b.set_temperature(flask, run.start);
		b.set_amount(air, builtin::nitrogen, amount_from_mol(790.0, ok)).set_amount(air, builtin::oxygen, amount_from_mol(210.0, ok));
		b.set_temperature(air, 293.15);
		std::string why;
		auto world = b.build(&why);
		if (!world) {
			std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
			return 1;
		}
		world->set_mixing(flask, run.mixing);
		Simulation sim(std::move(*world), shipped());
		sim.set_checking(true);
		const Totals genesis = totals(table, sim.world().snapshot());
		std::printf("%s\n%8s %8s %10s %14s %14s %12s\n", run.name, "time s", "flask C", "CuO g", "CuSO4 mol/kg", "acid mol/kg", "grain um");
		double half = 0.0, done = 0.0;
		for (int step = 0; step <= 60 * 3600; ++step) {
			const double left = sim.world().amount(flask, builtin::copper_oxide).mol() / oxide;
			if (half == 0.0 && left <= 0.5) {
				half = step * STEP_SECONDS;
			}
			if (done == 0.0 && left <= 0.01) {
				done = step * STEP_SECONDS;
			}
			if (step % (60 * 300) == 0 && (done == 0.0 || step * STEP_SECONDS < done + 300.0)) {
				std::printf("%8.0f %8.2f %10.5f %14.5f %14.5f %12.3f\n", step * STEP_SECONDS, celsius_of(sim.world(), flask), left * 3.597,
						molality(sim.world(), flask, builtin::copper_sulfate_aq), molality(sim.world(), flask, builtin::sulfuric_acid_aq),
						particle_diameter(table, sim.world().snapshot_cell(flask), builtin::copper_oxide) * 1e6);
			}
			sim.step();
		}
		std::printf("half dissolved at %.0f s, 99%% at %.0f s; totals %s\n\n", half, done, totals(table, sim.world().snapshot()) == genesis ? "unchanged" : "MOVED");
		status |= totals(table, sim.world().snapshot()) == genesis ? 0 : 1;
	}
	return status;
}

// Stage 6: the demo's third stage without its player. The solution of stage 2
// is boiled down through the condenser, then left to cool.
int crystals() {
	bool ok = false;
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	const CellId flask = b.add_rigid_cell("flask", 250e-6);
	const CellId condenser = b.add_rigid_cell("condenser", 50e-6);
	const CellId beaker = b.add_rigid_cell("beaker", 250e-6);
	const CellId air = b.add_cell("air");
	const CellId flame = b.add_reservoir("flame", 2200.0);
	const CellId coolant = b.add_reservoir("coolant", 288.15);
	const CellId room = b.add_reservoir("room", 293.15);
	b.add_edge(flask, condenser, PHASES_GAS);
	b.add_edge(condenser, air, PHASES_GAS);
	b.add_edge(beaker, air, PHASES_GAS);
	b.add_drain(condenser, beaker);
	const EdgeId burner = b.add_edge(flask, flame, PHASES_NONE, 0.25);
	b.add_edge(flask, room, PHASES_NONE, 0.9);
	b.add_edge(condenser, coolant, PHASES_NONE, 10.0);
	b.add_edge(beaker, room, PHASES_NONE, 0.5);
	b.add_edge(air, room, PHASES_NONE, 1000.0);
	// stage 2's flask: 0.0452 mol of CuO dissolved in 100 mL of 1 M acid
	const double water = (96.2 + 0.8146) / 18.015, salt = 3.597 / 79.545, acid = 0.1 - salt;
	const auto air_in = [&](CellId cell, double volume) {
		const double n = P_ATMOSPHERE * volume / (GAS_CONSTANT * 293.15);
		b.set_amount(cell, builtin::nitrogen, amount_from_mol(0.79 * n, ok)).set_amount(cell, builtin::oxygen, amount_from_mol(0.21 * n, ok));
	};
	b.set_amount(flask, builtin::water, amount_from_mol(water, ok)).set_amount(flask, builtin::copper_sulfate_aq, amount_from_mol(salt, ok));
	b.set_amount(flask, builtin::sulfuric_acid_aq, amount_from_mol(acid, ok)).set_amount(flask, builtin::glass, amount_from_mol(100.0 / 60.083, ok));
	air_in(flask, 250e-6 - water * table.species(builtin::water).molar_volume);
	b.set_temperature(flask, 293.15);
	b.set_amount(condenser, builtin::glass, amount_from_mol(50.0 / 60.083, ok));
	air_in(condenser, 50e-6);
	b.set_temperature(condenser, 293.15);
	b.set_amount(beaker, builtin::glass, amount_from_mol(80.0 / 60.083, ok));
	air_in(beaker, 250e-6);
	b.set_temperature(beaker, 293.15);
	b.set_amount(air, builtin::nitrogen, amount_from_mol(790.0, ok)).set_amount(air, builtin::oxygen, amount_from_mol(210.0, ok));
	b.set_temperature(air, 293.15);
	std::string why;
	auto world = b.build(&why);
	if (!world) {
		std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
		return 1;
	}
	Simulation sim(std::move(*world), shipped());
	sim.set_checking(true);
	const Totals genesis = totals(table, sim.world().snapshot());
	const auto grams = [&](CellId c, SpeciesId s) { return sim.world().amount(c, s).mol() * static_cast<double>(table.molar_mass_ug(s)) * 1e-6; };

	std::printf("stage 2's flask: %.4f mol of CuSO4 and %.4f mol of sulfuric acid in %.1f g of water; flame 2200 K through 0.25 W/K; condenser and beaker\n", salt, acid,
			water * 18.015);
	std::printf("the burner goes off when 14 g of water is left in the flask\n\n");
	std::printf("%7s %8s %13s %14s %13s %12s %12s %14s %12s\n", "time s", "flask C", "flask water g", "CuSO4 mol/kg", "crystals g", "crystals", "size um", "anhydrous g",
			"beaker g");
	bool lit = true;
	for (int step = 0; step <= 60 * 3600; ++step) {
		if (lit && grams(flask, builtin::water) < 14.0) {
			sim.world().set_conductance(burner, 0.0);
			lit = false;
			std::printf("%7.0f burner off\n", step * STEP_SECONDS);
		}
		if (step % (60 * 180) == 0) {
			std::printf("%7.0f %8.2f %13.4f %14.4f %13.5f %12lld %12.2f %14.5f %12.4f\n", step * STEP_SECONDS, celsius_of(sim.world(), flask), grams(flask, builtin::water),
					molality(sim.world(), flask, builtin::copper_sulfate_aq), grams(flask, builtin::copper_sulfate_pentahydrate),
					static_cast<long long>(sim.world().particles(flask, builtin::copper_sulfate_pentahydrate)),
					particle_diameter(table, sim.world().snapshot_cell(flask), builtin::copper_sulfate_pentahydrate) * 1e6, grams(flask, builtin::copper_sulfate),
					grams(beaker, builtin::water));
		}
		sim.step();
	}
	const Totals end = totals(table, sim.world().snapshot());
	const double crop = grams(flask, builtin::copper_sulfate_pentahydrate);
	std::printf("\ncrystals: %.4f g of CuSO4.5H2O in %lld crystals of %.1f um (%.1f%% of the copper); the most the copper could give is %.4f g\n", crop,
			static_cast<long long>(sim.world().particles(flask, builtin::copper_sulfate_pentahydrate)),
			particle_diameter(table, sim.world().snapshot_cell(flask), builtin::copper_sulfate_pentahydrate) * 1e6, 100.0 * crop / (salt * 249.677), salt * 249.677);
	std::printf("mother liquor: %.4f g of water, %.4f mol/kg CuSO4, %.4f mol/kg sulfuric acid\n", grams(flask, builtin::water), molality(sim.world(), flask, builtin::copper_sulfate_aq),
			molality(sim.world(), flask, builtin::sulfuric_acid_aq));
	std::printf("beaker: %.4f g of water and no other liquid or solid\n", grams(beaker, builtin::water));
	std::printf("every element, the mass and the energy %s; every invariant was checked on all %d steps\n", genesis == end ? "are the same integers as at the start" : "MOVED",
			60 * 3600 + 1);
	return genesis == end ? 0 : 1;
}

// Stage 41: the heat of solution (GAME_SPEC §4.2, §13.7). A salt tipped into a
// beaker of water and stirred: the anhydrous salt warms it, the pentahydrate
// cools it. Nothing is added by hand: the enthalpies of formation decide, and
// the closed form is the beaker's heat capacity taking the heat of solution.
double heat_of_change(const SpeciesTable &table, const CellState &before, const CellState &after, double kelvin); // (below)

int solution_heat() {
	bool ok = false;
	const SpeciesTable &table = builtin_species();
	const auto hf = [&](SpeciesId s) { return table.species(s).hf; };
	const struct {
		const char *name;
		SpeciesId salt;
		int waters;
		double grams;
	} runs[] = { { "anhydrous CuSO4", builtin::copper_sulfate, 0, 8.0 }, { "CuSO4.5H2O", builtin::copper_sulfate_pentahydrate, 5, 12.5 } };
	std::printf("a salt tipped into 50 g of water in an 80 g glass beaker at 20 C, stirred (x3); adiabatic, then losing 0.5 W/K to a 20 C room\n\n");
	int status = 0;
	for (const auto &run : runs) {
		const double n = run.grams / (static_cast<double>(table.molar_mass_ug(run.salt)) * 1e-6);
		const auto cp = [&](SpeciesId s) { return table.species(s).cp; };
		const double dissolve = hf(builtin::copper_sulfate_aq) + run.waters * hf(builtin::water) - hf(run.salt); // J/mol, at 25 C
		// at 20 C: the heat capacities are constant (§10), so the heat of solution moves by their change
		const double at_20 = dissolve + (cp(builtin::copper_sulfate_aq) + run.waters * cp(builtin::water) - cp(run.salt)) * (293.15 - 298.15);
		for (const double loss : { 0.0, 0.5 }) {
			World::Builder b(table);
			const CellId beaker = b.add_rigid_cell("beaker", 250e-6);
			const CellId air = b.add_cell("air");
			const CellId room = b.add_reservoir("room", 293.15);
			b.add_edge(beaker, air, PHASES_GAS);
			if (loss > 0.0) {
				b.add_edge(beaker, room, PHASES_NONE, loss);
			}
			const double water = 50.0 / 18.015;
			b.set_amount(beaker, builtin::water, amount_from_mol(water, ok)).set_amount(beaker, builtin::glass, amount_from_mol(80.0 / 60.083, ok));
			b.set_amount(beaker, run.salt, amount_from_mol(n, ok)).set_particles(beaker, run.salt, 2000000);
			const double gas = P_ATMOSPHERE * (250e-6 - water * table.species(builtin::water).molar_volume - n * table.species(run.salt).molar_volume) / (GAS_CONSTANT * 293.15);
			b.set_amount(beaker, builtin::nitrogen, amount_from_mol(0.79 * gas, ok)).set_amount(beaker, builtin::oxygen, amount_from_mol(0.21 * gas, ok));
			b.set_temperature(beaker, 293.15);
			b.set_amount(air, builtin::nitrogen, amount_from_mol(790.0, ok)).set_amount(air, builtin::oxygen, amount_from_mol(210.0, ok));
			b.set_temperature(air, 293.15);
			b.set_mixing(beaker, 3.0);
			std::string why;
			auto world = b.build(&why);
			if (!world) {
				std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
				return 1;
			}
			Simulation sim(std::move(*world), shipped());
			sim.set_checking(true);
			const Totals genesis = totals(table, sim.world().snapshot());
			const CellState start = sim.world().snapshot_cell(beaker); // (Stage 341) what the closed forms are taken from
			std::printf("%s, %.4f mol (%.1f g); heat of solution from the tables %+.2f kJ/mol at 25 C, %+.2f at 20 C; %s\n", run.name, n, run.grams, dissolve * 1e-3, at_20 * 1e-3,
					loss > 0.0 ? "losing heat to the room" : "adiabatic");
			std::printf("%8s %9s %10s %14s %14s %14s\n", "time s", "beaker C", "salt g", "CuSO4 mol/kg", "closed form C", "other solids g");
			double extreme = 20.0, half = 0.0, done = 0.0;
			for (int step = 0; step <= 60 * 1800; ++step) {
				const double c = celsius_of(sim.world(), beaker);
				extreme = run.waters == 0 ? std::fmax(extreme, c) : std::fmin(extreme, c);
				const double left = sim.world().amount(beaker, run.salt).mol() / n;
				if (half == 0.0 && left <= 0.5) {
					half = step * STEP_SECONDS;
				}
				if (done == 0.0 && left <= 0.01) {
					done = step * STEP_SECONDS;
				}
				if (step % (60 * 60) == 0 && (step <= 60 * 600 || step % (60 * 300) == 0)) {
					// the closed form: the heat the dissolved part took, over what the beaker holds now; (Stage 341) the
					// solution's excess with it: what the beaker's composition now holds at 20 C against what it began as
					const double capacity = thermal_state(table, sim.world().snapshot_cell(beaker)).heat_capacity;
					double others = 0.0;
					for (const SpeciesId s : { builtin::copper_sulfate, builtin::copper_sulfate_monohydrate, builtin::copper_sulfate_trihydrate,
								 builtin::copper_sulfate_pentahydrate }) {
						if (s != run.salt) {
							others += sim.world().amount(beaker, s).mol() * static_cast<double>(table.molar_mass_ug(s)) * 1e-6;
						}
					}
					std::printf("%8.0f %9.3f %10.4f %14.5f %14.3f %14.5f\n", step * STEP_SECONDS, c, left * run.grams, molality(sim.world(), beaker, builtin::copper_sulfate_aq),
							20.0 - heat_of_change(table, start, sim.world().snapshot_cell(beaker), 293.15) / capacity, others);
				}
				sim.step();
			}
			const bool same = totals(table, sim.world().snapshot()) == genesis;
			std::printf("%s %.3f C (%+.3f K); half dissolved at %.0f s, 99%% at %.0f s; totals %s\n", run.waters == 0 ? "warmest" : "coldest", extreme, extreme - 20.0, half,
					done, same ? "unchanged" : "MOVED");
			status |= same ? 0 : 1;
			if (loss == 0.0) {
				// adiabatic: all of it dissolved, the beaker is where the closed form puts it (within the little the
				// steam and the air over the water take: 0.1 K)
				const double capacity = thermal_state(table, sim.world().snapshot_cell(beaker)).heat_capacity;
				const double closed = 20.0 - heat_of_change(table, start, sim.world().snapshot_cell(beaker), 293.15) / capacity, off = celsius_of(sim.world(), beaker) - closed;
				std::printf("closed form %.3f C: off by %+.3f K (%s)\n", closed, off, std::fabs(off) < 0.1 && done > 0.0 ? "within 0.1 K" : "MORE THAN 0.1 K, OR NOT ALL DISSOLVED");
				status |= std::fabs(off) < 0.1 && done > 0.0 ? 0 : 1;
			}
			std::printf("\n");
		}
	}
	return status;
}

// (Stage 63) the heat a step's change of composition gives out at a temperature, from the tables alone: the sum
// over every species of its change times its enthalpy there (negative: given out); (Stage 341) with each state's
// solution's excess, L + J (T - T0), as the cell's energy holds it (enthalpy_at)
double heat_of_change(const SpeciesTable &table, const CellState &before, const CellState &after, double kelvin) {
	bool ok_before = false, ok_after = false;
	return enthalpy_at(table, after, kelvin, ok_after) - enthalpy_at(table, before, kelvin, ok_before);
}

// Stage 43: a titration (GAME_SPEC §9). 25 mL of 1 M sulfuric acid and 1 M sodium hydroxide added to it, mixed
// at 20 C and settled in a step: the pH against what is left over of either, the warmth against the heat of the
// waters made. The neutralisation is a fast equilibrium, so each mixture is the step's end.
int neutralisation() {
	bool ok = false;
	const SpeciesTable &table = builtin_species();
	const auto hf = [&](SpeciesId x) { return table.species(x).hf; };
	const auto cp = [&](SpeciesId x) { return table.species(x).cp; };
	const double heat = hf(builtin::sodium_sulfate_aq) + 2.0 * hf(builtin::water) - hf(builtin::sulfuric_acid_aq) - 2.0 * hf(builtin::sodium_hydroxide_aq) +
			(cp(builtin::sodium_sulfate_aq) + 2.0 * cp(builtin::water) - cp(builtin::sulfuric_acid_aq) - 2.0 * cp(builtin::sodium_hydroxide_aq)) * (293.15 - T0);
	std::printf("25 mL of 1 M sulfuric acid (0.025 mol in 24.05 g of water), 1 M sodium hydroxide (0.001 mol in 0.96 g of water a mL) added, mixed at 20 C\n");
	std::printf("H2SO4(aq) + 2 NaOH(aq) -> Na2SO4(aq) + 2 H2O(l): %.2f kJ at 20 C, %.2f kJ a water; Kw %.4g at 20 C (pKw %.3f)\n\n", heat * 1e-3, heat * 5e-4,
			water_ionisation(table, 293.15), -std::log10(water_ionisation(table, 293.15)));
	std::printf("(in ions, Stage 63: H+ + OH- -> H2O, %.2f kJ a water; the acid's second hydrogen held in part as bisulfate)\n\n",
			(hf(builtin::water) - hf(builtin::hydrogen_ion) - hf(builtin::hydroxide_ion)) * 1e-3);
	std::printf("%8s %10s %12s %12s %10s %12s %10s\n", "base mL", "pH", "ideal pH", "C", "closed C", "HSO4- mol", "invariants");
	int status = 0;
	for (int ml = 0; ml <= 70; ml += (ml >= 44 && ml < 56) ? 1 : 4) {
		const double base = 0.001 * ml, water = (24.05 + 0.96 * ml) / 18.015;
		World::Builder b(table);
		const CellId beaker = b.add_cell("beaker");
		b.set_amount(beaker, builtin::water, amount_from_mol(water, ok)).set_amount(beaker, builtin::sulfuric_acid_aq, amount_from_mol(0.025, ok));
		if (base > 0.0) {
			b.set_amount(beaker, builtin::sodium_hydroxide_aq, amount_from_mol(base, ok));
		}
		b.set_temperature(beaker, 293.15);
		std::string why;
		auto world = b.build(&why);
		if (!world) {
			std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
			return 1;
		}
		Simulation sim(std::move(*world), shipped());
		const Totals genesis = totals(table, sim.world().snapshot());
		std::vector<Reaction> equilibria;
		for (const Reaction &r : builtin_reactions()) {
			if (r.kinetics().law == Kinetics::Law::Equilibrium) {
				equilibria.push_back(r);
			}
		}
		const StepTrace trace = sim.step();
		const bool clean = check_all(table, trace, equilibria).empty() && totals(table, sim.world().snapshot()) == genesis;
		const CellState &end = sim.world().snapshot_cell(beaker);
		double kelvin = 0.0, p = 0.0;
		sim.world().temperature(beaker, kelvin);
		if (!ph(table, end, kelvin, p)) {
			std::fprintf(stderr, "chem_tool: no pH\n");
			return 1;
		}
		// the closed form: the heat of what the step made and used (the waters, and the bisulfate's share), at 20 C
		const double closed = 20.0 - heat_of_change(table, trace.before.cells[static_cast<size_t>(beaker.index)], end, 293.15) / thermal_state(table, end).heat_capacity;
		// the ideal: what is left over at unit activity, or water's own ions
		const double kg = water * 0.018015, left = (0.05 - base) / kg;
		const double kw = water_ionisation(table, kelvin);
		const double ideal = left > 0.0 ? -std::log10(0.5 * left + std::sqrt(0.25 * left * left + kw)) : -std::log10(kw / (-0.5 * left + std::sqrt(0.25 * left * left + kw)));
		std::printf("%8d %10.3f %12.3f %12.3f %10.3f %12.5f %10s\n", ml, p, ideal, kelvin - 273.15, closed, static_cast<double>(end.amount[static_cast<size_t>(builtin::hydrogen_sulfate_ion.index)]) * MOL_PER_QUANTUM,
				clean ? "hold" : "BROKEN");
		status |= clean ? 0 : 1;
		status |= std::abs(kelvin - 273.15 - closed) < 0.02 ? 0 : 1;
		// the jump: acid a mL short of the equivalence, near neutral at it, base a mL past (at it, a little over 7: the
		// sulfate made is the bisulfate's base, Stage 63)
		if ((ml == 49 && !(p < 3.0)) || (ml == 50 && !(p > 7.0 && p < 7.6)) || (ml == 51 && !(p > 11.0))) {
			status |= 1;
		}
	}
	std::printf("\n%s\n", status == 0 ? "every mixture settled with its invariants holding, within 0.02 K of the closed form; the pH jumps across 50 mL" : "A MIXTURE FAILED");
	return status;
}

// Precipitation (GAME_SPEC §9, Stage 44): 25 mL of 0.2 M copper sulfate (0.005 mol in 25 g of water), 1 M sodium
// hydroxide added; each mixture settled in one step: the hydroxide made against the closed form (half the base,
// up to the copper), the warmth against the tables' heat, the copper left and the pH. Then the hydroxide held at a
// temperature, its half-life against the first-order closed form.
int precipitation() {
	bool ok = false;
	const SpeciesTable &table = builtin_species();
	const auto hf = [&](SpeciesId x) { return table.species(x).hf; };
	const auto cp = [&](SpeciesId x) { return table.species(x).cp; };
	const double heat = hf(builtin::copper_hydroxide) + hf(builtin::sodium_sulfate_aq) - hf(builtin::copper_sulfate_aq) - 2.0 * hf(builtin::sodium_hydroxide_aq) +
			(cp(builtin::copper_hydroxide) + cp(builtin::sodium_sulfate_aq) - cp(builtin::copper_sulfate_aq) - 2.0 * cp(builtin::sodium_hydroxide_aq)) * (293.15 - T0);
	const double grams = 97.561; // Cu(OH)2, g/mol
	std::printf("25 mL of 0.2 M copper sulfate (0.005 mol in 25 g of water), 1 M sodium hydroxide (0.001 mol in 0.96 g of water a mL) added, mixed at 20 C\n");
	std::printf("CuSO4(aq) + 2 NaOH(aq) -> Cu(OH)2(s) + Na2SO4(aq): %.2f kJ at 20 C (in ions, Stage 63: Cu2+ + 2 OH- -> Cu(OH)2)\n\n", heat * 1e-3);
	std::printf("%8s %12s %12s %14s %8s %10s %10s %10s\n", "base mL", "Cu(OH)2 g", "closed g", "Cu left mol", "pH", "C", "closed C", "invariants");
	std::vector<Reaction> equilibria;
	for (const Reaction &r : builtin_reactions()) {
		if (r.kinetics().law == Kinetics::Law::Equilibrium) {
			equilibria.push_back(r);
		}
	}
	int status = 0;
	for (int ml = 0; ml <= 14; ++ml) {
		const double base = 0.001 * ml, water = (25.0 + 0.96 * ml) / 18.015;
		World::Builder b(table);
		const CellId beaker = b.add_cell("beaker");
		b.set_amount(beaker, builtin::water, amount_from_mol(water, ok)).set_amount(beaker, builtin::copper_sulfate_aq, amount_from_mol(0.005, ok));
		if (base > 0.0) {
			b.set_amount(beaker, builtin::sodium_hydroxide_aq, amount_from_mol(base, ok));
		}
		b.set_temperature(beaker, 293.15);
		std::string why;
		auto world = b.build(&why);
		if (!world) {
			std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
			return 1;
		}
		Simulation sim(std::move(*world), shipped());
		const Totals genesis = totals(table, sim.world().snapshot());
		const StepTrace trace = sim.step();
		const Violations broken = check_all(table, trace, equilibria);
		for (const std::string &v : broken) {
			std::fprintf(stderr, "chem_tool: %d mL: %s\n", ml, v.c_str());
		}
		const bool clean = broken.empty() && totals(table, sim.world().snapshot()) == genesis;
		const CellState &end = sim.world().snapshot_cell(beaker);
		double kelvin = 0.0, p = 0.0;
		sim.world().temperature(beaker, kelvin);
		if (!ph(table, end, kelvin, p)) {
			std::fprintf(stderr, "chem_tool: no pH\n");
			return 1;
		}
		const auto mol = [&](SpeciesId x) { return static_cast<double>(end.amount[static_cast<size_t>(x.index)]) * MOL_PER_QUANTUM; };
		const double made = std::min(0.005, 0.5 * base), hydroxide = mol(builtin::copper_hydroxide);
		const double copper = mol(builtin::copper_ion) + mol(builtin::copper_hydroxide_ion); // what is dissolved of it
		const double closed = 20.0 - heat_of_change(table, trace.before.cells[static_cast<size_t>(beaker.index)], end, 293.15) / thermal_state(table, end).heat_capacity;
		std::printf("%8d %12.5f %12.5f %14.4g %8.3f %10.3f %10.3f %10s\n", ml, hydroxide * grams, made * grams, copper, p, kelvin - 273.15, closed,
				clean ? "hold" : "BROKEN");
		status |= clean ? 0 : 1;
		// the base all taken, by the balance of protons: the solid, copper's hydroxo ion and what is free, less the
		// hydrogen ions freed (Stage 63)
		// (Stage 92) and copper's hydroxo complexes in strong base (and any oxide: CuO + H2O is the hydroxide)
		const double bound = 2.0 * hydroxide + mol(builtin::copper_hydroxide_ion) + 3.0 * mol(builtin::copper_trihydroxo) + 4.0 * mol(builtin::copper_tetrahydroxo) +
				2.0 * mol(builtin::copper_oxide) + mol(builtin::hydroxide_ion) - mol(builtin::hydrogen_ion) - mol(builtin::hydrogen_sulfate_ion);
		status |= std::abs(bound - base) < 1e-9 ? 0 : 1;
		// the hydroxide the base's half up to the copper, within what copper's hydroxo ion holds of it where copper is left
		status |= std::abs(hydroxide - made) < 0.02 * made + 2e-6 ? 0 : 1;
		status |= std::abs(kelvin - 273.15 - closed) < 0.02 ? 0 : 1;
		if (ml >= 11 && !(copper < 1e-11 && p > 12.0)) {
			status |= 1; // past the equivalence, no copper is left in the solution (the last quantum, the equilibrium's own)
		}
	}
	// the hydroxide held at a temperature in dry nitrogen, through a furnace's wall
	std::printf("\nCu(OH)2(s) -> CuO(s) + H2O(g), first order (Fukuda et al. 2019): held in dry nitrogen\n%8s %14s %14s\n", "C", "half-life s", "closed s");
	const Kinetics &k = builtin_reactions()[static_cast<size_t>(builtin::reaction::hydroxide_dehydration)].kinetics();
	for (const double celsius : { 100.0, 125.0, 150.0 }) {
		const double kelvin = celsius + 273.15, closed = std::log(2.0) / (k.prefactor * std::exp(-k.activation / (GAS_CONSTANT * kelvin)));
		World::Builder b(table);
		const CellId cell = b.add_cell("pan");
		const CellId bath = b.add_reservoir("furnace", kelvin);
		b.add_edge(cell, bath, PHASES_NONE, 1e6);
		b.set_amount(cell, builtin::copper_hydroxide, amount_from_mol(1e-6, ok)).set_amount(cell, builtin::glass, amount_from_mol(100.0, ok));
		b.set_amount(cell, builtin::nitrogen, amount_from_mol(1.0, ok)).set_temperature(cell, kelvin);
		std::string why;
		auto world = b.build(&why);
		if (!world) {
			std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
			return 1;
		}
		Simulation sim(std::move(*world), shipped());
		sim.set_step_seconds(std::min(1.0, closed / 200.0));
		const double n0 = sim.world().amount(cell, builtin::copper_hydroxide).mol();
		double t = 0.0;
		while (sim.world().amount(cell, builtin::copper_hydroxide).mol() > 0.5 * n0 && t < 20.0 * closed) {
			sim.step();
			t += sim.step_seconds();
		}
		std::printf("%8.0f %14.1f %14.1f\n", celsius, t, closed);
		status |= std::abs(t / closed - 1.0) < 0.02 ? 0 : 1;
	}
	std::printf("\n%s\n", status == 0 ? "every mixture settled with its invariants holding, the hydroxide and the warmth at the closed forms; the half-lives at theirs" : "A MIXTURE FAILED");
	return status;
}

// Stage 65 (GAME_SPEC §10, curriculum 20): a solution's conductivity. KCl and HCl at 25 C against Onsager's limiting
// law and what Shedlovsky and Hamer and DeWane measured; acetic acid against Ostwald's dilution law (its K from the
// conductivity alone, as MacInnes and Shedlovsky read theirs); then a conductometric titration, 50 mL of 0.01 M HCl
// and 0.1 M NaOH added, settled in a step each: its two lines, falling then rising, crossing at the equivalence.
int conductivity_study() {
	bool ok = false;
	const SpeciesTable &table = builtin_species();
	std::vector<Reaction> equilibria;
	for (const Reaction &r : builtin_reactions()) {
		if (r.kinetics().law == Kinetics::Law::Equilibrium) {
			equilibria.push_back(r);
		}
	}
	int status = 0;
	// water and what is put in it, settled at T in one step: its conductivity, its limit, and `solute`'s molar
	// concentration; true where every invariant holds
	const auto settle = [&](const std::vector<std::pair<SpeciesId, double>> &put, double water, double kelvin, double &kappa, double &limit, double &molar,
								SpeciesId solute) {
		World::Builder b(table);
		const CellId cell = b.add_cell("beaker");
		b.set_amount(cell, builtin::water, amount_from_mol(water, ok));
		for (const auto &[s, mol] : put) {
			b.set_amount(cell, s, amount_from_mol(mol, ok));
		}
		b.set_temperature(cell, kelvin);
		std::string why;
		auto world = b.build(&why);
		if (!world) {
			std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
			std::exit(1);
		}
		Simulation sim(std::move(*world), shipped());
		const Totals genesis = totals(table, sim.world().snapshot());
		const StepTrace trace = sim.step();
		const CellState &end = sim.world().snapshot_cell(cell);
		double t = 0.0;
		sim.world().temperature(cell, t);
		const bool read = conductivity(table, end, t, kappa, &limit);
		const bool clean = read && check_all(table, trace, equilibria).empty() && totals(table, sim.world().snapshot()) == genesis && check_Q1(table, end, kappa, limit).empty();
		double volume = 0.0, of = 0.0;
		for (size_t k = 0; k < end.amount.size(); ++k) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(k) });
			if (end.amount[k] > 0 && !d.wall && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
				volume += static_cast<double>(end.amount[k]) * MOL_PER_QUANTUM * molar_volume_at(table, d, t);
			}
		}
		for (const auto &[s, mol] : put) {
			of += s == solute ? mol : 0.0;
		}
		molar = of / volume * 1e-3;
		return clean;
	};
	double b1 = 0.0, b2 = 0.0, bk = 0.0;
	onsager_constants(table, 298.15, b1, b2, bk);
	std::printf("Debye, Huckel and Onsager at 25 C: B1 %.4f, B2 %.3f S cm2/mol (NSRDS-NBS 33: 0.2300, 60.639); the ions' size %.1f A\n\n", b1, b2 * 1e4,
			table.solution().ion_size * 1e10);
	std::printf("%-6s %10s %12s %12s %12s %9s %10s\n", "", "c mol/L", "model", "Onsager", "measured", "error", "invariants");
	struct Row {
		const char *name;
		SpeciesId solute;
		double c, measured;
	};
	// the water's own conductivity, subtracted as the measurers subtracted their solvent's
	double water_kappa = 0.0, water_limit = 0.0, water_molar = 0.0;
	settle({}, 1.0 / 0.018015, 298.15, water_kappa, water_limit, water_molar, builtin::water);
	std::printf("(the water's own, %.4f uS/cm, subtracted as the measurers subtracted their solvent's)\n", water_kappa * 1e4);
	for (const Row &row : { Row{ "KCl", builtin::potassium_chloride_aq, 0.0001, 148.94 }, Row{ "KCl", builtin::potassium_chloride_aq, 0.001, 146.95 },
				 Row{ "KCl", builtin::potassium_chloride_aq, 0.01, 141.27 }, Row{ "KCl", builtin::potassium_chloride_aq, 0.1, 128.96 },
				 Row{ "HCl", builtin::hydrochloric_acid_aq, 0.0001, 424.5 }, Row{ "HCl", builtin::hydrochloric_acid_aq, 0.001, 421.2 },
				 Row{ "HCl", builtin::hydrochloric_acid_aq, 0.01, 411.9 }, Row{ "HCl", builtin::hydrochloric_acid_aq, 0.1, 391.1 } }) {
		double kappa = 0.0, limit = 0.0, molar = 0.0;
		// mol per kg of water for about `c` per litre (the solution's own volume read back)
		const bool clean = settle({ { row.solute, row.c } }, 1.0 / 0.018015, 298.15, kappa, limit, molar, row.solute);
		const double model = (kappa - water_kappa) / (molar * 1e3) * 1e4, l0 = (limit - water_limit) / (molar * 1e3) * 1e4;
		const double onsager = l0 - (b1 * l0 + b2 * 1e4) * std::sqrt(molar);
		const double error = model / row.measured - 1.0;
		std::printf("%-6s %10.6f %12.3f %12.3f %12.3f %8.2f%% %10s\n", row.name, molar, model, onsager, row.measured, 100.0 * error, clean ? "hold" : "BROKEN");
		// (the measured at its nominal c, the model at its own, a few parts in a thousand apart: within half a percent)
		status |= clean && std::abs(error) < 0.005 ? 0 : 1;
		// the limiting law is the dilute limit
		status |= row.c > 0.0002 || std::abs(model / onsager - 1.0) < 0.001 ? 0 : 1;
	}
	// acetic acid: Ostwald's dilution law read from the conductivity alone, with MacInnes and Shedlovsky's own Lambda0
	std::printf("\nacetic acid at 25 C: alpha = Lambda / 390.71, K = alpha^2 c / (1 - alpha) (MacInnes and Shedlovsky: K from 1.760e-5 to 1.811e-5)\n");
	std::printf("%10s %12s %12s %12s %10s\n", "c mol/L", "Lambda", "measured", "K", "invariants");
	for (const auto &[c, measured] : { std::pair{ 1.02831e-3, 48.146 }, std::pair{ 12.829e-3, 14.375 }, std::pair{ 52.303e-3, 7.202 } }) {
		double kappa = 0.0, limit = 0.0, molar = 0.0;
		const bool clean = settle({ { builtin::acetic_acid_aq, c } }, 1.0 / 0.018015, 298.15, kappa, limit, molar, builtin::acetic_acid_aq);
		const double model = (kappa - water_kappa) / (molar * 1e3) * 1e4;
		const double alpha = model / 390.71, k = alpha * alpha * molar / (1.0 - alpha);
		std::printf("%10.6f %12.3f %12.3f %12.3e %10s\n", molar, model, measured, k, clean ? "hold" : "BROKEN");
		status |= clean && std::abs(model / measured - 1.0) < 0.02 && k > 1.6e-5 && k < 1.95e-5 ? 0 : 1;
	}
	// a conductometric titration: 50 mL of 0.01 M HCl (0.0005 mol in 50 g of water), 0.1 M NaOH (0.0001 mol in 0.996 g
	// of water a mL)
	std::printf("\n50 mL of 0.01 M HCl, 0.1 M NaOH added, 25 C: the end point 5.00 mL\n");
	std::printf("%8s %14s %14s %10s\n", "base mL", "kappa uS/cm", "x (50+v)/50", "invariants");
	std::vector<std::pair<double, double>> curve;
	for (int tenth = 0; tenth <= 100; tenth += 5) {
		const double ml = tenth * 0.1, base = 1e-4 * ml;
		double kappa = 0.0, limit = 0.0, molar = 0.0;
		std::vector<std::pair<SpeciesId, double>> put{ { builtin::hydrochloric_acid_aq, 0.0005 } };
		if (base > 0.0) {
			put.emplace_back(builtin::sodium_hydroxide_aq, base);
		}
		const bool clean = settle(put, (50.0 + 0.996 * ml) / 18.015, 298.15, kappa, limit, molar, builtin::hydrochloric_acid_aq);
		// read as a student corrects it for the base's dilution, times (50 + v) / 50
		curve.emplace_back(ml, kappa * 1e4 * (50.0 + ml) / 50.0);
		std::printf("%8.1f %14.1f %14.1f %10s\n", ml, kappa * 1e4, kappa * 1e4 * (50.0 + ml) / 50.0, clean ? "hold" : "BROKEN");
		status |= clean ? 0 : 1;
	}
	// the two lines, each fitted to the points well away from the end (to 3 mL, and from 7), and where they cross
	const auto fit = [&](double from, double to, double &slope, double &at) {
		double n = 0, sx = 0, sy = 0, sxx = 0, sxy = 0;
		for (const auto &[x, y] : curve) {
			if (x >= from && x <= to) {
				n += 1;
				sx += x;
				sy += y;
				sxx += x * x;
				sxy += x * y;
			}
		}
		slope = (n * sxy - sx * sy) / (n * sxx - sx * sx);
		at = (sy - slope * sx) / n;
	};
	double s1 = 0, a1 = 0, s2 = 0, a2 = 0;
	fit(0.0, 3.0, s1, a1);
	fit(7.0, 10.0, s2, a2);
	const double end = (a2 - a1) / (s1 - s2);
	std::printf("\nthe falling line %.1f uS/cm a mL, the rising %.1f; they cross at %.3f mL (the equivalence 5.000)\n", s1, s2, end);
	status |= s1 < 0.0 && s2 > 0.0 && std::abs(end - 5.0) < 0.1 ? 0 : 1;
	std::printf("\n%s\n", status == 0 ? "the model within half a percent of what was measured to 0.1 mol/L, Onsager's law its dilute limit, Ostwald's K the acid's; the titration's lines cross at its equivalence" : "A CONDUCTIVITY FAILED");
	return status;
}

// Stage 76 (GAME_SPEC §9, curriculum C3): precipitates. 25 mL of 0.1 M silver nitrate (0.0025 mol in 25 g of water),
// 0.1 M sodium chloride (0.0001 mol in 1 g of water a mL) added, each mixture settled in a step: the silver chloride
// made against the closed form (the less of the two, 143.32 g/mol), the silver left against its solubility product
// (past the equivalence Ksp / [Cl-]); then a saturated calcium hydroxide from 0 to 80 C, its solubility falling as it
// warms (retrograde), its pH against NIST SRM 2193b's.
int precipitates_study() {
	bool ok = false;
	const SpeciesTable &table = builtin_species();
	std::vector<Reaction> equilibria;
	for (const Reaction &r : builtin_reactions()) {
		if (r.kinetics().law == Kinetics::Law::Equilibrium) {
			equilibria.push_back(r);
		}
	}
	int status = 0;
	const auto settle = [&](const std::vector<std::pair<SpeciesId, double>> &put, double water, double kelvin, CellState &end) {
		World::Builder b(table);
		const CellId cell = b.add_cell("beaker");
		b.set_amount(cell, builtin::water, amount_from_mol(water, ok));
		for (const auto &[s, mol] : put) {
			b.set_amount(cell, s, amount_from_mol(mol, ok));
		}
		b.set_temperature(cell, kelvin);
		std::string why;
		auto world = b.build(&why);
		if (!world) {
			std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
			std::exit(1);
		}
		Simulation sim(std::move(*world), shipped());
		const Totals genesis = totals(table, sim.world().snapshot());
		const StepTrace trace = sim.step();
		end = sim.world().snapshot_cell(cell);
		return check_all(table, trace, equilibria).empty() && totals(table, sim.world().snapshot()) == genesis;
	};
	const auto mol = [](const CellState &c, SpeciesId s) { return static_cast<double>(c.amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM; };
	const double ksp = std::pow(10.0, -9.75); // MINTEQ v4's
	std::printf("25 mL of 0.1 M silver nitrate, 0.1 M sodium chloride added, 25 C: AgNO3(aq) + NaCl(aq) -> AgCl(s) + NaNO3(aq), Ksp %.3g\n\n", ksp);
	std::printf("%8s %12s %12s %14s %14s %10s\n", "NaCl mL", "AgCl g", "closed g", "Ag+ mol/kg", "Ksp/[Cl-]", "invariants");
	for (int ml = 0; ml <= 50; ml += 5) {
		const double chloride = 1e-4 * ml, water = (25.0 + 1.0 * ml) / 18.015;
		std::vector<std::pair<SpeciesId, double>> put{ { builtin::silver_nitrate_aq, 0.0025 } };
		if (chloride > 0.0) {
			put.emplace_back(builtin::sodium_chloride_aq, chloride);
		}
		CellState end;
		const bool clean = settle(put, water, 298.15, end);
		const double made = mol(end, builtin::silver_chloride) * 143.32, closed = std::min(0.0025, chloride) * 143.32;
		const double kg = water * 0.018015, ag = mol(end, builtin::silver_ion) / kg, cl = mol(end, builtin::chloride_ion) / kg;
		std::printf("%8d %12.5f %12.5f %14.4e %14.4e %10s\n", ml, made, closed, ag, cl > 0.0 ? ksp / cl : 0.0, clean ? "hold" : "BROKEN");
		status |= clean && std::abs(made - closed) < 0.002 * 0.0025 * 143.32 + 2e-5 ? 0 : 1;
		// past the equivalence the silver left is the solubility product over the chloride and over the ions' activity
		// coefficients squared (about 0.6 at a twentieth of an ionic strength): 1.6 times Ksp / [Cl-]
		if (ml > 30 && !(ag > 1.3 * ksp / cl && ag < 2.0 * ksp / cl)) {
			status |= 1;
		}
	}
	std::printf("\nsaturated calcium hydroxide (0.1 mol of the solid in a kilogram of water), CO2-free:\n");
	std::printf("%8s %14s %10s %12s %10s\n", "C", "Ca mol/kg", "pH", "NIST 2193b", "invariants");
	double last = 1.0;
	for (const auto &[celsius, certified] : { std::pair{ 0.0, 0.0 }, std::pair{ 10.0, 13.011 }, std::pair{ 25.0, 12.453 }, std::pair{ 40.0, 11.980 }, std::pair{ 50.0, 11.709 },
				 std::pair{ 80.0, 0.0 } }) {
		CellState end;
		const bool clean = settle({ { builtin::calcium_hydroxide, 0.1 } }, 1.0 / 0.018015, celsius + 273.15, end);
		double p = 0.0;
		ph(table, end, celsius + 273.15, p);
		const double dissolved = mol(end, builtin::calcium_ion);
		if (certified > 0.0) {
			std::printf("%8.0f %14.5f %10.3f %12.3f %10s\n", celsius, dissolved, p, certified, clean ? "hold" : "BROKEN");
			status |= std::abs(p - certified) < 0.08 ? 0 : 1;
		} else {
			std::printf("%8.0f %14.5f %10.3f %12s %10s\n", celsius, dissolved, p, "", clean ? "hold" : "BROKEN");
		}
		status |= clean && dissolved < last ? 0 : 1; // retrograde: less dissolves as it warms
		last = dissolved;
	}
	std::printf("\n%s\n", status == 0 ? "every mixture settled with its invariants holding: the precipitate the closed form's, the silver left the solubility product's, calcium hydroxide less soluble as it warms and at NIST's pH" : "A PRECIPITATE FAILED");
	return status;
}

} // namespace

// Stage 66 (curriculum 35): a seed in a supersaturated solution. 100 g of water held at 25 C with copper sulfate 5 %
// over its saturation, clear; a 10 mg crystal of the pentahydrate dropped in, the beaker still or stirred (0.01 W,
// the lab's stirrer). What comes out of the solution, in how many crystals, and how far from saturation it is left.
// Stage 89 (GAME_SPEC §6, Flow between vessels): a conduit's law against what it is held to, and two syringes of water
// on a tube closed together through a thumb's push.
int flow_study() {
	const SpeciesTable &table = builtin_species();
	const double pi = 3.14159265358979323846;
	std::printf("a smooth pipe's friction (Churchill 1977) against McKeon, Zagarola and Smits's fit of the Princeton Superpipe:\n");
	std::printf("        Re   Churchill      the fit   difference\n");
	for (const double re : { 1e4, 3e4, 1e5, 3e5, 1e6, 1e7, 3.5e7 }) {
		double f = 0.02;
		for (int i = 0; i < 200; ++i) {
			const double x = re * std::sqrt(f), root = 1.920 * std::log10(x) - 0.475 - 7.04 / std::pow(x, 0.55);
			f = 1.0 / (root * root);
		}
		std::printf("  %8.3g   %9.5f   %9.5f   %+8.2f %%\n", re, friction_factor(re), f, 100.0 * (friction_factor(re) / f - 1.0));
	}
	std::printf("\na short sharp-edged tube's discharge coefficient against Lichtarowicz, Duggins and Markland's correlation of the measurements (stated to 0.02):\n");
	std::printf("     Re_h    l/d 2: ours theirs    l/d 5: ours theirs   l/d 10: ours theirs\n");
	const double bore = 2e-3, density = 998.2, viscosity = 1.002e-3, area = 0.25 * pi * bore * bore;
	double worst = 0.0;
	for (const double re : { 10.0, 30.0, 100.0, 300.0, 1000.0, 2000.0, 3000.0, 5000.0, 10000.0, 20000.0 }) {
		std::printf("  %7.0f", re);
		for (const double ld : { 2.0, 5.0, 10.0 }) {
			Conduit c;
			c.pieces[0] = Piece{ bore, ld * bore };
			c.count = 1;
			const double ideal = re * viscosity / (density * bore), drop = 0.5 * density * ideal * ideal;
			const double ours = liquid_rate(c, 101325.0 + drop, 101325.0, density, viscosity) / (density * area * ideal);
			const double ultimate = 0.827 - 0.0085 * ld, dip = std::log10(0.00015 * re);
			const double theirs = 1.0 / (1.0 / ultimate + 20.0 / re * (1.0 + 2.25 * ld) - 0.005 * ld / (1.0 + 7.5 * dip * dip));
			worst = std::max(worst, std::fabs(ours - theirs));
			std::printf("        %6.3f  %6.3f", ours, theirs);
		}
		std::printf("\n");
	}
	std::printf("  the worst of these: %.3f\n", worst);
	Conduit nozzle, joined;
	nozzle.pieces[0] = Piece{ 2e-3, 10e-3 };
	nozzle.count = 1;
	joined.pieces[0] = Piece{ 2e-3, 10e-3 };
	joined.pieces[1] = Piece{ 4e-3, 300e-3 };
	joined.pieces[2] = Piece{ 2e-3, 10e-3 };
	joined.count = 3;
	const double water_mu = solvent_viscosity(table, 293.15), water_rho = solvent_density(table, 293.15), air_mu = gas_viscosity(table, 293.15), air_molar = 0.028964, air_gamma = 1.4;
	std::printf("\nwhat a syringe's nozzle (2 mm by 1 cm) lets through at 20 C, and two of them on 30 cm of 4 mm tube; Poiseuille's for the nozzle beside it:\n");
	std::printf("   drop, kPa   water, mL/s: nozzle   joined   Poiseuille's     air, mL/s at the giver's pressure: nozzle   joined\n");
	for (const double kpa : { 0.01, 0.1, 1.0, 10.0, 74.0, 200.0 }) {
		const double from = 101325.0 + 1000.0 * kpa, air_rho = air_molar * from / (GAS_CONSTANT * 293.15);
		std::printf("   %9.2f   %19.3f %8.3f %14.1f   %41.1f %8.1f\n", kpa, 1e6 * liquid_rate(nozzle, from, 101325.0, water_rho, water_mu) / water_rho,
				1e6 * liquid_rate(joined, from, 101325.0, water_rho, water_mu) / water_rho, 1e6 * pi * 16e-12 * 1000.0 * kpa / (128.0 * water_mu * 10e-3),
				1e6 * gas_rate(nozzle, from, 101325.0, 293.15, air_molar, air_gamma, air_mu) / air_rho, 1e6 * gas_rate(joined, from, 101325.0, 293.15, air_molar, air_gamma, air_mu) / air_rho);
	}
	// two syringes of 50 mL of water with a bubble each, nozzle to nozzle on the tube; one pushed by a thumb to 20 mL
	bool ok = false;
	World::Builder b(table);
	const CellId mains = b.add_reservoir("mains", WORK_KELVIN);
	const CellId room = b.add_reservoir("room", T0);
	const double ml = 1e-6, bubble = P_ATMOSPHERE * 0.5 * ml / (GAS_CONSTANT * T0), bore_area = 100.0 * ml / 0.12;
	CellId cells[2];
	EdgeId work[2];
	for (int i = 0; i < 2; ++i) {
		cells[i] = b.add_rigid_cell(i == 0 ? "one" : "two", 50.5 * ml);
		b.set_amount(cells[i], builtin::nitrogen, amount_from_mol(bubble, ok));
		b.set_amount(cells[i], builtin::water, amount_from_mol(50.0 * ml / molar_volume_at(table, table.species(builtin::water), T0), ok));
		b.set_temperature(cells[i], T0);
		b.add_edge(cells[i], room, PHASES_NONE, 5.0);
		work[i] = b.add_edge(mains, cells[i], PHASES_NONE, 0.0);
	}
	const EdgeId tube = b.add_edge(cells[0], cells[1], PHASES_GAS | phase_bit(Phase::Liquid) | phase_bit(Phase::Aqueous), 0.0);
	std::string why;
	auto world = b.build(&why);
	if (!world) {
		std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
		return 1;
	}
	std::vector<Reaction> fast;
	for (const Reaction &r : builtin_reactions()) {
		if (r.kinetics().law == Kinetics::Law::Equilibrium) {
			fast.push_back(r);
		}
	}
	Simulation sim(std::move(*world), fast);
	sim.set_checking(false);
	const auto plunger = [&](int i, double held_ml) {
		Piston p;
		p.area = bore_area;
		p.friction = 1.0;
		p.drag = 70.0;
		p.least = 0.5 * ml;
		p.most = 100.0 * ml;
		p.hand_most = 79.8;
		p.work = work[i];
		p.held = held_ml > 0.0;
		p.target = held_ml * ml;
		return sim.world().set_piston(cells[i], p) == Refusal::None;
	};
	if (sim.world().set_conduit(tube, joined, 3) != Refusal::None || !plunger(0, 0.0) || !plunger(1, 0.0)) {
		std::fprintf(stderr, "chem_tool: the syringes could not be set up\n");
		return 1;
	}
	std::printf("\ntwo syringes of 50 mL of water, a bubble each, nozzle to nozzle on the tube; one pushed to 20 mL with all a thumb has (79.8 N):\n");
	std::printf("    time, s   one, mL   two, mL   one, kPa   two, kPa   crossing, mL/s   its law's at those pressures   the hand, N\n");
	int failures = 0;
	double entropy = 0.0, began[2] = { 0.0, 0.0 };
	for (int i = 0; i < 60 * 4; ++i) {
		if (i == 30) { // (the plungers at rest on their water first)
			began[0] = sim.world().piston_volume(cells[0]) / ml;
			began[1] = sim.world().piston_volume(cells[1]) / ml;
			if (!plunger(0, 20.0)) {
				return 1;
			}
		}
		const StepTrace trace = sim.step();
		const Violations v = check_all(table, trace, sim.equilibria());
		failures += static_cast<int>(v.size());
		if (!v.empty() && failures < 5) {
			std::fprintf(stderr, "chem_tool: %s\n", v[0].c_str());
		}
		entropy += entropy_change(table, trace);
		if (i % 12 == 5 && i < 60 * 3) {
			const World &w = sim.world();
			const Thermal a = thermal_state(table, w.snapshot_cell(cells[0]), &w.meta(cells[0])), c = thermal_state(table, w.snapshot_cell(cells[1]), &w.meta(cells[1]));
			double crossed = 0.0;
			for (const Crossed &x : trace.crossed) {
				crossed += (x.from == cells[0] ? 1.0 : -1.0) * x.kg;
			}
			const double law = a.pressure > c.pressure ? liquid_rate(joined, a.pressure, c.pressure, water_rho, solvent_viscosity(table, a.temperature))
													   : -liquid_rate(joined, c.pressure, a.pressure, water_rho, solvent_viscosity(table, c.temperature), true);
			std::printf("    %7.2f   %7.3f   %7.3f   %8.2f   %8.2f   %14.3f   %28.3f   %11.2f\n", (i + 1) / 60.0, w.piston_volume(cells[0]) / ml, w.piston_volume(cells[1]) / ml, a.pressure / 1000.0, c.pressure / 1000.0,
					1e6 * crossed / water_rho * 60.0, 1e6 * law / water_rho, w.meta(cells[0]).piston.force);
		}
	}
	const World &w = sim.world();
	std::printf("  at rest: one %.4f mL, two %.4f mL (%.4f mL in, %.4f mL out); the world's entropy rose by %.4g J/K; %llu solves left short, %llu by the nested solve\n", w.piston_volume(cells[0]) / ml,
			w.piston_volume(cells[1]) / ml, began[0] - w.piston_volume(cells[0]) / ml, w.piston_volume(cells[1]) / ml - began[1], entropy, static_cast<unsigned long long>(sim.closure_misses()), static_cast<unsigned long long>(sim.closure_nested()));
	std::printf("  %s\n", failures == 0 ? "every invariant held on every step" : "INVARIANTS FAILED");
	return failures == 0 && sim.closure_misses() == 0 ? 0 : 1;
}

int seed() {
	bool ok = false;
	const SpeciesTable &table = builtin_species();
	const Reaction &grow = builtin_reactions()[static_cast<size_t>(builtin::reaction::pentahydrate_crystallization)];
	const double kelvin = 298.15, water_g = 100.0, over = 1.05, seed_mg = 10.0;
	// the model's own solubility: the molality at which the crystals neither grow nor dissolve
	const auto affinity_at = [&](double m, double at = 298.15) {
		CellState state;
		state.amount.assign(static_cast<size_t>(table.species_count()), 0);
		state.particles.assign(static_cast<size_t>(table.species_count()), 0);
		state.amount[static_cast<size_t>(builtin::water.index)] = amount_from_mol(1000.0 / 18.015, ok).quanta;
		put_amount(table, state, builtin::copper_sulfate_aq, amount_from_mol(m, ok).quanta);
		bool defined = false;
		return affinity(table, state, grow.terms(), at, defined);
	};
	const auto solubility_at = [&](double at) {
		double low = 0.5, high = 3.0;
		for (int i = 0; i < 60; ++i) {
			const double mid = 0.5 * (low + high);
			(affinity_at(mid, at) > 0.0 ? high : low) = mid;
		}
		return 0.5 * (low + high);
	};
	for (const double c : { 15.0, 20.0, 25.0, 30.0 }) {
		std::printf("the model's solubility at %.0f C: %.4f mol/kg\n", c, solubility_at(c + 273.15));
	}
	double lo = 0.5, hi = 3.0;
	for (int i = 0; i < 60; ++i) {
		const double mid = 0.5 * (lo + hi);
		(affinity_at(mid) > 0.0 ? hi : lo) = mid;
	}
	const double saturated = 0.5 * (lo + hi);
	std::printf("the model's solubility at 25 C: %.4f mol/kg (%.2f g of CuSO4 in 100 g of water); the solution at %.2f times it, S = %.4f\n", saturated,
			saturated * 159.609 / 10.0, over, std::exp(affinity_at(saturated * over) / (GAS_CONSTANT * kelvin)));
	for (const double watts : { 0.0, 0.01 }) {
		World::Builder b(table);
		const CellId beaker = b.add_rigid_cell("beaker", 250e-6);
		const CellId room = b.add_reservoir("room", kelvin);
		b.add_edge(beaker, room, PHASES_NONE, 50.0); // held at the room's temperature
		const double water = water_g / 18.015;
		b.set_amount(beaker, builtin::water, amount_from_mol(water, ok)).set_amount(beaker, builtin::copper_sulfate_aq, amount_from_mol(saturated * over * water_g * 1e-3, ok));
		b.set_amount(beaker, builtin::copper_sulfate_pentahydrate, amount_from_mol(seed_mg * 1e-3 / 249.677, ok)).set_particles(beaker, builtin::copper_sulfate_pentahydrate, 1);
		b.set_amount(beaker, builtin::glass, amount_from_mol(80.0 / 60.083, ok));
		const double n = P_ATMOSPHERE * (250e-6 - 120e-6) / (GAS_CONSTANT * kelvin);
		b.set_amount(beaker, builtin::nitrogen, amount_from_mol(0.79 * n, ok)).set_amount(beaker, builtin::oxygen, amount_from_mol(0.21 * n, ok));
		b.set_temperature(beaker, kelvin);
		std::string why;
		auto world = b.build(&why);
		if (!world) {
			std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
			return 1;
		}
		Simulation sim(std::move(*world), shipped());
		sim.set_checking(false);
		sim.world().set_stirring(beaker, watts);
		const double excess_g = (saturated * (over - 1.0)) * water_g * 1e-3 * 249.677; // about: the excess as pentahydrate, its water taken from the solution aside
		std::printf("\n%s (%.2f W): a %.0f mg seed; the excess about %.3f g of the pentahydrate\n", watts > 0.0 ? "stirred" : "still", watts, seed_mg, excess_g);
		std::printf("%8s %12s %12s %10s %8s\n", "time min", "crystals g", "crystals", "size um", "S");
		for (int step = 0; step <= 60 * 7200; ++step) {
			if (step % (60 * 600) == 0) {
				const CellState &c = sim.world().snapshot_cell(beaker);
				bool defined = false;
				double t = 0.0;
				sim.world().temperature(beaker, t);
				const double a = affinity(table, c, grow.terms(), t, defined);
				std::printf("%8.0f %12.5f %12lld %10.1f %8.4f\n", step * STEP_SECONDS / 60.0, sim.world().amount(beaker, builtin::copper_sulfate_pentahydrate).mol() * 249.677,
						static_cast<long long>(sim.world().particles(beaker, builtin::copper_sulfate_pentahydrate)),
						particle_diameter(table, c, builtin::copper_sulfate_pentahydrate) * 1e6, std::exp(a / (GAS_CONSTANT * t)));
			}
			sim.step();
		}
	}
	return 0;
}

// Stage 71 (GAME_SPEC §8, §9): ice. The model's freezing point of water and its heat of fusion against IAPWS R10-06;
// solutions' freezing points against the International Critical Tables; water's supercooling, ln S along a cooling,
// and a tube of 0.3 g cooled at about 4.5 K/min against Wilson and Haymet's median (-10.45 C).
int ice_study() {
	bool ok = false;
	const SpeciesTable &table = builtin_species();
	const Reaction &freeze = builtin_reactions()[static_cast<size_t>(builtin::reaction::water_freezing)];
	const auto affinity_in = [&](double water_mol, SpeciesId salt, double salt_mol, double kelvin) {
		CellState state;
		state.amount.assign(static_cast<size_t>(table.species_count()), 0);
		state.particles.assign(static_cast<size_t>(table.species_count()), 0);
		state.amount[static_cast<size_t>(builtin::water.index)] = amount_from_mol(water_mol, ok).quanta;
		if (salt_mol > 0.0) {
			put_amount(table, state, salt, amount_from_mol(salt_mol, ok).quanta);
		}
		bool defined = false;
		return affinity(table, state, freeze.terms(), kelvin, defined);
	};
	const auto freezing_point = [&](SpeciesId salt, double molality) { // where ice and the solution's water are one
		double lo = 230.0, hi = 274.0;
		for (int i = 0; i < 60; ++i) {
			const double mid = 0.5 * (lo + hi);
			(affinity_in(1000.0 / 18.015, salt, molality, mid) > 0.0 ? lo : hi) = mid;
		}
		return 0.5 * (lo + hi);
	};
	const double tm = freezing_point(builtin::water, 0.0);
	const SpeciesDef &w = table.species(builtin::water), &i = table.species(builtin::ice);
	const double dh = (w.hf - i.hf) + (w.cp - i.cp) * (tm - T0);
	std::printf("water freezes at %.6f K (IAPWS 273.152519 K), its heat of fusion there %.2f J/mol (IAPWS 6006.8)\n", tm, dh);
	std::printf("\nfreezing points (International Critical Tables IV, Hall and Sherrill: their lowering, K):\n%10s %12s %12s %12s\n", "salt", "mol/kg", "model K", "ICT K");
	const struct { const char *name; SpeciesId salt; double m, ict; } rows[] = {
		{ "CuSO4", builtin::copper_sulfate_aq, 0.01, 0.0270 }, { "CuSO4", builtin::copper_sulfate_aq, 0.05, 0.1133 }, { "CuSO4", builtin::copper_sulfate_aq, 0.10, 0.2085 },
		{ "CuSO4", builtin::copper_sulfate_aq, 0.20, 0.3824 }, { "CuSO4", builtin::copper_sulfate_aq, 0.50, 0.861 }, { "CuSO4", builtin::copper_sulfate_aq, 0.80, 1.352 },
		{ "NaCl", builtin::sodium_chloride_aq, 0.01, 0.0360 }, { "NaCl", builtin::sodium_chloride_aq, 0.10, 0.348 }, { "NaCl", builtin::sodium_chloride_aq, 0.40, 1.352 },
		{ "NaCl", builtin::sodium_chloride_aq, 1.0, 3.37 }, { "NaCl", builtin::sodium_chloride_aq, 2.0, 6.90 }, { "NaCl", builtin::sodium_chloride_aq, 4.0, 15.14 },
	};
	for (const auto &r : rows) {
		std::printf("%10s %12.3f %12.4f %12.4f\n", r.name, r.m, tm - freezing_point(r.salt, r.m), r.ict);
	}
	std::printf("\nsupercooled water: ln S = A / RT of freezing\n%10s %12s\n", "below K", "ln S");
	for (double below = 1.0; below <= 20.0; below += 1.0) {
		std::printf("%10.1f %12.6f\n", below, affinity_in(1.0, builtin::water, 0.0, tm - below) / (GAS_CONSTANT * (tm - below)));
	}
	// a tube: 0.3 g of water in 1 g of glass, cooled through 0.005 W/K from a -40 C bath
	for (const double conductance : { 0.005 }) {
		World::Builder b(table);
		const CellId tube = b.add_rigid_cell("tube", 2e-6);
		const CellId bath = b.add_reservoir("bath", 233.15);
		b.add_edge(tube, bath, PHASES_NONE, conductance);
		b.set_amount(tube, builtin::water, amount_from_mol(0.3 / 18.015, ok)).set_amount(tube, builtin::glass, amount_from_mol(1.0 / 60.083, ok));
		const double n = P_ATMOSPHERE * (2e-6 - 0.3e-6) / (GAS_CONSTANT * 293.15);
		b.set_amount(tube, builtin::nitrogen, amount_from_mol(n, ok));
		b.set_temperature(tube, 278.15);
		std::string why;
		auto world = b.build(&why);
		if (!world) {
			std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
			return 1;
		}
		Simulation sim(std::move(*world), shipped());
		sim.set_checking(false);
		double last = 278.15, first_ice = 0.0, lowest = 1e9, rate = 0.0;
		std::printf("\na tube of 0.3 g of water cooled through %.3f W/K from a -40 C bath\n%8s %10s %10s %10s\n", conductance, "time s", "C", "K/min", "ice g");
		for (int step = 0; step <= 60 * 1200; ++step) {
			double t = 0.0;
			sim.world().temperature(tube, t);
			const double ice = sim.world().amount(tube, builtin::ice).mol() * 18.015;
			lowest = std::min(lowest, t);
			if (step % 60 == 0) {
				rate = (last - t) * 60.0;
				last = t;
				if (step % 600 == 0 || (ice > 0.0 && first_ice == 0.0)) {
					std::printf("%8.0f %10.3f %10.3f %10.4f\n", step * STEP_SECONDS, t - 273.15, rate, ice);
				}
			}
			if (ice > 0.0 && first_ice == 0.0) {
				first_ice = t;
				std::printf("first ice at %.3f C (Wilson and Haymet's median -10.45 C), cooling at %.2f K/min\n", t - 273.15, rate);
			}
			sim.step();
		}
		std::printf("lowest %.3f C\n", lowest - 273.15);
	}
	return 0;
}

int spectrum_study(); // spectrum.cpp
int frames_study(); // frames.cpp
int tilt_study(); // lying.cpp
int speed_study(); // speed.cpp
int vortex_study();
int tubes_study(); // tubes.cpp
int bent_study(); // bent.cpp

int run_study(const char *name) {
	if (std::strcmp(name, "frames") == 0) {
		return frames_study();
	}
	if (std::strcmp(name, "spectrum") == 0) {
		return spectrum_study();
	}
	if (std::strcmp(name, "speed") == 0) {
		return speed_study();
	}
	if (std::strcmp(name, "tilt") == 0) {
		return tilt_study();
	}
	if (std::strcmp(name, "vortex") == 0) {
		return vortex_study();
	}
	if (std::strcmp(name, "cooling") == 0) {
		return cooling();
	}
	if (std::strcmp(name, "decomposition") == 0) {
		return decomposition();
	}
	if (std::strcmp(name, "balloon") == 0) {
		return balloon();
	}
	if (std::strcmp(name, "distillation") == 0) {
		return distillation();
	}
	if (std::strcmp(name, "dissolution") == 0) {
		return dissolution();
	}
	if (std::strcmp(name, "crystals") == 0) {
		return crystals();
	}
	if (std::strcmp(name, "solution_heat") == 0) {
		return solution_heat();
	}
	if (std::strcmp(name, "neutralisation") == 0) {
		return neutralisation();
	}
	if (std::strcmp(name, "precipitation") == 0) {
		return precipitation();
	}
	if (std::strcmp(name, "precipitates") == 0) {
		return precipitates_study();
	}
	if (std::strcmp(name, "conductivity") == 0) {
		return conductivity_study();
	}
	if (std::strcmp(name, "seed") == 0) {
		return seed();
	}
	if (std::strcmp(name, "flow") == 0) {
		return flow_study();
	}
	if (std::strcmp(name, "tubes") == 0) {
		return tubes_study();
	}
	if (std::strcmp(name, "bent") == 0) {
		return bent_study();
	}
	if (std::strcmp(name, "ice") == 0) {
		return ice_study();
	}
	std::fprintf(stderr, "chem_tool study: unknown study \"%s\" (cooling, decomposition, balloon, distillation, dissolution, crystals, solution_heat, neutralisation, precipitation, seed, flow, tubes, bent, conductivity, precipitates, ice, spectrum, frames, tilt, vortex)\n", name);
	return 2;
}
