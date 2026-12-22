// (Stage 770, GAME_SPEC §7 A flame put out) a flame goes out where its fuel's adiabatic temperature in the gas it draws
// falls under the critical flame temperature: methane's and heptane's measured limits give it, ethanol's is the gate
#include "lab/flame.hpp"
#include "lab/lab.hpp"

#include "chem/builtin_ids.hpp"
#include "chem/species.hpp"

#include <doctest/doctest.h>

#include <string>

TEST_CASE("flame out: the critical flame temperature from methane's and heptane's limits puts out ethanol's flame at carbon dioxide's measured share, within its stated band (Stage 770)") {
	const chem::SpeciesTable &table = chem::builtin_species();
	lab::flame::Fuel ethanol, methane;
	REQUIRE(lab::flame::fuel_of(table, table.find("ethanol_vapour"), ethanol));
	REQUIRE(lab::flame::fuel_of(table, table.find("methane"), methane));
	CHECK(ethanol.oxygen() == doctest::Approx(3.0));
	CHECK(methane.oxygen() == doctest::Approx(2.0));
	const double critical = lab::flame::critical_k(table);
	const double in_air = lab::flame::adiabatic_k(table, ethanol, lab::flame::air_with_co2(table, 0.0), 298.15);
	const double limit = lab::flame::co2_limit(table, ethanol), methane_limit = lab::flame::co2_limit(table, methane);
	MESSAGE("critical " << critical << " K; ethanol in air " << in_air << " K; ethanol's limit " << limit << " (measured 0.208); methane's " << methane_limit << " (its own 0.157)");
	// the band, stated before it was computed (docs/TDD_770_FLAME_OUT.md): 0.04 either way, the spread of one critical
	// temperature over fuels (some 100 K) at the table's constant heat capacities
	CHECK(limit == doctest::Approx(0.208).epsilon(0.04 / 0.208));
	CHECK(critical > 1500.0);
	CHECK(critical < in_air);
}
