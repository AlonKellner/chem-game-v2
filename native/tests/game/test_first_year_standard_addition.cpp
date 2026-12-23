// standard_addition's tests (docs/roadmap/EXPERIMENTS_FIRST_YEAR.md, track T-Y1): played through the screen with its own
// gestures, strict and free, at once and at a person's pace, and its report checked (first_year.hpp, Stage 836).
#include "first_year.hpp"

using namespace first_year;

TEST_CASE("experiment standard_addition: followed strict, standard addition gives the sample's iron, the standards' line reads it low (Stage 803)") {
	Pupil p("data/benches/standard_addition.json", "data/tutorials/standard_addition.json");
	pupil::follow_through(p, 3600);
	completed(p);
	for (int k = 1; k <= 8; ++k) {
		MESSAGE("A", k, " = ", value_of(p, "entry(spec.absorbance, " + std::to_string(k) + ")"));
	}
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 3);
	const double truth = value_of(p, p.ui->tutorial()->report()[1].truth);
	MESSAGE("by the standards, ", mine[0], " mM of ", truth, ": off by ", 100.0 * (mine[0] / truth - 1.0), " %; by standard addition off by ", 100.0 * (mine[1] / truth - 1.0), " %");
	CHECK(std::abs(mine[1] - truth) <= 0.05 * truth);
	CHECK(mine[0] < 0.9 * truth);
	report(p, mine);
	CHECK(p.drawn("yours is within it"));
}

TEST_CASE("experiment standard_addition: played as a person plays it, strict, it completes (Stage 803)") {
	Pupil p("data/benches/standard_addition.json", "data/tutorials/standard_addition.json");
	pupil::play_as_person(p, 3600);
	completed(p);
}

TEST_CASE("experiment standard_addition: followed with its own gestures, free, it completes (Stage 803)") {
	Pupil p("data/benches/standard_addition.json", "data/tutorials/standard_addition.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}
