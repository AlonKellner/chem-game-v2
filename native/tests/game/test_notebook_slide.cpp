// The notebook slides in and out (Stage 1571, GAME_SPEC §13.1 "A booknote rested on, a panel slid in", §18 SM1;
// docs/TDD_1571_NOTEBOOK_SLIDES.md). The flames experiment's smooth walk (main's run 51923164213) found its steps 22 and 25
// ("Ba's band in the notebook", "Cu's band in the notebook") changing at once over 20 tiles, by 108 and 111 on the eye:
// the notebook opened by a press covered the bench under it in one frame (Ui::Impl::covers), the barium and copper flames'
// bands behind it among what went. Played here as that step is played, at a person's pace, and walked as the walk walks it.
#include "lab/lab.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"

#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

// A hand at a person's pace (test_ui_candle.cpp's): the pointer glides over frames of 1/60 s, rests a second between
// gestures, holds its button a tenth of a second in a click
struct PacedHand {
	static constexpr int GLIDE = 45, REST = 60, PRESS = 6;
	lab::Ui &ui;
	std::function<void()> frame;
	float x = 960.0f, y = 600.0f;
	bool down = false;

	PacedHand(lab::Ui &screen, std::function<void()> play) : ui(screen), frame(std::move(play)) {}

	void frames(int n) {
		for (int k = 0; k < n; ++k) {
			ui.pointer(x, y, down);
			frame();
			REQUIRE_MESSAGE(!ui.lab().failed(), ui.message());
		}
	}
	void glide_to(float to_x, float to_y) {
		const float from_x = x, from_y = y;
		for (int k = 1; k <= GLIDE; ++k) {
			const float t = static_cast<float>(k) / static_cast<float>(GLIDE);
			x = from_x + (to_x - from_x) * t;
			y = from_y + (to_y - from_y) * t;
			frames(1);
		}
	}
	void glide(const std::string &what) {
		std::vector<std::array<float, 2>> way;
		REQUIRE_MESSAGE(reach::way_to(ui, what, x, y, down, way), "not on the screen: " << what);
		for (const auto &point : way) {
			glide_to(point[0], point[1]);
		}
	}
	void click(const std::string &what) {
		frames(REST);
		glide(what);
		frames(PRESS);
		down = true;
		frames(PRESS);
		down = false;
		frames(1);
	}
};

} // namespace

TEST_CASE("notebook slides: the flames experiment's Ba step at a person's pace, the notebook opened by a press over the barium flame and shut again: nothing on the bench changes at once (Stage 1571)") {
	std::vector<lab::SmoothExcluded> declared;
	std::vector<std::string> excluded;
	std::string refused;
	REQUIRE_MESSAGE(lab::smooth_excluded(pupil::read("data/smooth.json"), declared, refused), refused);
	for (const lab::SmoothExcluded &e : declared) {
		excluded.push_back(e.id);
	}
	double clock_ms = 0.0; // (the screens' clock, the same each run: chem_tool smooth's)
	const auto clock = [&clock_ms] { return clock_ms += 0.25; };
	const std::string bench = pupil::read("data/benches/flames.json");
	const auto open = [&] {
		std::string why;
		auto ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->set_clock(clock);
		return ui;
	};
	auto ui = open();
	std::string why;
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "flame_test", "burner": "burner", "from": "barium"})", why), why);
	std::unique_ptr<lab::SmoothScreen> screen;
	std::unique_ptr<lab::SmoothWalk> walk;
	int played = 0;
	PacedHand hand(*ui, [&] {
		if (walk) {
			walk->frame(1.0 / 60.0);
		} else {
			ui->frame(1.0 / 60.0);
		}
		++played;
	});
	hand.frames(60); // (the flame lit, the barium in it)
	REQUIRE_FALSE(ui->hand_busy());
	screen = std::make_unique<lab::SmoothScreen>(*ui, open);
	walk = std::make_unique<lab::SmoothWalk>(*screen, lab::SmoothMeasure{}, excluded);

	// the step's play: the notebook opened, Ba written as 514, the notebook shut
	hand.click("notebook");
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("notebook:write:label", x, y));
	hand.frames(30); // (the step's typing and writing are the notebook's own: no change of the bench)
	hand.click("notebook");
	CHECK_FALSE(ui->locate("notebook:write:label", x, y));
	hand.frames(30);
	walk->finish();

	const lab::SmoothReport &report = walk->report();
	for (const lab::SmoothFound &f : report.found) {
		MESSAGE("changed at once at " << f.screen_s << " s, a frame of " << f.frame_s << " s: the tile at " << f.move.x << "," << f.move.y << ", " << f.move.samples << " samples, "
				<< f.move.eye << " on the eye, " << f.move.tiles << " tiles, body " << f.move.body << "; excluded: " << f.excluded);
	}
	MESSAGE(played << " frames played, " << report.frames << " walked; " << report.violations() << " violations, " << report.unresolved << " unresolved");
	CHECK(screen->failure() == "");
	CHECK(report.shown > 0);
	CHECK(lab::check_SM1(report) == "");
}
