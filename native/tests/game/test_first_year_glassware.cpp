// glassware's tests (docs/roadmap/EXPERIMENTS_FIRST_YEAR.md, track T-Y1): played through the screen with its own
// gestures, strict and free, at once and at a person's pace, and its report checked (first_year.hpp, Stage 836).
#include "first_year.hpp"

using namespace first_year;

TEST_CASE("experiment glassware: followed strict, the burette's and the pipette's errors are within their classes and the pipette's density within 1 % of the meter's (Stage 719)") {
	Pupil p("data/benches/glassware.json", "data/tutorials/glassware.json");
	pupil::follow_through(p, 3600);
	completed(p);
	const double pipette = value_of(p, "10 - entry(scale.reads_g, 4) / 0.9972");
	const double burette = value_of(p, "(entry(burette.scale_ml, 2) - entry(burette.scale_ml, 1)) - entry(scale.reads_g, 3) / 0.9972");
	MESSAGE("errors, mL: beaker ", value_of(p, "entry(graduated.liquid_ml, 1) - entry(scale.reads_g, 1) / 0.9972"),
			", cylinder ", value_of(p, "entry(cylinder.liquid_ml, 1) - entry(scale.reads_g, 2) / 0.9972"), ", burette ", burette, ", pipette ", pipette);
	MESSAGE("read, mL: beaker ", value_of(p, "entry(graduated.liquid_ml, 1)"), ", cylinder ", value_of(p, "entry(cylinder.liquid_ml, 1)"),
			", burette ", value_of(p, "entry(burette.scale_ml, 1)"), " to ", value_of(p, "entry(burette.scale_ml, 2)"));
	MESSAGE("weighed, g: ", value_of(p, "entry(scale.reads_g, 1)"), " ", value_of(p, "entry(scale.reads_g, 2)"), " ", value_of(p, "entry(scale.reads_g, 3)"), " ",
			value_of(p, "entry(scale.reads_g, 4)"), " ", value_of(p, "entry(scale.reads_g, 5)"), "; meter ", value_of(p, "last(meter.g_cm3)"));
	CHECK(std::abs(burette) <= 0.05);
	CHECK(std::abs(pipette) <= 0.02);
	const double meter = value_of(p, "last(meter.g_cm3)");
	CHECK(std::abs(value_of(p, "entry(scale.reads_g, 5) / 10") - meter) <= 0.01 * meter);
}

TEST_CASE("experiment glassware: played as a person plays it, strict, it completes (Stage 719)") {
	Pupil p("data/benches/glassware.json", "data/tutorials/glassware.json");
	pupil::play_as_person(p, 3600);
	completed(p);
}

TEST_CASE("experiment glassware: followed with its own gestures, free, it completes (Stage 719)") {
	Pupil p("data/benches/glassware.json", "data/tutorials/glassware.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}
