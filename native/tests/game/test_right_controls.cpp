// Stage 1028: the right button on an item brings up its controls (Playtest, 2026-12-23: "Right-click the spectrophotometer
// and drag its wavelength to 460 nm" and "Right-click the CO2 syringe, then click lock plunger": three of three players
// stopped for good there, the controls in the details panel, shut since Stage 679, nothing pointing at them). Played at a
// person's pace: the pointer goes where a person's hand goes, a frame at a time, and finds the control only where the
// screen shows it (never brought into sight by a test's helper).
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
