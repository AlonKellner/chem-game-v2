// Burning (GAME_SPEC §7, Stage 108): a reaction among a cell's gases by Westbrook and Dryer's one-step global law,
// ethanol's vapour with the air's oxygen. It stands at a room's temperature, burns out in a step in a flame, and keeps
// every element and the energy; a flame's temperature is the species table's own.
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <vector>

using namespace chem;

namespace {

Amount mol(double n) {
	return Amount{ static_cast<int64_t>(std::llround(n / MOL_PER_QUANTUM)) };
}

const Reaction &combustion() {
	return builtin_reactions()[static_cast<size_t>(builtin::reaction::ethanol_combustion)];
}

double mol_of(const World &w, CellId c, SpeciesId s) {
	return static_cast<double>(w.snapshot_cell(c).amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM;
}

// ethanol's vapour and air (O2 0.21, N2 0.79) in an open cell at `kelvin`, nothing joined to it
struct Mixture {
	World world;
	CellId cell;
};
Mixture mixture(double fuel, double air, double kelvin) {
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("flame");
	b.set_amount(cell, builtin::ethanol_vapour, mol(fuel));
	b.set_amount(cell, builtin::oxygen, mol(0.21 * air));
	b.set_amount(cell, builtin::nitrogen, mol(0.79 * air));
	b.set_temperature(cell, kelvin);
	std::string why;
	auto w = b.build(&why);
	REQUIRE_MESSAGE(w.has_value(), why);
	return Mixture{ std::move(*w), cell };
}

} // namespace

TEST_CASE("measured: ethanol burns at Westbrook and Dryer's one-step rate, A 1.5e12, Ea 30 kcal/mol, orders 0.15 and 1.6 (Stage 108)") {
	const Kinetics &k = combustion().kinetics();
	REQUIRE(k.law == Kinetics::Law::Gas);
	// their units: cm, mol, s; Ea 30.0 kcal/mol
	CHECK(k.prefactor == doctest::Approx(1.5e12));
	CHECK(k.activation == doctest::Approx(30.0 * 4184.0).epsilon(1e-4));
	const Mixture m = mixture(0.01, 0.5, 1800.0);
	const CellState &state = m.world.snapshot_cell(m.cell);
	// by hand: k(T) C_fuel^0.15 C_O2^1.6 V, C in mol/cm^3, V the gas's cm^3 at 1 atm
	const double n = 0.01 + 0.5, v = n * GAS_CONSTANT * 1800.0 / P_ATMOSPHERE * 1e6;
	const double expected = 1.5e12 * std::exp(-30.0 * 4184.0 / (GAS_CONSTANT * 1800.0)) * std::pow(0.01 / v, 0.15) * std::pow(0.105 / v, 1.6) * v;
	MESSAGE("at 1800 K: " << gas_rate(builtin_species(), state, k, 1800.0, P_ATMOSPHERE) << " mol/s against " << expected);
	CHECK(gas_rate(builtin_species(), state, k, 1800.0, P_ATMOSPHERE) == doctest::Approx(expected).epsilon(1e-6));
}

TEST_CASE("combustion: at a room's temperature ethanol's vapour stands in air for an hour, unburned (Stage 108)") {
	Mixture m = mixture(0.002, 0.5, 293.15);
	Simulation sim(std::move(m.world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	for (int i = 0; i < 60 * 60; ++i) { // an hour, a second a step
		sim.set_step_seconds(1.0);
		sim.step();
	}
	MESSAGE("carbon dioxide after an hour: " << mol_of(sim.world(), m.cell, builtin::carbon_dioxide) << " mol");
	// (the law's own at 293 K: some 6e-16 mol/s, a quantum or two an hour)
	CHECK(mol_of(sim.world(), m.cell, builtin::carbon_dioxide) < 1e-10);
	CHECK(mol_of(sim.world(), m.cell, builtin::ethanol_vapour) == doctest::Approx(0.002).epsilon(1e-9));
}

TEST_CASE("combustion: a hot mixture burns out in a step, keeping every element and the energy, at the species table's flame temperature (Stage 108)") {
	// a stoichiometric mixture at 1500 K: it burns out and stands at the temperature its enthalpy holds
	const double fuel = 0.01, air = 3.0 * fuel / 0.21;
	Mixture m = mixture(fuel, air, 1500.0);
	const CellState start = m.world.snapshot_cell(m.cell);
	bool ok = false;
	const double h = enthalpy_at(builtin_species(), start, 1500.0, ok);
	REQUIRE(ok);
	Simulation sim(std::move(m.world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(true);
	const StepTrace trace = sim.step();
	CHECK(check_all(builtin_species(), trace, sim.equilibria()).empty());
	CHECK(mol_of(sim.world(), m.cell, builtin::ethanol_vapour) < 1e-5 * fuel); // (its order 0.15: it runs out in a finite time)
	CHECK(mol_of(sim.world(), m.cell, builtin::carbon_dioxide) == doctest::Approx(2.0 * (fuel - mol_of(sim.world(), m.cell, builtin::ethanol_vapour))).epsilon(1e-6)); // (two of it for each burned: Stage 128)
	// its products at the temperature where their enthalpy is the mixture's (constant heat capacities: GAME_SPEC §4.1)
	const double cp = 2.0 * fuel * builtin_species().species(builtin::carbon_dioxide).cp + 3.0 * fuel * builtin_species().species(builtin::steam).cp +
			0.79 * air * builtin_species().species(builtin::nitrogen).cp;
	const double hf = 2.0 * fuel * builtin_species().species(builtin::carbon_dioxide).hf + 3.0 * fuel * builtin_species().species(builtin::steam).hf;
	// (Stage 1042) and the steam's residual, a real gas: the mixture's n_steam^2 / n_gas of its own enthalpy, h0 + cp (T - T0)
	const SpeciesDef &steam = builtin_species().species(builtin::steam);
	const double n_steam = 3.0 * fuel, n_gas = 2.0 * fuel + n_steam + 0.79 * air, share = n_steam * n_steam / n_gas;
	const double expected = T0 + (h - hf - share * steam.real_h0) / (cp + share * steam.real_cp);
	double now = 0.0;
	REQUIRE(sim.world().temperature(m.cell, now));
	MESSAGE("burned out at " << now << " K (the table's own " << expected << " K)");
	CHECK(now == doctest::Approx(expected).epsilon(1e-4));
}
