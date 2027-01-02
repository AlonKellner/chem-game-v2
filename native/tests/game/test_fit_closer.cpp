// Fit closer (Stage 1669, GAME_SPEC §13.1; the user, play note 4, 2026-12-27: "The margins for `fit` are too large. On
// most levels, the default view fits the entire grid within, and the grid is the definition of the level bounds. The
// farthest zoom should at most fit the entire grid on screen, no more than that. In general, fit should be closer."):
// the farthest zoom out shows the level's grid whole and no more, and a fit leaves a twentieth of what it fits, read at a
// person's pace on the benches of several grids.
#include "lab/glassware.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "lab/view.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <algorithm>
#include <array>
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
			// and in every direction, to both of its edges (a drag from a view the wheel brought there is the grid's to clamp)
			for (const float sign : { 1.0f, -1.0f }) {
				for (int k = 0; k < 20; ++k) {
					p.ui->pan(sign * 300.0f, -sign * 300.0f);
					p.pause(0.05);
				}
				const lab::View u = p.ui->view();
				CAPTURE(sign);
				CHECK(u.scale == v.scale);
				if (vw <= gw * 1.001f) {
					CHECK(u.x >= BENCH_X - 0.5f);
					CHECK(u.x + vw <= BENCH_X + gw + 0.5f);
				}
				if (vh <= gh * 1.001f) {
					CHECK(u.y >= BENCH_Y - 0.5f);
					CHECK(u.y + vh <= BENCH_Y + gh + 0.5f);
				}
			}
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
	CHECK(gap >= 0.05f * (ROOM_W - 2.0f * gap) - 0.5f); // (and not less: a twentieth)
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
		float ox = 0, oy = 0;
		CHECK(p.ui->locate("view:fit", ox, oy)); // (Stage 1669: the fit button is there while the view is not the fit)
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
		// closer than the opening view wherever there is room to be (the opening view not at the closest a fit goes)
		if (first.scale < lab::FIT_MOST - 0.01f) {
			CHECK(fit.scale > first.scale);
		}
		// and fit is what it is: the button gone, a second press nowhere to go
		CHECK(!p.ui->locate("view:fit", ox, oy));
		// Home: the opening view again
		p.ui->key(lab::Ui::KeyView);
		p.pause(0.5);
		CHECK(p.ui->view() == first);
	}
}

TEST_CASE("fit: seen whole, a hand that goes from a small vessel under the tap to its bar by the straight way keeps the bar, and a press on it fills (Stage 1669)") {
	Person p("data/benches/tap.json");
	std::string why;
	REQUIRE_MESSAGE(p.ui->lab().command(R"({"do":"place","item":"beaker_1000ml","at":[39,19]})", why), why);
	REQUIRE_MESSAGE(p.ui->lab().command(R"({"do":"place","item":"beaker_250ml","at":[20,21]})", why), why);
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

TEST_CASE("fit: zoomed in a notch at a time, the point under the pointer stays under it to half a pixel and the view stays within the grid it started in (Stage 1669)") {
	for (const char *bench : { "data/benches/demo.json", "data/benches/torricelli.json", "data/benches/density_column.json" }) {
		CAPTURE(bench);
		Person p(bench);
		const lab::ViewRoom room{ ROOM_X, ROOM_Y, ROOM_W, ROOM_H };
		// out to the farthest zoom, which lies on the grid, then in about three points of the screen, a notch at a time
		for (int notch = 0; notch < 40; ++notch) {
			p.ui->zoom(960.0f, 700.0f, 0.8f);
			p.pause(0.05);
		}
		p.pause(0.5);
		for (const float at : { 300.0f, 960.0f, 1700.0f }) {
			for (int notch = 0; notch < 4; ++notch) {
				const lab::View before = p.ui->view();
				const float lx = lab::layout_x(before, room, at), ly = lab::layout_y(before, room, 700.0f);
				p.ui->zoom(at, 700.0f, 1.25f);
				p.pause(0.5);
				const lab::View after = p.ui->view();
				CHECK(std::fabs(lab::screen_y(after, room, ly) - 700.0f) <= 0.5f);
				CHECK(std::fabs(lab::screen_x(after, room, lx) - at) <= 0.5f);
				// what was shown is all there is: a view zoomed in about one of its points lies within the one it was
				CHECK(after.x >= before.x - 0.5f);
				CHECK(after.y >= before.y - 0.5f);
				CHECK(after.x + ROOM_W / after.scale <= before.x + ROOM_W / before.scale + 0.5f);
				CHECK(after.y + ROOM_H / after.scale <= before.y + ROOM_H / before.scale + 0.5f);
			}
			for (int notch = 0; notch < 40; ++notch) {
				p.ui->zoom(960.0f, 700.0f, 0.8f);
				p.pause(0.05);
			}
			p.pause(0.5);
		}
	}
}

TEST_CASE("fit: zoomed out toward the farthest from a view panned off the grid, no event lurches: the same event from the grid and the share of the pull it gains (Stage 1669)") {
	const lab::ViewRoom room{ ROOM_X, ROOM_Y, ROOM_W, ROOM_H };
	const lab::ViewRoom limit{ 400, 440, 1120, 640 }; // (the demo's grid, its front cut by the room's foot)
	const float least = lab::view_least(room, limit);
	REQUIRE(least > 1.2f);
	const auto on_grid = [&](lab::View v) { // the same view lying on the grid at its scale
		const float lo_x = limit.x, hi_x = limit.x + limit.w - room.w / v.scale, lo_y = limit.y, hi_y = limit.y + limit.h - room.h / v.scale;
		v.x = hi_x < lo_x ? (lo_x + hi_x) / 2.0f : std::clamp(v.x, lo_x, hi_x);
		v.y = hi_y < lo_y ? (lo_y + hi_y) / 2.0f : std::clamp(v.y, lo_y, hi_y);
		return v;
	};
	const auto corner = [&](const lab::View &v) { return std::array<float, 2>{ lab::screen_x(v, room, limit.x), lab::screen_y(v, room, limit.y) }; };
	const auto moved = [&](const lab::View &a, const lab::View &b) { return std::hypot(corner(b)[0] - corner(a)[0], corner(b)[1] - corner(a)[1]); };
	const float start = std::max(1.9f, 1.2f * least);
	float worst = 0.0f;
	for (const float factor : { 0.99f, 0.8f }) {
		for (int side = 0; side < 4; ++side) {
			CAPTURE(factor);
			CAPTURE(side);
			lab::View v = lab::view_centred_on(room, 960.0f, 760.0f, start);
			v = lab::view_panned(v, room, side == 0 ? 1e5f : side == 1 ? -1e5f : 0.0f, side == 2 ? 1e5f : side == 3 ? -1e5f : 0.0f); // the room's edge on that side
			for (int event = 0; event < 80; ++event) {
				const lab::View next = lab::view_zoomed(v, room, 960.0f, 700.0f, factor, limit);
				lab::View pull; // what the zoom adds to the pull alone: the form the screen owes; `next` pays it at once
				const lab::View anchored = lab::view_zoomed(v, room, 960.0f, 700.0f, factor, limit, &pull);
				const float w_old = lab::view_on_grid_weight(v.scale, least), w_new = lab::view_on_grid_weight(next.scale, least);
				const float gained = w_old >= 1.0f ? 0.0f : std::clamp(1.0f - (1.0f - w_new) / (1.0f - w_old), 0.0f, 1.0f);
				const float offset = moved(anchored, on_grid(anchored)); // what is left to pull, at the new scale
				const float step = moved(v, next), own = moved(v, anchored);
				worst = std::max(worst, step);
				CHECK(step <= own + gained * offset + 1.0f); // (the event's own step about the pointer, and the share of the pull it gains)
				if (v.scale <= least * 1.0001f) {
					CHECK(step <= 0.001f); // (at the farthest a further notch out moves nothing)
				}
				v = next;
			}
			// and ends lying on the grid at the farthest scale
			CHECK(v.scale == doctest::Approx(least));
			const lab::View g = on_grid(v);
			CHECK(std::fabs(v.x - g.x) <= 0.5f);
			CHECK(std::fabs(v.y - g.y) <= 0.5f);
		}
	}
	MESSAGE("the largest step of the grid's corner in one event, the pull paid at once as in this case alone (the screen owes it: the next case): " << worst << " px");
}

TEST_CASE("fit: a zoom out's pull onto the grid is owed and paid over the frames after, at 60 fps from the four sides, wheel and pinch, no faster than the fit button's way home (Stage 1669)") {
	const lab::ViewRoom room{ ROOM_X, ROOM_Y, ROOM_W, ROOM_H };
	const lab::ViewRoom limit{ 400, 440, 1120, 640 };
	const float least = lab::view_least(room, limit);
	const float start = std::max(1.9f, 1.2f * least);
	const auto corner = [&](const lab::View &v) { return std::array<float, 2>{ lab::screen_x(v, room, limit.x), lab::screen_y(v, room, limit.y) }; };
	for (const bool pinch : { false, true }) {
		for (int side = 0; side < 4; ++side) {
			CAPTURE(pinch);
			CAPTURE(side);
			lab::View v = lab::view_centred_on(room, 960.0f, 760.0f, start);
			v = lab::view_panned(v, room, side == 0 ? 1e5f : side == 1 ? -1e5f : 0.0f, side == 2 ? 1e5f : side == 3 ? -1e5f : 0.0f);
			lab::ViewOwed owed;
			double now = 0.0;
			float most = 0.0f, most_change = 0.0f, last = 0.0f, total = 0.0f;
			int quiet = 0;
			for (int frame = 0; frame < 240; ++frame) {
				now += 1000.0 / 60.0;
				// the hand: one notch of 0.8 at the first frame, or a pinch of 0.99 at each of the first twenty
				if (frame == 0 || (pinch && frame < 20)) {
					lab::View pull = lab::view_owed_left(owed);
					v = lab::view_zoomed(v, room, 960.0f, 700.0f, pinch ? 0.99f : 0.8f, limit, &pull);
					if (pull.x != 0.0f || pull.y != 0.0f) {
						lab::view_owe(owed, pull, now);
					}
				}
				// the pull alone: what the frame's payment moves, at the scale it is paid at
				const lab::View before = v;
				v = lab::view_pay(v, owed, now, room);
				const float step = std::hypot(corner(v)[0] - corner(before)[0], corner(v)[1] - corner(before)[1]);
				most = std::max(most, step);
				most_change = std::max(most_change, std::fabs(step - last));
				total += step;
				last = step;
				quiet = step < 0.0005f ? quiet + 1 : 0;
			}
			CHECK(!owed.any()); // (ends at rest, paid)
			CHECK(quiet > 100);
			// no faster than the fit button's way home over the same distance: a smoothstep over VIEW_GLIDE_MS, its peak a frame
			const float frames = static_cast<float>(lab::VIEW_GLIDE_MS) * 60.0f / 1000.0f;
			const float peak = 1.5f * total / frames;
			MESSAGE((pinch ? "pinch" : "wheel") << " from side " << side << ": the pull alone, most in a frame " << most << " px, most change between frames " << most_change << " px, the whole " << total << " px (the fit button's peak over it " << peak << " px)");
			CHECK(most <= peak * 1.05f + 0.5f);
			CHECK(std::fabs(v.scale - least) < 0.01f);
			const lab::View g = lab::view_within(v, room, limit);
			CHECK(std::fabs(v.x - g.x) <= 0.5f); // (the pull paid: on the grid)
			CHECK(std::fabs(v.y - g.y) <= 0.5f);
		}
	}
}

TEST_CASE("fit: a pan or a zoom in in the middle of what is owed drops it, and nothing drifts under the hand afterwards (Stage 1669)") {
	const lab::ViewRoom room{ ROOM_X, ROOM_Y, ROOM_W, ROOM_H };
	Person p("data/benches/demo.json");
	p.ui->zoom(960.0f, 700.0f, 2.0f / p.ui->view().scale); // 2x: within the pull's reach of the grid's farthest
	p.pause(0.5);
	p.ui->pan(1e5f, 0.0f); // the room's left edge, off the grid
	p.pause(0.2);
	for (const bool pan : { true, false }) {
		const lab::View notched = p.ui->view();
		p.ui->zoom(960.0f, 700.0f, 0.9f); // a notch out: a pull owed
		const lab::View asked = p.ui->view();
		CHECK(asked.scale < notched.scale);
		for (int f = 0; f < 4; ++f) {
			p.frame();
		}
		const lab::View mid = p.ui->view();
		CHECK(mid.scale == asked.scale); // (the scale answers the wheel at once)
		CHECK((mid.x != asked.x || mid.y != asked.y)); // (the pull is on its way)
		if (pan) {
			p.ui->pan(7.0f, 0.0f);
		} else {
			p.ui->zoom(500.0f, 700.0f, 1.25f);
		}
		const lab::View hand = p.ui->view();
		CHECK(hand != mid);
		p.pause(0.5);
		const lab::View later = p.ui->view();
		CHECK(later.x == hand.x); // nothing but the hand's
		CHECK(later.y == hand.y);
		CHECK(later.scale == hand.scale);
		(void)room;
	}
}

TEST_CASE("fit: the first notch in from the whole room keeps the point under the pointer within a pixel (Stage 1669)") {
	const lab::ViewRoom room{ ROOM_X, ROOM_Y, ROOM_W, ROOM_H };
	for (const float at : { 300.0f, 1270.0f, 1700.0f }) {
		Person p("data/benches/demo.json");
		p.ui->whole_view();
		p.pause(0.5);
		const lab::View before = p.ui->view();
		const float lx = lab::layout_x(before, room, at), ly = lab::layout_y(before, room, 700.0f);
		p.ui->zoom(at, 700.0f, 1.25f);
		p.pause(0.5);
		const lab::View after = p.ui->view();
		CHECK(after.scale > before.scale);
		CHECK(std::fabs(lab::screen_x(after, room, lx) - at) <= 1.0f);
		CHECK(std::fabs(lab::screen_y(after, room, ly) - 700.0f) <= 1.0f);
	}
}

TEST_CASE("fit: from the whole room one notch in rests no wider than the grid, and the opening view of a wide bench is no wider (Stage 1669)") {
	for (const char *bench : { "data/benches/demo.json", "data/benches/density_column.json", "data/benches/torricelli.json" }) {
		CAPTURE(bench);
		Person p(bench);
		const lab::LabView &lv = p.ui->lab().view();
		const float square = std::min(1120.0f / static_cast<float>(lv.cols), 600.0f / static_cast<float>(lv.rows));
		const float least = std::min(ROOM_W / (static_cast<float>(lv.cols) * square), ROOM_H / std::min(static_cast<float>(lv.rows) * square + BENCH_FRONT, ROOM_Y + ROOM_H - BENCH_Y));
		CHECK(p.ui->view().scale >= least - 0.001f); // (the opening view)
		p.ui->whole_view();
		p.pause(0.5);
		p.ui->zoom(960.0f, 700.0f, 1.25f);
		p.pause(0.5);
		CHECK(p.ui->view().scale >= least - 0.001f);
	}
}

// The play of the GPU read (data/plays/view_moves.json, made as the host plays it: Play::next, then Ui::frame at 120 Hz, the
// screen's clock the frames'): the free lab opens at the grid's floor, the fit pressed by the play brings the view to the
// fit of the two vessels placed, and at its rest it is there (Stage 1669: the picture of main and the tip's differed in
// where the fit stood, 4.0x on main and 2.0x on the tip's, the glide never paid by the frames of a lab on its own thread).
TEST_CASE("fit: a play's press on fit rests at the fit of what is placed, the lab on its own thread as the Godot host has it, and not (Stage 1669)") {
	for (const bool threaded : { false, true }) {
	CAPTURE(threaded);
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_threaded(threaded);
	ui->set_unwaited(threaded); // (as the Godot host has them: Stage 586)
	MESSAGE("paused at opening: " << ui->paused());
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/view_moves.json"), play, why), why);
	double clock_ms = 0.0;
	ui->set_clock([&clock_ms] { return clock_ms; });
	constexpr double FRAME_S = 1.0 / 120.0;
	ui->frame(FRAME_S); // (the opening view is made by the first frame shown)
	const lab::View opening = ui->view();
	MESSAGE("opening view " << opening.scale << "x");
	float last = opening.scale;
	int pressed = -1;
	std::string trace;
	for (int i = 0; i < 4000 && play.next(*ui, FRAME_S); ++i) {
		clock_ms += 1000.0 * FRAME_S;
		ui->frame(FRAME_S);
		const float now = ui->view().scale;
		if (pressed < 0 && now != last) {
			pressed = i;
		}
		if (pressed >= 0 && i - pressed <= 260 && (i - pressed) % 10 == 0) {
			trace += " " + std::to_string(i - pressed) + ":" + std::to_string(now);
		}
		if (pressed >= 0 && i - pressed == 260) {
			MESSAGE("scale each 10 frames from the first change (at frame " << pressed << "):" << trace);
			CHECK(now >= 3.9f); // (the two vessels' fit, FIT_MOST 4.0x: as main's)
			CHECK(now <= lab::FIT_MOST + 0.001f);
			break;
		}
		last = now;
	}
	CHECK(pressed >= 0);
	}
}

// (Stage 1669, review) a wheel out while "fit" is still gliding is the wheel's: the glide's own scale and place are dropped, so the
// view rests where the wheel left it and does not go on to the fit's, past or short of it.
TEST_CASE("fit: a zoom out while the view glides to the fit takes the glide's remainder with it (Stage 1669)") {
	Person p("data/benches/demo.json");
	p.ui->zoom(960.0f, 600.0f, 8.0f);
	p.pause(0.5);
	float fx = 0, fy = 0;
	REQUIRE(p.ui->locate("view:fit", fx, fy));
	p.x = fx;
	p.y = fy;
	p.pause(0.3);
	p.down = true;
	p.frame();
	p.down = false;
	p.pause(0.1); // (a part of the way)
	p.ui->zoom(960.0f, 600.0f, 0.8f);
	p.frame();
	const lab::View at = p.ui->view();
	p.pause(0.6);
	const lab::View rest = p.ui->view();
	CHECK_MESSAGE(std::fabs(rest.scale - at.scale) <= 0.001f * at.scale, "the scale went on from " << at.scale << " to " << rest.scale);
	CHECK_MESSAGE(std::fabs(rest.x - at.x) * at.scale <= 1.0f, "the place went on by " << (rest.x - at.x) * at.scale << " px");
	CHECK_MESSAGE(std::fabs(rest.y - at.y) * at.scale <= 1.0f, "the place went on by " << (rest.y - at.y) * at.scale << " px");
}
