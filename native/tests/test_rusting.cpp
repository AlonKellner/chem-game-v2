// Iron rusting (Stage 890, GAME_SPEC §7; docs/TDD_890_IRON_RUSTS.md): iron taken by the oxygen dissolved in water
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <optional>
#include <string>
#include <vector>

using namespace chem;
using namespace builtin;

namespace {

std::optional<World> flask(bool air, bool nail, double celsius = 23.0, double water_g = 100.0) {
	World::Builder b(builtin_species());
	bool ok = false;
	const CellId cell = b.add_rigid_cell("flask", 2e-3);
	const CellId bath = b.add_reservoir("bath", 273.15 + celsius);
	b.add_edge(cell, bath, PHASES_NONE, 1e6);
	b.set_amount(cell, water, amount_from_mol(water_g / 18.015, ok));
	b.set_amount(cell, nitrogen, amount_from_mol(0.06, ok));
	if (air) {
		b.set_amount(cell, oxygen, amount_from_mol(0.016, ok));
	}
	if (nail) {
		b.set_amount(cell, iron, amount_from_mol(0.05, ok));
		b.set_particles(cell, iron, 1);
	}
	b.set_temperature(cell, 273.15 + celsius);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	return world;
}

double iron_left(bool air, double seconds) {
	auto world = flask(air, true);
	Simulation sim(*world, std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_guiding(true);
	while (static_cast<double>(sim.world().ticks()) / TICKS_PER_SECOND < seconds) {
		sim.step();
	}
	return sim.world().amount(CellId{ 0 }, iron).mol();
}

} // namespace

TEST_CASE("measured: iron rusts at NISTIR 90-4266's rate in aerated water at 23 C (Stage 890)") {
	// Escalante, Oka and Bertocci 1990, Fig. 15, p. 29: 7.6 to 10 uA/cm2, 4 F a reaction. The constant came from here: a check
	// that it was carried over, no validation
	const double t = 296.15, mg = std::exp(-139.34411 + 1.575701e5 / t - 6.642308e7 / (t * t) + 1.243800e10 / (t * t * t) - 8.621949e11 / (t * t * t * t));
	const double held = mg / 31.998e3 / 0.99754; // mol/kg (Benson and Krause)
	const Kinetics &k = builtin_reactions()[static_cast<size_t>(reaction::iron_rusts)].kinetics();
	const double micro = k.prefactor * std::exp(-k.activation / (GAS_CONSTANT * t)) * held * 4.0 * 96485.33 * 1e6 / 1e4;
	MESSAGE("iron in aerated water at 23 C: " << micro << " uA/cm2 at its surface (7.6 to 10 measured)");
	CHECK(micro > 7.6);
	CHECK(micro < 10.0);
}

TEST_CASE("rusting: iron under air goes into its water; with no oxygen it does not (Stage 890)") {
	const double day = 86400.0, there = iron_left(true, day), none = iron_left(false, day);
	MESSAGE("a day: " << (0.05 - there) * 1e6 << " umol of iron rusted under air, " << (0.05 - none) * 1e6 << " with no oxygen");
	CHECK(there < 0.05 - 1e-7);
	CHECK(std::fabs(none - 0.05) < 1e-9);
}

TEST_CASE("steps: dissolved oxygen sets a step's length only where something there could take it (Stage 890)") {
	for (const bool nail : { false, true }) {
		auto world = flask(true, nail);
		Simulation sim(*world, std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
		sim.set_guiding(true);
		sim.step(); // (its oxygen goes in, in this step)
		REQUIRE(sim.world().amount(CellId{ 0 }, oxygen_aq).mol() > 1e-6);
		CAPTURE(nail);
		CHECK((sim.changed().species == oxygen_aq.index) == nail);
	}
}
