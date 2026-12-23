// entropy's tests (docs/roadmap/EXPERIMENTS_FIRST_YEAR.md, track T-Y1): played through the screen with its own
// gestures, strict and free, at once and at a person's pace, and its report checked (first_year.hpp, Stage 836).
#include "first_year.hpp"

using namespace first_year;

TEST_CASE("experiment entropy: followed with its own gestures, strict, four last crystals give a heat and an entropy of solution, both positive, and a free energy below nought (Stage 673)") {
	Pupil p("data/benches/entropy.json", "data/tutorials/entropy.json");
	CHECK(pupil::follow_through(p, 3600) > 40);
	completed(p);
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 5);
	CHECK(mine[1] > 0.0);
	CHECK(mine[2] > 0.0);
	CHECK(mine[3] < 0.0);
	// each beaker just full a little after its solution could have held it: hotter than the one before
	const double t4 = value_of(p, "first(k4.celsius)"), t5 = value_of(p, "first(k5.celsius)"), t6 = value_of(p, "first(k6.celsius)"), t8 = value_of(p, "first(k8.celsius)");
	MESSAGE(t4, " ", t5, " ", t6, " ", t8, " C");
	CHECK(t4 < t5);
	CHECK(t5 < t6);
	CHECK(t6 < t8);
	report(p, mine);
	CHECK(p.drawn("yours is within it"));
	CHECK(p.drawn("you predicted 30"));
}

TEST_CASE("experiment entropy: played as a person plays it, strict, it completes (Stage 673)") {
	Pupil p("data/benches/entropy.json", "data/tutorials/entropy.json");
	pupil::play_as_person(p, 3600);
	completed(p);
}

TEST_CASE("experiment entropy: followed with its own gestures, free, it completes (Stage 673)") {
	Pupil p("data/benches/entropy.json", "data/tutorials/entropy.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}
