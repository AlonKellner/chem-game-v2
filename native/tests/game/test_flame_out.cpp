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

namespace {

// a spirit burner lit by a match in a room of the given share of carbon dioxide, after `seconds`: lit, and its zone, C.
// (Stage 1280) the share is this ROOM's, a local condition, so the air outside is ordinary: outdoor_co2_ppm says so.
// Without it the outdoors would be a hundred rooms of the same quarter-carbon-dioxide air, which is both an absurd
// world and more enthalpy than a cell's integer range holds (-9.8 GJ against 9.2), so the bench would not open.
std::pair<bool, double> lamp_after(double co2, int seconds) {
	std::string why;
	const std::string text = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000, "outdoor_co2_ppm": 420, "co2_ppm": )" + std::to_string(co2 * 1e6) + R"(},
		"items": [{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [10, 12]}]})";
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "light", "burner": "lamp"})", why), why);
	for (int s = 0; s < seconds; ++s) {
		REQUIRE(l->advance(60, why));
	}
	for (const auto &i : l->view().items) {
		if (i.id == "lamp") {
			return { i.lit, i.celsius };
		}
	}
	return { false, 0.0 };
}

} // namespace

TEST_CASE("flame out: a spirit burner burns on in air and in a tenth of carbon dioxide, goes out past ethanol's limit and is not lit by a match there (Stage 770)") {
	const auto air = lamp_after(0.0, 20), tenth = lamp_after(0.10, 20), past = lamp_after(0.25, 20);
	MESSAGE("air: lit " << air.first << " at " << air.second << " C; 10 %: " << tenth.first << " at " << tenth.second << " C; 25 %: " << past.first << " at " << past.second << " C");
	CHECK(air.first);
	CHECK(tenth.first);
	CHECK_FALSE(past.first);
	CHECK(past.second < 100.0); // its zone gone cold: nothing burns in it
}
