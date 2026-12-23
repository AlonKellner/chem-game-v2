// solution_heat's tests (docs/roadmap/EXPERIMENTS_FIRST_YEAR.md, track T-Y1): played through the screen with its own
// gestures, strict and free, at once and at a person's pace, and its report checked (first_year.hpp, Stage 836).
#include "first_year.hpp"

using namespace first_year;

TEST_CASE("experiment solution_heat: the white salt's heat of solution less the blue one's is the hydration's, by Hess's law, from the pupil's own readings (Stage 673)") {
	Pupil p("data/benches/solution_heat.json", "data/tutorials/solution_heat.json");
	pupil::follow_through(p, 1800);
	completed(p);
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 3);
	CHECK(mine[2] == doctest::Approx(mine[0] - mine[1]));
	CHECK(value_of(p, p.ui->tutorial()->report()[2].truth) == doctest::Approx(-64.59 - 14.56));
	report(p, mine);
	CHECK(p.drawn("yours is within it"));
}
