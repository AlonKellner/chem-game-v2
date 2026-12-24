// metal_unknown's tests (docs/roadmap/EXPERIMENTS_FIRST_YEAR.md, track T-Y1): played through the screen with its own
// gestures, strict and free, at once and at a person's pace, and its report checked (first_year.hpp, Stage 836).
#include "first_year.hpp"

using namespace first_year;

TEST_CASE("experiment metal_unknown: followed strict, both densities are within their tolerances, iron forms on A and no hydrogen comes from B (Stage 752)") {
	Pupil p("data/benches/metal_unknown.json", "data/tutorials/metal_unknown.json");
	pupil::follow_through(p, 600);
	completed(p);
	CHECK(p.item("iron_sulfate").stirred); // (Stage 1026) the last step's stir is taken and held to
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 4);
	const double iron = value_of(p, "iron_sulfate.iron.g"), copper = value_of(p, "acid.copper.g"), acid = value_of(p, "acid.hydrogen_ion.mol");
	MESSAGE("iron on A ", iron, " g; copper in the acid ", copper, " g; H+ ", acid, " mol");
	CHECK(iron >= 0.0005);
	// no gas: B whole, and the acid's hydrogen ions as they were
	CHECK(copper == doctest::Approx(12.0).epsilon(1e-6));
	CHECK(acid == doctest::Approx(0.03).epsilon(1e-6));
	report(p, mine);
	CHECK(p.drawn("yours is within it"));
}

TEST_CASE("experiment metal_unknown: played as a person plays it, strict, it completes (Stage 752)") {
	Pupil p("data/benches/metal_unknown.json", "data/tutorials/metal_unknown.json");
	pupil::play_as_person(p, 600);
	completed(p);
}

TEST_CASE("experiment metal_unknown: followed with its own gestures, free, it completes (Stage 752)") {
	Pupil p("data/benches/metal_unknown.json", "data/tutorials/metal_unknown.json", false);
	pupil::follow_through(p, 600);
	completed(p);
}
