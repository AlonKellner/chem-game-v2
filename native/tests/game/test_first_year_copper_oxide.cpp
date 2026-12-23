// copper_oxide's tests (docs/TDD_971_COPPER_OXIDE.md): played through the screen with its own gestures, strict and
// free, at once and at a person's pace, and its report checked (first_year.hpp).
#include "first_year.hpp"

using namespace first_year;

TEST_CASE("experiment copper_oxide: followed with its own gestures, strict, the three weighings give copper and oxygen mole for mole (Stage 971)") {
	Pupil p("data/benches/copper_oxide.json", "data/tutorials/copper_oxide.json");
	CHECK(pupil::follow_through(p, 7200) > 20);
	completed(p);
	MESSAGE("weighed ", value_of(p, "entry(scale.reads_g, 1)"), " ", value_of(p, "entry(scale.reads_g, 2)"), " ", value_of(p, "entry(scale.reads_g, 3)"), " g");
	MESSAGE("left in the tube: CuO ", value_of(p, "tube.copper_oxide.g"), " g, Cu ", value_of(p, "tube.copper.g"), " g, water ", value_of(p, "tube.water.g"), " g; hydrogen ", value_of(p, "tube.hydrogen.g"), " g; zinc ", value_of(p, "flask.zinc.g"), " g");
	CHECK(value_of(p, "tube.copper_oxide.g") < 0.0005);
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 5);
	report(p, mine);
	CHECK(p.drawn("yours is within it"));
}

TEST_CASE("experiment copper_oxide: played as a person plays it, strict, it completes (Stage 971)") {
	Pupil p("data/benches/copper_oxide.json", "data/tutorials/copper_oxide.json");
	pupil::play_as_person(p, 7200);
	completed(p);
}

TEST_CASE("experiment copper_oxide: followed with its own gestures, free, it completes (Stage 971)") {
	Pupil p("data/benches/copper_oxide.json", "data/tutorials/copper_oxide.json", false);
	pupil::follow_through(p, 7200);
	completed(p);
}
