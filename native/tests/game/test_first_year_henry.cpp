// henry's tests (docs/roadmap/EXPERIMENTS_FIRST_YEAR.md, track T-Y1): played through the screen with its own
// gestures, strict and free, at once and at a person's pace, and its report checked (first_year.hpp, Stage 836).
#include "first_year.hpp"

using namespace first_year;

TEST_CASE("experiment henry: followed with its own gestures, strict, the carbon dioxide's P V falls, the air's stands within 0.2 %, and Henry's constant is within its tolerance (Stage 759)") {
	Pupil p("data/benches/henry.json", "data/tutorials/henry.json");
	pupil::follow_through(p, 3600);
	completed(p);
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 4);
	CHECK(mine[0] > 500.0);
	CHECK(std::abs(mine[1]) < 0.002 * value_of(p, "(first(ctrl.kpa) - 2.34) * (first(ctrl.plunger_ml) - 19.5)"));
	CHECK(mine[3] == doctest::Approx(0.0391).epsilon(0.03));
	for (const char *s : { "co2", "ctrl" }) {
		for (int k = 1; k <= 3; ++k) {
			const std::string n = std::to_string(k);
			MESSAGE(std::string(s), " ", k, ": ", value_of(p, "entry(" + std::string(s) + ".kpa, " + n + ")"), " kPa, ", value_of(p, "entry(" + std::string(s) + ".plunger_ml, " + n + ")"), " mL");
		}
	}
	MESSAGE("dissolved at the end, mol: CO2(aq) ", value_of(p, "co2.carbon_dioxide_aq.mol"), ", HCO3- ", value_of(p, "co2.bicarbonate_ion.mol"));
	// (Stage 1032) the end card gives the pupil's readings, not the syringe as the bench first stood (790 kPa)
	REQUIRE(p.tutorial().results.size() == 3);
	char want[64];
	std::snprintf(want, sizeof want, "recorded %.1f kPa then %.1f kPa", value_of(p, "first(co2.kpa)"), value_of(p, "last(co2.kpa)"));
	CHECK(p.tutorial().results[0] == std::string("the CO2 syringe's pressure: ") + want);
	report(p, mine);
	CHECK(p.drawn("yours is within it"));
}

TEST_CASE("experiment henry: played as a person plays it, strict, it completes (Stage 759)") {
	Pupil p("data/benches/henry.json", "data/tutorials/henry.json");
	pupil::play_as_person(p, 3600);
	completed(p);
}

TEST_CASE("experiment henry: followed with its own gestures, free, it completes (Stage 759)") {
	Pupil p("data/benches/henry.json", "data/tutorials/henry.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}
