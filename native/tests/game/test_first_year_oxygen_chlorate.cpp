// oxygen_chlorate's tests (docs/roadmap/EXPERIMENTS_FIRST_YEAR.md, track T-Y1): played through the screen with its own
// gestures, strict and free, at once and at a person's pace, and its report checked (first_year.hpp, Stage 836).
#include "first_year.hpp"

using namespace first_year;

TEST_CASE("experiment oxygen_chlorate: followed strict, the mass lost on heating potassium chlorate is its 39.17 % of oxygen and the manganese dioxide is all still there (Stage 1091)") {
	Pupil p("data/benches/oxygen_chlorate.json", "data/tutorials/oxygen_chlorate.json");
	pupil::follow_through(p, 3600);
	completed(p);
	MESSAGE("weighed, g: ", value_of(p, "entry(scale.reads_g, 1)"), " ", value_of(p, "entry(scale.reads_g, 2)"), " ", value_of(p, "entry(scale.reads_g, 3)"), " ",
			value_of(p, "entry(scale.reads_g, 4)"), " ", value_of(p, "entry(scale.reads_g, 5)"), "; MnO2 ", value_of(p, "crucible.manganese_dioxide.g"),
			" g of ", 5.0 - value_of(p, "dioxide.manganese_dioxide.g"), "; chlorate left ", value_of(p, "crucible.potassium_chlorate.g"), " g");
	// the manual's constant mass, and the dioxide not used up
	CHECK(std::abs(value_of(p, "entry(scale.reads_g, 4) - entry(scale.reads_g, 5)")) <= 0.005);
	CHECK(std::abs(value_of(p, "crucible.manganese_dioxide.g") - (5.0 - value_of(p, "dioxide.manganese_dioxide.g"))) <= 1e-9);
	CHECK(value_of(p, "crucible.potassium_chlorate.g") <= 0.005);
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 3);
	report(p, mine);
	CHECK(p.drawn("yours is within it"));
}

TEST_CASE("experiment oxygen_chlorate: played as a person plays it, strict, it completes (Stage 1091)") {
	Pupil p("data/benches/oxygen_chlorate.json", "data/tutorials/oxygen_chlorate.json");
	pupil::play_as_person(p, 3600);
	completed(p);
}

TEST_CASE("experiment oxygen_chlorate: followed with its own gestures, free, it completes (Stage 1091)") {
	Pupil p("data/benches/oxygen_chlorate.json", "data/tutorials/oxygen_chlorate.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}
