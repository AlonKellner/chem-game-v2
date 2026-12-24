// job's tests (docs/roadmap/EXPERIMENTS_FIRST_YEAR.md, track T-Y1): played through the screen with its own
// gestures, strict and free, at once and at a person's pace, and its report checked (first_year.hpp, Stage 836).
#include "first_year.hpp"

using namespace first_year;

TEST_CASE("experiment job: followed strict, the arms cross within 0.05 of a half, and its report holds (Stage 742)") {
	Pupil p("data/benches/job.json", "data/tutorials/job.json");
	pupil::follow_through(p, 3600);
	completed(p);
	for (int k = 1; k <= 9; ++k) {
		const std::string n = std::to_string(k);
		MESSAGE("x = 0.", n, ": ", value_of(p, "entry(spec.absorbance, " + n + ")"));
	}
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 3);
	CHECK(std::abs(mine[0] - 0.5) <= 0.05);
	report(p, mine);
	CHECK(p.drawn("yours is within it"));
}

TEST_CASE("experiment job: played as a person plays it, strict, it completes (Stage 742)") {
	Pupil p("data/benches/job.json", "data/tutorials/job.json");
	pupil::play_as_person(p, 3600);
	completed(p);
}

TEST_CASE("experiment job: followed with its own gestures, free, it completes (Stage 742)") {
	Pupil p("data/benches/job.json", "data/tutorials/job.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}

TEST_CASE("experiment job: at step 13 a reading of the cuvette still in the well does not tick it, one of its own does (Stage 1027)") {
	Pupil p("data/benches/job.json", "data/tutorials/job.json");
	p.last_step = 11;
	pupil::follow_through(p, 3600);
	REQUIRE(p.tutorial().step == 12);
	p.click("item:spec");
	p.click("record:spec:absorbance"); // (the last step's cuvette is still in)
	p.ui->frame(1.0 / 60.0);
	REQUIRE(p.ui->lab().view().notebook.back().of == std::optional<std::string>("m1"));
	REQUIRE(p.tutorial().checks.size() == 3);
	CHECK_FALSE(p.tutorial().checks[2].done);
	const std::vector<lab::TutorialGesture> gestures = p.ui->tutorial()->gestures();
	for (const lab::TutorialGesture &g : gestures) {
		if (g.what == "record:spec:absorbance") {
			CHECK(p.tutorial().step == 12); // (all done but the reading of its own)
		}
		p.play(g);
	}
	p.ui->frame(1.0 / 60.0);
	CHECK(p.ui->lab().view().notebook.back().of == std::optional<std::string>("m2"));
	CHECK(p.tutorial().step == 13);
}
