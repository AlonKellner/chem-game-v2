// effusion's tests (docs/roadmap/EXPERIMENTS_FIRST_YEAR.md, track T-Y1): played through the screen with its own
// gestures, strict and free, at once and at a person's pace, and its report checked (first_year.hpp, Stage 836).
#include "first_year.hpp"

using namespace first_year;

TEST_CASE("experiment effusion: followed with its own gestures, strict, five weighted syringes let their gases out through a pinhole, the lighter the faster, and the times give Graham's ratios roughly and the unknown's molar mass (Stage 843)") {
	Pupil p("data/benches/effusion.json", "data/tutorials/effusion.json");
	CHECK(pupil::follow_through(p, 3600) > 30);
	completed(p);
	const auto time = [&](const std::string &id) { return value_of(p, "x_below(time, " + id + ".plunger_ml, 30) - x_below(time, " + id + ".plunger_ml, 80)"); };
	const double air = time("air_s"), co2 = time("co2"), h2 = time("h2"), he = time("he"), x = time("x");
	MESSAGE("80 to 30 mL, s: air ", air, ", carbon dioxide ", co2, ", hydrogen ", h2, ", helium ", he, ", X ", x);
	CHECK(h2 < he);
	CHECK(he < x);
	CHECK(x < air);
	CHECK(air < co2);
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 5);
	report(p, mine);
	p.click("report:3:0"); // methane
	p.click("report:4:0"); // viscosity
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(p.drawn("yours is within it"));
}

TEST_CASE("experiment effusion: played as a person plays it, strict, it completes, and the report holds (Stage 843)") {
	Pupil p("data/benches/effusion.json", "data/tutorials/effusion.json");
	pupil::play_as_person(p, 3600);
	completed(p);
	worked_out(p);
}

TEST_CASE("experiment effusion: followed with its own gestures, free, it completes (Stage 843)") {
	Pupil p("data/benches/effusion.json", "data/tutorials/effusion.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}
