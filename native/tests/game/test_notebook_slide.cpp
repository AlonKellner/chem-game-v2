// The flames experiment's Ba step walked for SM1 (Stage 1571, GAME_SPEC §18 SM1; docs/TDD_1571_NOTEBOOK_SLIDES.md). Main's
// smooth walk (run 51923164213) found its steps 22 and 25 ("Ba's band in the notebook", "Cu's band in the notebook")
// changing at once, by 108 and 111 on the eye. Played here as chem_tool smooth plays it (lab::play_as_person over the
// tutorial's own gestures) and walked as it walks (SmoothScreen, SmoothWalk, SmoothMeasure{}: the walk's own limits),
// the tutorial cut to the steps that bring the flame there: the burner opened, the viewer's probe in the flame, barium
// in it, and Ba written in the notebook.
#include "lab/lab.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include "pupil.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <utility>
#include <vector>

TEST_CASE("notebook slides: the flames experiment played at a person's pace from barium put in the flame to Ba written in the notebook: nothing on the bench changes at once (Stage 1571)") {
	std::vector<lab::SmoothExcluded> declared;
	std::vector<std::string> excluded;
	std::string refused;
	REQUIRE_MESSAGE(lab::smooth_excluded(pupil::read("data/smooth.json"), declared, refused), refused);
	for (const lab::SmoothExcluded &e : declared) {
		excluded.push_back(e.id);
	}
	const std::string bench = pupil::read("data/benches/flames.json");
	nlohmann::json tutorial = nlohmann::json::parse(pupil::read("data/tutorials/flames.json"));
	{
		const nlohmann::json all = tutorial["steps"];
		REQUIRE(all.size() > 21);
		REQUIRE(all[20]["title"] == "Barium");
		REQUIRE(all[21]["title"] == "Ba's band in the notebook");
		tutorial["steps"] = nlohmann::json::array({ all[0], all[1], all[2], all[20], all[21] }); // (walked from the fourth)
	}
	const std::string cut = tutorial.dump();
	constexpr int WALKED_FROM = 3;
	double clock_ms = 0.0; // (the screens' clock, the same each run: chem_tool smooth's)
	const auto clock = [&clock_ms] { return clock_ms += 0.25; };
	std::string why;
	std::unique_ptr<lab::Pupil> pupil = lab::Pupil::open(bench, cut, true, why);
	REQUIRE_MESSAGE(pupil != nullptr, why);
	pupil->ui->set_clock(clock);
	std::unique_ptr<lab::SmoothScreen> screen;
	std::unique_ptr<lab::SmoothWalk> walk;
	std::vector<std::pair<double, int>> stepped; // (the walk's seconds as each step began)
	double walked_s = 0.0;
	int played = 0;
	pupil->on_frame = [&](double seconds) {
		++played;
		const int step = pupil->tutorial().step;
		if (!walk && step >= WALKED_FROM && !pupil->ui->hand_busy()) {
			screen = std::make_unique<lab::SmoothScreen>(*pupil->ui, [&] {
				std::string no;
				std::unique_ptr<lab::Pupil> other = lab::Pupil::open(bench, cut, true, no);
				std::unique_ptr<lab::Ui> ui = other ? std::move(other->ui) : nullptr;
				if (ui) {
					ui->set_clock(clock);
				}
				return ui;
			});
			walk = std::make_unique<lab::SmoothWalk>(*screen, lab::SmoothMeasure{}, excluded);
		}
		if (!walk) {
			pupil->ui->frame(seconds);
			return;
		}
		if (stepped.empty() || stepped.back().second != step + 1) {
			stepped.emplace_back(walked_s, step + 1);
		}
		walk->frame(seconds);
		walked_s += seconds;
	};
	REQUIRE_MESSAGE(lab::play_as_person(*pupil, 600.0, why), why);
	REQUIRE(walk != nullptr);
	walk->finish();

	const lab::SmoothReport &report = walk->report();
	for (const lab::SmoothFound &f : report.found) {
		int step = 0;
		for (const auto &[at, s] : stepped) {
			step = at <= f.screen_s + 1.0e-9 ? s : step;
		}
		MESSAGE("changed at once at " << f.screen_s << " s of the walk (step " << step << " of the cut tutorial), a frame of " << f.frame_s * 1.0e9 << " ns: the tile at " << f.move.x << "," << f.move.y
				<< ", " << f.move.samples << " samples, " << f.move.eye << " on the eye, " << f.move.tiles << " tiles, body " << f.move.body << "; " << f.alike << " alike; excluded: " << f.excluded);
	}
	MESSAGE(played << " frames played, " << report.frames << " walked over " << walked_s << " s; " << report.violations() << " violations, " << report.unresolved << " unresolved");
	CHECK(screen->failure() == "");
	CHECK(report.shown > 0);
	CHECK(lab::check_SM1(report) == "");
}
