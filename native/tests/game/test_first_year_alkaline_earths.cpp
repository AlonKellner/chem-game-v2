// alkaline_earths's tests (docs/roadmap/EXPERIMENTS_FIRST_YEAR.md, track T-Y1): played through the screen with its own
// gestures, strict and free, at once and at a person's pace, and its report checked (first_year.hpp, Stage 836).
#include "first_year.hpp"

using namespace first_year;

TEST_CASE("experiment alkaline_earths: followed strict, each tube goes cloudy or stays clear as the report says (Stage 828)") {
	Pupil p("data/benches/alkaline_earths.json", "data/tutorials/alkaline_earths.json");
	pupil::follow_through(p, 3600);
	completed(p);
	const auto mg = [&](const std::string &tube, const std::string &solid) { return value_of(p, tube + "." + solid + ".mol") * 1e6; };
	MESSAGE("umol: ", mg("ca_so4", "gypsum"), " ", mg("sr_so4", "strontium_sulfate"), " ", mg("ba_so4", "barium_sulfate"), " ", mg("mg_oh", "magnesium_hydroxide"), " ", mg("ca_oh", "calcium_hydroxide"));
	CHECK(mg("ca_so4", "gypsum") > 50.0);
	CHECK(mg("sr_so4", "strontium_sulfate") > 150.0);
	CHECK(mg("ba_so4", "barium_sulfate") > 150.0);
	CHECK(mg("mg_co3", "magnesium_carbonate") > 80.0);
	CHECK(mg("ca_co3", "calcium_carbonate") > 150.0);
	CHECK(mg("sr_co3", "strontium_carbonate") > 150.0);
	CHECK(mg("ba_co3", "barium_carbonate") > 150.0);
	CHECK(mg("mg_oh", "magnesium_hydroxide") > 80.0);
	CHECK(mg("ca_oh", "calcium_hydroxide") > 5.0);
	CHECK(mg("x_oh", "magnesium_hydroxide") > 80.0);
	CHECK(mg("x_co3", "magnesium_carbonate") > 80.0);
	// the strontium's and barium's hydroxide tubes stay clear: a trace of the air's carbonate at most
	CHECK(mg("sr_oh", "strontium_carbonate") < 1.0);
	CHECK(mg("ba_oh", "barium_carbonate") < 1.0);
	CHECK(mg("mg_so4", "magnesium_hydroxide") < 1.0);
	// the right choices, picked, are right
	const auto &rows = p.ui->tutorial()->report();
	REQUIRE(rows.size() == 6);
	for (size_t k = 0; k < rows.size(); ++k) {
		for (size_t i = 0; i < rows[k].choices.size(); ++i) {
			if (value_of(p, rows[k].choices[i].truth) > 0.0) {
				p.click("report:" + std::to_string(k) + ":" + std::to_string(i));
			}
		}
	}
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
}

TEST_CASE("experiment alkaline_earths: played as a person plays it, strict, it completes (Stage 828)") {
	Pupil p("data/benches/alkaline_earths.json", "data/tutorials/alkaline_earths.json");
	pupil::play_as_person(p, 3600);
	completed(p);
}

TEST_CASE("experiment alkaline_earths: followed with its own gestures, free, it completes (Stage 828)") {
	Pupil p("data/benches/alkaline_earths.json", "data/tutorials/alkaline_earths.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}

TEST_CASE("experiment alkaline_earths: strict, the hydroxide step takes the black card after the pours and passes only with the Ca2+ tube on it (Stage 1026)") {
	Pupil p("data/benches/alkaline_earths.json", "data/tutorials/alkaline_earths.json");
	const auto gestures = [&] { return std::vector<lab::TutorialGesture>(p.ui->tutorial()->gestures()); };
	const auto play = [&](const lab::TutorialGesture &g) {
		p.play(g);
		CHECK_MESSAGE(p.ui->message().empty(), p.ui->message());
	};
	for (int step = 0; step < 2; ++step) {
		for (const lab::TutorialGesture &g : gestures()) {
			play(g);
		}
		p.watch([&] { return p.tutorial().step > step; }, 600);
	}
	const std::vector<lab::TutorialGesture> all = gestures();
	REQUIRE(all.size() == 10);
	for (size_t i = 0; i < 8; ++i) {
		play(all[i]);
	}
	const auto poured = [&] {
		const std::vector<lab::TutorialCheck> checks = p.tutorial().checks;
		return checks.size() == 5 && checks[0].done && checks[1].done && checks[2].done && checks[3].done;
	};
	p.watch(poured, 600);
	p.ui->frame(1.0);
	CHECK(p.tutorial().step == 2); // the four poured: not passed before a look against black
	CHECK(!p.tutorial().checks[4].done);
	play(all[8]); // the card from the supplies, set down
	CHECK(p.tutorial().step == 2);
	play(all[9]); // the Ca2+ tube stood on it
	p.watch([&] { return p.tutorial().step > 2; }, 60);
	CHECK(p.item("ca_oh").held_by >= 0);
	CHECK(p.ui->lab().view().items[static_cast<size_t>(p.item("ca_oh").held_by)].id == "black_card");
}
