// nernst's tests (docs/roadmap/EXPERIMENTS_FIRST_YEAR.md, track T-Y1): played through the screen with its own
// gestures, strict and free, at once and at a person's pace, and its report checked (first_year.hpp, Stage 836).
#include "first_year.hpp"

using namespace first_year;

TEST_CASE("experiment nernst: its report, worked out from the pupil's own voltages, is within its tolerances (Stage 673)") {
	Pupil p("data/benches/nernst.json", "data/tutorials/nernst.json");
	pupil::follow_through(p, 600);
	completed(p);
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 5);
	report(p, mine);
	CHECK(p.drawn("yours is within it"));
}
