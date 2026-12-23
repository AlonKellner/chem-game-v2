// Stage 1028: the right button on an item brings up its controls (Playtest, 2026-12-23: "Right-click the spectrophotometer
// and drag its wavelength to 460 nm" and "Right-click the CO2 syringe, then click lock plunger": three of three players
// stopped for good there, the controls in the details panel, shut since Stage 679, nothing pointing at them). Played at a
// person's pace: the pointer goes where a person's hand goes, a frame at a time, and finds the control only where the
// screen shows it (never brought into sight by a test's helper).
#include "lab/a11y.hpp"
#include "lab/play.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <algorithm>
#include <cmath>
#include <vector>
#include <memory>
#include <optional>
#include <string>

namespace {

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 140.0f;
	bool held = false;
	// the game's first bench, the experiment chosen from the menu as a person opens it, its tutorial running, strict
	explicit Hand(const std::string &experiment) {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		play(R"({"to": "menu:experiments", "button": "click"}, {"to": "experiment:)" + experiment + R"(", "button": "click"}, {"to": [960, 140], "frames": 120})");
	}
	// what a test does before the steps it is about: a play's own gestures
	void play(const std::string &steps) {
		lab::Play p;
		std::string why;
		REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [)" + steps + "]}", p, why), why);
		while (p.next(*ui)) {
			ui->frame(1.0 / 60.0);
			ui->draw();
			REQUIRE_MESSAGE(p.missed().empty(), p.missed());
		}
	}
	void frame(int mods = 0) {
		ui->pointer(x, y, held, mods);
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	// to (tx, ty) in `seconds`, eased as a reach is (minimum jerk), past it by `over` px and back
	void glide(float tx, float ty, double seconds, float over = 0.0f) {
		const float ax = x, ay = y, dx = tx - ax, dy = ty - ay, len = std::max(1e-3f, std::hypot(dx, dy));
		const int n = std::max(1, static_cast<int>(std::lround(seconds * 60.0)));
		const int out = over > 0.0f ? static_cast<int>(0.8 * n) : n;
		const auto jerk = [](double t) { return static_cast<float>(t * t * t * (10.0 - 15.0 * t + 6.0 * t * t)); };
		for (int k = 1; k <= n; ++k) {
			if (k <= out) {
				const float s = jerk(static_cast<double>(k) / out);
				x = ax + (dx + dx / len * over) * s;
				y = ay + (dy + dy / len * over) * s;
			} else {
				const float s = jerk(static_cast<double>(k - out) / (n - out));
				x = tx + dx / len * over * (1.0f - s);
				y = ty + dy / len * over * (1.0f - s);
			}
			frame();
		}
	}
	void pause(double seconds) {
		for (int k = 0; k < static_cast<int>(std::lround(seconds * 60.0)); ++k) {
			frame();
		}
	}
	void click(int mods = 0) {
		ui->pointer(x, y, true, mods);
		ui->frame(1.0 / 60.0);
		ui->pointer(x, y, false, mods);
		frame();
	}
	// where the screen shows it now: on the screen, nothing opened or moved to find it
	bool seen(const std::string &what, float &px, float &py) const {
		return ui->locate(what, px, py) && px >= 0.0f && px < 1920.0f && py >= 0.0f && py < 1080.0f;
	}
	const lab::ItemView *item(const std::string &id) const {
		static lab::LabView v;
		v = ui->lab().view();
		for (const lab::ItemView &i : v.items) {
			if (i.id == id) {
				return &i;
			}
		}
		return nullptr;
	}
};

} // namespace

TEST_CASE("right controls: standard_addition's step 2 as a person does it: the spectrophotometer right-clicked, its wavelength slider is on the screen, dragged along to 460 nm a little a frame, and the step is passed (Stage 1028)") {
	Hand hand("standard_addition");
	REQUIRE(hand.ui->tutorial() != nullptr);
	// step 1, as its own gestures do it: the spectrophotometer from Storage onto its square
	hand.play(R"({"to": "item:spec", "button": "click"}, {"to": "square:17,28", "button": "click"}, {"to": [960, 140], "frames": 60})");
	REQUIRE(hand.ui->tutorial()->view().step == 1);
	float sx = 0.0f, sy = 0.0f;
	REQUIRE_MESSAGE(hand.seen("item:spec", sx, sy), "the spectrophotometer on the bench, in sight");
	hand.glide(sx, sy, 0.7, 16.0f);
	hand.pause(0.3);
	hand.click(lab::Ui::ModRight);
	hand.pause(0.5);
	const lab::ItemView *spec = hand.item("spec");
	REQUIRE(spec != nullptr);
	const double from = spec->nm;
	float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f;
	REQUIRE_MESSAGE(hand.seen("nm:spec@" + std::to_string(from), ax, ay), "its wavelength's slider on the screen after the right-click");
	REQUIRE(hand.seen("nm:spec@460", bx, by));
	hand.glide(ax, ay, 0.6, 12.0f);
	hand.pause(0.2);
	hand.held = true;
	hand.frame();
	std::vector<double> nm;
	for (int k = 1; k <= 45; ++k) { // (along the slider, three quarters of a second)
		hand.x = ax + (bx - ax) * static_cast<float>(k) / 45.0f;
		hand.y = ay + (by - ay) * static_cast<float>(k) / 45.0f;
		hand.frame();
		nm.push_back(hand.item("spec")->nm);
	}
	hand.held = false;
	hand.frame();
	hand.pause(0.5);
	for (size_t k = 1; k < nm.size(); ++k) { // toward 460 a frame at a time, never back
		CHECK_MESSAGE((nm[k] - nm[k - 1]) * (460.0 - from) >= -1e-9, "frame " << k << ": " << nm[k - 1] << " to " << nm[k] << " nm");
	}
	CHECK(hand.item("spec")->nm == doctest::Approx(460.0).epsilon(0.002));
	CHECK_MESSAGE(hand.ui->tutorial()->view().step >= 2, "the step passed: at step " << hand.ui->tutorial()->view().step);
}

// (Playtest, 2026-12-23: a chosen answer of a report read the same in the element tree as one not chosen; players were
// told "Nothing on the screen changed", clicked again and undid it) chosen, an answer reads [on], as every toggle on does
// (Playtest, 2026-12-23: henry step 3, "Right-click the CO2 syringe, then click lock plunger in the column on the right":
// three of three players stopped there) the lock found where the screen shows it after the right-click, and clicked
TEST_CASE("right controls: henry's step 3 as a person does it: the CO2 syringe right-clicked, its lock is on the screen and clicked, and the step is passed (Stage 1028)") {
	Hand hand("henry");
	REQUIRE(hand.ui->tutorial() != nullptr);
	hand.play(R"({"to": "predict:0", "button": "click"}, {"type": "200"}, {"to": "predict:make", "button": "click"}, {"to": [960, 140], "frames": 30})");
	for (int k = 0; k < 7200 && hand.ui->tutorial()->view().step < 2; ++k) { // (step 2: its plunger let rest, up to an hour)
		hand.ui->pointer(hand.x, hand.y, false);
		hand.ui->frame(0.5);
	}
	hand.pause(0.2);
	REQUIRE(hand.ui->tutorial()->view().step == 2);
	float sx = 0.0f, sy = 0.0f, lx = 0.0f, ly = 0.0f;
	REQUIRE_MESSAGE(hand.seen("item:co2", sx, sy), "the CO2 syringe in sight");
	hand.glide(sx, sy, 0.7, 16.0f);
	hand.pause(0.3);
	hand.click(lab::Ui::ModRight);
	hand.pause(0.5);
	REQUIRE_MESSAGE(hand.seen("lock:co2", lx, ly), "its lock on the screen after the right-click");
	hand.glide(lx, ly, 0.6, 12.0f);
	hand.pause(0.2);
	hand.click();
	hand.pause(0.5);
	CHECK_MESSAGE(hand.ui->tutorial()->view().step >= 3, "the step passed: at step " << hand.ui->tutorial()->view().step << "; said: " << hand.ui->message());
}
TEST_CASE("right controls: a report's answer chosen reads on in the element tree, and the others of its question not; chosen again, off (Stage 1028)") {
	pupil::Pupil p("data/benches/oil_and_water.json", "data/tutorials/oil_and_water.json");
	pupil::follow_through(p, 600);
	const auto on = [&](const std::string &name) {
		for (const lab::a11y::Element &e : p.ui->elements()) {
			if (e.name == name) {
				return (e.state & lab::a11y::On) != 0u ? 1 : 0;
			}
		}
		return -1; // (not in the tree)
	};
	p.click("report:0:0");
	p.ui->frame(1.0 / 60.0);
	p.ui->draw();
	CHECK(on("report:0:0") == 1);
	CHECK(on("report:0:1") == 0);
	p.click("report:0:0");
	p.ui->frame(1.0 / 60.0);
	p.ui->draw();
	CHECK(on("report:0:0") == 0);
}

// (Playtest, 2026-12-23: "putting a burner under a vessel works only by clicking the burner onto the vessel, and no refusal
// says so") every refusal about a vessel and a burner says how a vessel is heated
TEST_CASE("right controls: an empty flask clicked onto a gas burner is refused with how to heat it: the burner clicked onto the vessel (Stage 1028)") {
	pupil::Pupil p("data/benches/manometer.json", "data/tutorials/manometer.json", false); // (an empty flask, a gas burner)
	const std::string how = "pick up the burner and click it onto the vessel";
	// (the bench's flask stands over its burner: taken off it first, the lab's own command, not the gesture tested)
	std::string why;
	REQUIRE_MESSAGE(p.ui->lab().command(R"({"do":"unheat","burner":"burner"})", why), why);
	for (int k = 0; k < 30; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	float fx = 0.0f, fy = 0.0f, bx = 0.0f, by = 0.0f;
	REQUIRE(p.item("burner").under < 0);
	// then as the players did: a click picks it up, a click on the burner puts it there
	p.at("item:flask", fx, fy);
	p.at("item:burner", bx, by);
	p.ui->pointer(fx, fy, true);
	p.ui->pointer(fx, fy, false);
	for (int k = 1; k <= 20; ++k) {
		p.ui->pointer(fx + (bx - fx) * static_cast<float>(k) / 20.0f, fy + (by - fy) * static_cast<float>(k) / 20.0f, false);
		p.ui->frame(1.0 / 60.0);
	}
	p.ui->pointer(bx, by, true);
	p.ui->pointer(bx, by, false);
	p.ui->frame(1.0 / 60.0);
	CHECK_MESSAGE(p.ui->message().find(how) != std::string::npos, "said: " << p.ui->message() << "; the flask " << p.item("flask").place << " at " << p.item("flask").col << "," << p.item("flask").row << " on " << p.item("flask").on << "; the burner under " << p.item("burner").under << " at " << p.item("burner").col << "," << p.item("burner").row << "; the press there means '" << p.ui->name_at(bx, by, "item:flask") << "'; flask " << fx << "," << fy << " burner " << bx << "," << by);
}
