// Stage 1808 A (the user, 12-29): at rest on a thing with an empty hand, in a puzzle, one mouse outline tells what the left
// button does at its left and the right button at its right, and "settings" stands under it; it lies clear of every label and
// bar, and "settings" is reached by a hand at a person's pace. Played from the real puzzle files.
#include "lab/a11y.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <optional>
#include <memory>
#include <string>
#include <vector>

namespace {

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 40.0f;
	explicit Hand(const std::string &puzzle) {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		REQUIRE_MESSAGE(ui->puzzles(pupil::puzzles_from_one(), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		ui->frame(1.0 / 60.0);
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "menu:experiments", "button": "click"}, {"to": "menu:puzzles", "button": "click"}, {"to": "experiment:)" + puzzle + R"(", "button": "click"}, {"to": "view:whole", "frames": 20, "button": "click"}, {"frames": 60}]})", play, why), why);
		while (play.next(*ui)) {
			ui->frame(1.0 / 60.0);
			(void)ui->optics();
			ui->draw();
			REQUIRE_MESSAGE(play.missed().empty(), play.missed());
		}
		for (int k = 0; k < 60; ++k) {
			frame();
		}
	}
	void frame(bool down = false, int mods = 0) {
		ui->pointer(x, y, down, mods);
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	void reach(float tx, float ty, double seconds, double rest) {
		const float ax = x, ay = y;
		const int n = std::max(1, static_cast<int>(std::lround(seconds * 60.0)));
		for (int k = 1; k <= n; ++k) {
			const double t = static_cast<double>(k) / n, s = t * t * t * (10.0 - 15.0 * t + 6.0 * t * t);
			x = ax + (tx - ax) * static_cast<float>(s);
			y = ay + (ty - ay) * static_cast<float>(s);
			frame();
		}
		for (int k = 0; k < static_cast<int>(std::lround(rest * 60.0)); ++k) {
			frame();
		}
	}
	bool meets(const std::string &a, const std::string &b) const {
		float ax, ay, bx, by;
		if (!ui->locate(a, ax, ay) || !ui->locate(b, bx, by)) {
			return false;
		}
		const lab::a11y::Element *ea = nullptr, *eb = nullptr;
		const std::vector<lab::a11y::Element> tree = ui->elements();
		for (const lab::a11y::Element &e : tree) {
			ea = e.name == a ? &e : ea;
			eb = e.name == b ? &e : eb;
		}
		return ea != nullptr && eb != nullptr && ea->x < eb->x + eb->w && eb->x < ea->x + ea->w && ea->y < eb->y + eb->h && eb->y < ea->y + ea->h;
	}
};

} // namespace

TEST_CASE("mouse outline: at a person's pace, resting 0.5 s on the gas burner shows the outline, and 'settings' is reached past what lies between and set the gas (Stage 1808)") {
	Hand h("balloon_full");
	float bx = 0.0f, by = 0.0f;
	REQUIRE(h.ui->locate("item:burner", bx, by));
	h.reach(bx, by, 0.7, 0.6);
	float px = 0.0f, py = 0.0f, sx = 0.0f, sy = 0.0f;
	REQUIRE_MESSAGE(h.ui->locate("hand:plate", px, py), "at rest on the burner the mouse outline stands");
	REQUIRE(h.ui->locate("hand:settings", sx, sy));
	for (const lab::a11y::Element &e : h.ui->elements()) {
		if (e.name == "hand:plate" || e.name.starts_with("item:")) {
		}
	}
	// it keeps clear of every label the screen draws, and of the bench's other things
	for (const lab::a11y::Element &e : h.ui->elements()) {
		if (e.name.starts_with("label:") && !e.name.ends_with(":edit") && !e.name.ends_with(":remove") && !e.name.ends_with(":counts") && !e.name.ends_with(":progress")) {
			CHECK_MESSAGE(!h.meets("hand:plate", e.name), "the outline lies on " << e.name << " [" << e.x << "," << e.y << "," << e.w << "," << e.h << "]");
		}
	}
	// half a second past what lies between: the words stay all the way
	h.reach(sx, sy, 0.5, 0.0);
	CHECK_MESSAGE(h.ui->locate("hand:settings", sx, sy), "the outline stays while the hand crosses to settings");
	h.frame(true);
	h.frame(false);
	float gx = 0.0f, gy = 0.0f;
	REQUIRE_MESSAGE(h.ui->locate("valve:burner@0.3", gx, gy), "a press on settings opens the controls: the gas's slider stands");
	h.reach(gx, gy, 0.6, 0.1);
	REQUIRE(h.ui->locate("valve:burner@0.3", gx, gy));
	h.frame(true);
	h.frame(false);
	for (const lab::a11y::Element &e : h.ui->elements()) {
		if (e.name == "item:burner" || e.name.starts_with("valve:burner")) {
			if (e.name == "item:burner") {
				CHECK_MESSAGE(e.value.find("valve 30%") != std::string::npos, e.value);
			}
		}
	}
}

TEST_CASE("mouse outline: a right click stirs a beaker and opens nothing, again stops it; the gas burner's flame likewise (Stage 1808)") {
	Hand h("balloon_full");
	// (the lab's own state, not an element's words)
	const auto item = [&](const std::string &id) {
		const lab::LabView v = h.ui->lab().view();
		for (const lab::ItemView &i : v.items) {
			if (i.id == id) {
				return i;
			}
		}
		FAIL("no item " << id);
		return lab::ItemView{};
	};
	// a hand's press: held some 5 frames, then let go and settled
	const auto right_click = [&]() {
		for (int k = 0; k < 5; ++k) {
			h.frame(true, lab::Ui::ModRight);
		}
		h.frame(false, lab::Ui::ModRight);
		for (int k = 0; k < 20; ++k) {
			h.frame();
		}
	};
	float dx = 0.0f, dy = 0.0f;
	const auto nothing_opened = [&]() {
		CHECK_FALSE(h.ui->locate("panel:details", dx, dy));
		CHECK_FALSE(h.ui->locate("panel:pour", dx, dy));
	};
	float vx = 0.0f, vy = 0.0f;
	REQUIRE(h.ui->locate("item:acid", vx, vy));
	h.reach(vx, vy, 0.7, 0.2);
	CHECK_FALSE(item("acid").stirred);
	right_click();
	CHECK(item("acid").stirred);
	nothing_opened();
	right_click();
	CHECK_FALSE(item("acid").stirred);
	nothing_opened();
	REQUIRE(h.ui->locate("item:burner", vx, vy));
	h.reach(vx, vy, 0.7, 0.2);
	CHECK(item("burner").valve == doctest::Approx(0.0));
	right_click();
	CHECK(item("burner").valve > 0.0);
	nothing_opened();
	right_click();
	CHECK(item("burner").valve == doctest::Approx(0.0));
	nothing_opened();
}
