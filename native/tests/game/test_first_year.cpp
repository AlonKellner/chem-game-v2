// The first year's experiments (docs/roadmap/EXPERIMENTS_FIRST_YEAR.md, track T-Y1): what no one experiment holds.
// Each experiment's own tests are in test_first_year_<id>.cpp (Stage 836); their helpers in first_year.hpp.
// (Nernst's equation's is in test_circuit_lab.cpp.)
#include "first_year.hpp"

using namespace first_year;

TEST_CASE("a strict tutorial: a laid tubing is chosen by a click only in a step that asks for it, and its menu's button is named where it is (Stage 673)") {
	Pupil p("data/benches/nernst.json", "data/tutorials/nernst.json");
	const auto chosen = [&] {
		float x = 0.0f, y = 0.0f;
		REQUIRE(p.ui->locate("tubing:bridge", x, y));
		for (const bool down : { false, true, false }) {
			p.ui->pointer(x, y, down);
			p.ui->frame(1.0 / 60.0);
		}
		return p.ui->locate("tubing:bridge:off", x, y);
	};
	const auto to = [&](int step) {
		for (int guard = 0; guard < 50 && p.tutorial().step < step; ++guard) {
			const int at = p.tutorial().step;
			for (const lab::TutorialGesture &g : p.ui->tutorial()->gestures()) {
				p.play(g);
			}
			p.watch([&] { return p.tutorial().step != at; }, 60.0);
		}
		REQUIRE(p.tutorial().step == step);
	};
	to(3); // "Record it": the bridge is laid, and the step asks for the meter alone
	CHECK_FALSE(chosen());
	// its menu's button is found back where it is (name_at, the recorder's): over a clip it stands on too
	const auto found_back = [&] {
		float x = 0.0f, y = 0.0f;
		REQUIRE(p.ui->locate("tubing:bridge:off", x, y));
		return p.ui->name_at(x, y);
	};
	to(4); // "Ten times weaker": it asks for the bridge to be taken off
	CHECK(chosen());
	CHECK(found_back() == "tubing:bridge:off");
	for (const int step : { 6, 8, 10, 12 }) { // each next cell's: in step 11, over the clip on copper2 (the train's run 50899484891)
		CAPTURE(step);
		to(step);
		for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p.ui->tutorial()->gestures())) {
			p.play(g);
			if (g.what == "tubing:bridge") {
				break;
			}
		}
		CHECK(found_back() == "tubing:bridge:off");
	}
}
