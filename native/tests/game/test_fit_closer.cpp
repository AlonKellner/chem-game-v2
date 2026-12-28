// Fit closer (Stage 1669, GAME_SPEC §13.1; the user, play note 4, 2026-12-27: "The margins for `fit` are too large. On
// most levels, the default view fits the entire grid within, and the grid is the definition of the level bounds. The
// farthest zoom should at most fit the entire grid on screen, no more than that. In general, fit should be closer."):
// the farthest zoom out shows the level's grid whole and no more, and a fit leaves a twentieth of what it fits, read at a
// person's pace on the benches of several grids.
#include "lab/glassware.hpp"
#include "lab/ui.hpp"
#include "lab/view.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

constexpr float ROOM_X = 0, ROOM_Y = 64, ROOM_W = 1920, ROOM_H = 1016; // the view's part of the screen
constexpr float BENCH_X = 400, BENCH_Y = 440, BENCH_FRONT = 44;        // the grid's corner; its front shown (BENCH_SHOWN)

struct Person {
	std::unique_ptr<lab::Ui> ui;
	double clock_ms = 0.0;
	float x = 960, y = 600;
	bool down = false;
	explicit Person(const std::string &bench) {
		std::string why;
		ui = lab::Ui::open(pupil::read(bench), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->set_clock([this] { return clock_ms; });
		pause(0.5);
	}
	void frame() {
		clock_ms += 1000.0 / 60.0;
		ui->pointer(x, y, down, 0);
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	void pause(double seconds) {
		for (int f = 0; f < static_cast<int>(seconds * 60.0); ++f) {
			frame();
		}
	}
};

} // namespace

TEST_CASE("fit: the farthest zoom out shows the level's grid whole and no more, on benches of several grids (Stage 1669)") {
	for (const char *bench : { "data/benches/demo.json", "data/benches/titration.json", "data/puzzles/carry_safely.json", "data/benches/torricelli.json", "data/puzzles/copper_from_blue.json" }) {
		CAPTURE(bench);
		Person p(bench);
		const lab::LabView &lv = p.ui->lab().view();
		const float square = std::min(1120.0f / static_cast<float>(lv.cols), 600.0f / static_cast<float>(lv.rows));
		const float gw = static_cast<float>(lv.cols) * square, gh = std::min(static_cast<float>(lv.rows) * square + BENCH_FRONT, ROOM_Y + ROOM_H - BENCH_Y);
		CAPTURE(lv.cols);
		CAPTURE(lv.rows);
		// a person's wheel, a notch at a time, in a little and then out as far as the game allows, about three points of the screen
		for (const float at : { 300.0f, 960.0f, 1700.0f }) {
			p.ui->zoom(at, 700.0f, 3.0f);
			p.pause(0.3);
			for (int notch = 0; notch < 40; ++notch) {
				p.ui->zoom(at, 700.0f, 0.8f);
				p.pause(0.05);
			}
			p.pause(0.5);
			const lab::View v = p.ui->view();
			const float vw = ROOM_W / v.scale, vh = ROOM_H / v.scale;
			CAPTURE(v.scale);
			// no farther than the grid fits: its one tighter side is the screen's whole, the other a grid's or less
			CHECK((vw <= gw * 1.001f || vh <= gh * 1.001f));
			CHECK(v.scale > 1.0f);
			// and what is shown of that side lies within the grid
			if (vh <= gh * 1.001f) {
				CHECK(v.y >= BENCH_Y - 0.5f);
				CHECK(v.y + vh <= BENCH_Y + gh + 0.5f);
			}
			if (vw <= gw * 1.001f) {
				CHECK(v.x >= BENCH_X - 0.5f);
				CHECK(v.x + vw <= BENCH_X + gw + 0.5f);
			}
			// dragged by a hand as far as it goes, still no more than the grid
			for (int k = 0; k < 20; ++k) {
				p.ui->pan(-300.0f, -300.0f);
				p.pause(0.05);
			}
			const lab::View w = p.ui->view();
			CHECK(w.scale == v.scale);
			CHECK((vw > gw * 1.001f || w.x >= BENCH_X - 0.5f));
			CHECK((vh > gh * 1.001f || w.y >= BENCH_Y - 0.5f));
		}
	}
}

TEST_CASE("fit: the view's fit leaves a twentieth of what it fits, the opening view is as it was, and the limit holds (Stage 1669)") {
	const lab::ViewRoom room{ ROOM_X, ROOM_Y, ROOM_W, ROOM_H };
	CHECK(lab::FIT_CLOSE <= 0.05f);
	CHECK(lab::FIT_MARGIN == 0.25f); // (the opening view's, the user's word of Stage 290: not changed)
	// a box in the middle, as wide as the room takes: its sides FIT_CLOSE of its width in from the screen's
	const lab::ViewRoom box{ 600, 300, 460, 200 };
	const lab::View fit = lab::view_fit(room, box, lab::FIT_CLOSE);
	const float gap = lab::screen_x(fit, room, box.x) - ROOM_X;
	CHECK(gap <= 0.05f * (ROOM_W - 2.0f * gap) + 0.5f);
	CHECK(fit.scale > lab::view_fit(room, box).scale); // (closer than the opening view's quarter)
	// a box wider than the grid: never farther out than the limit
	const lab::ViewRoom limit{ 400, 440, 1120, 640 };
	const lab::View held = lab::view_fit(room, lab::ViewRoom{ 300, 300, 1400, 800 }, lab::FIT_CLOSE, lab::FIT_MOST, limit);
	CHECK(held.scale >= lab::view_least(room, limit));
	CHECK(lab::view_least(room, limit) > 1.0f);
}

TEST_CASE("fit: the fit command on a compact bench is closer than the opening view and never wider than the grid; Home is the opening view (Stage 1669)") {
	for (const char *bench : { "data/benches/demo.json", "data/puzzles/carry_safely.json", "data/benches/torricelli.json" }) {
		CAPTURE(bench);
		Person p(bench);
		const lab::View first = p.ui->view();
		const lab::LabView &lv = p.ui->lab().view();
		const float square = std::min(1120.0f / static_cast<float>(lv.cols), 600.0f / static_cast<float>(lv.rows));
		const float least = std::min(ROOM_W / (static_cast<float>(lv.cols) * square), ROOM_H / std::min(static_cast<float>(lv.rows) * square + BENCH_FRONT, ROOM_Y + ROOM_H - BENCH_Y));
		// zoomed away, then "fit" pressed as a hand does
		p.ui->zoom(960.0f, 600.0f, 2.0f);
		p.pause(0.5);
		float fx = 0, fy = 0;
		REQUIRE(p.ui->locate("view:fit", fx, fy));
		p.x = fx;
		p.y = fy;
		p.pause(0.3);
		p.down = true;
		p.frame();
		p.down = false;
		p.pause(0.5);
		const lab::View fit = p.ui->view();
		CHECK(fit.scale >= least - 0.001f); // (never wider than the grid)
		CHECK(fit.scale >= first.scale - 0.001f); // (as close as the opening view, or closer)
		CHECK(fit.scale <= lab::FIT_MOST);
		// Home: the opening view again
		p.ui->key(lab::Ui::KeyView);
		p.pause(0.5);
		CHECK(p.ui->view() == first);
	}
}

TEST_CASE("fit: seen whole, a hand that goes from a small vessel under the tap to its bar by the straight way keeps the bar, and a press on it fills (Stage 1669)") {
	Person p("data/benches/tap.json");
	std::string why;
	REQUIRE_MESSAGE(p.ui->lab().command(R"({"do":"place","item":"beaker_1000ml","at":[39,13]})", why), why);
	REQUIRE_MESSAGE(p.ui->lab().command(R"({"do":"place","item":"beaker_250ml","at":[20,15]})", why), why);
	p.ui->whole_view();
	p.pause(0.5);
	float vx = 0, vy = 0;
	REQUIRE(p.ui->locate("item:beaker_250ml", vx, vy));
	// from up and to the left, to the vessel, rested on it, then straight to where its bar is shown
	const auto go = [&](float tx, float ty) {
		const float sx = p.x, sy = p.y;
		for (int f = 1; f <= 20; ++f) {
			p.x = sx + (tx - sx) * f / 20.0f;
			p.y = sy + (ty - sy) * f / 20.0f;
			p.frame();
		}
	};
	p.x = vx - 200;
	p.y = vy - 100;
	go(vx, vy);
	p.pause(0.5);
	float bx = 0, by = 0;
	REQUIRE(p.ui->locate("fill:beaker_250ml@150", bx, by));
	go(bx, by);
	// arrived: the bar is still there, and a press on it starts the fill (the tap opens)
	CHECK(p.ui->locate("fill:beaker_250ml@150", bx, by));
	p.down = true;
	p.frame();
	p.down = false;
	p.pause(1.0);
	bool open = false;
	for (const lab::ItemView &it : lab::LabView(p.ui->lab().view()).items) {
		open = open || (it.kind == "water_tap" && it.cap > 0.0);
	}
	CHECK(open);
}


TEST_CASE("fit: the fit command takes in the squares a lesson's step asks the hand to reach (Stage 1669)") {
	std::string why;
	nlohmann::json tut = nlohmann::json::parse(pupil::read("data/tutorials/tap.json"));
	tut.at("steps").at(0)["play"] = nlohmann::json::array({ { { "drag", { "item:beaker_1000ml", "square:52,26" } } } });
	std::unique_ptr<lab::Pupil> made = lab::Pupil::open(pupil::read("data/benches/tap.json"), tut.dump(), true, why);
	REQUIRE_MESSAGE(made != nullptr, why);
	made->ui->frame(1.0 / 60.0);
	made->ui->zoom(900.0f, 600.0f, 4.0f);
	made->ui->frame(1.0);
	float fx = 0, fy = 0;
	REQUIRE(made->ui->locate("view:fit", fx, fy));
	made->ui->pointer(fx, fy, false);
	made->ui->pointer(fx, fy, true);
	made->ui->pointer(fx, fy, false);
	made->ui->frame(1.0);
	float sx = 0, sy = 0;
	CHECK(made->ui->locate("square:52,26", sx, sy)); // (the step's far square, in view)
	CHECK(made->ui->locate("item:beaker_1000ml", sx, sy)); // (and what is placed)
}

TEST_CASE("fit: zoomed, a vessel in hand moves by the hand's own step as the hand crosses the top bar's edge (Stage 1669)") {
	// (main's run, de553817b6: the largest step 6.0 px for a hand moving 6 px a frame; this stage's view rules keep it)
	Person p("data/benches/tap.json");
	float ix = 0, iy = 0;
	REQUIRE(p.ui->locate("item:beaker_1000ml", ix, iy));
	p.ui->zoom(ix, iy, 3.6f);
	p.pause(1.0);
	REQUIRE(p.ui->locate("item:beaker_1000ml", ix, iy));
	p.x = ix;
	p.y = iy;
	p.pause(0.2);
	p.down = true;
	p.frame();
	p.down = false;
	p.pause(0.2);
	float worst = 0, at_y = 0;
	while (p.y > 20) {
		float ax = 0, ay = 0, bx = 0, by = 0;
		REQUIRE(p.ui->locate("held:beaker_1000ml", ax, ay));
		p.y -= 6;
		p.frame();
		REQUIRE(p.ui->locate("held:beaker_1000ml", bx, by));
		const float step = std::hypot(bx - ax, by - ay);
		if (step > worst) {
			worst = step;
			at_y = p.y;
		}
	}
	MESSAGE("largest step of the held vessel in one frame: " << worst << " px, the hand at y = " << at_y);
	CHECK_MESSAGE(worst <= 6.01f, "the held vessel moved " << worst << " px in one frame, the hand at y = " << at_y); // (one pointer step)
}
