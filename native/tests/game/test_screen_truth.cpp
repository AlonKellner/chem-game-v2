// The screen tells the truth (Stage 1047, Playtest's rounds 3 and 4): a refusal says why, the element tree names each
// control as it is, and a flame's colour is told in words
#include "lab/a11y.hpp"
#include "lab/play.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"
#include "reach.hpp"
#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <set>
#include <string>

namespace {

// each step's own gestures played, the lab waited on, until the tutorial is at step `n` (from 0)
void to_step(pupil::Pupil &p, int n) {
	while (p.ui->tutorial()->view().step < n) {
		const int at = p.ui->tutorial()->view().step;
		const std::vector<lab::TutorialGesture> gs = p.ui->tutorial()->gestures();
		for (const lab::TutorialGesture &g : gs) {
			p.play(g);
		}
		p.watch([&]() { return p.ui->tutorial()->view().step > at; }, 3600.0);
	}
}

std::vector<lab::a11y::Element> tree(pupil::Pupil &p) {
	p.ui->frame(1.0 / 60.0);
	p.ui->draw();
	return p.ui->elements();
}

// (Stage 1028's) a person's hand: the pointer a frame at a time, the menu opened as a person opens it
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

// (Playtest dem8: the monitor's quantity, a volume's button named "purity", purity's own beside it)
TEST_CASE("screen truth: an alarm's quantity editor names each measure's button its own, a volume's \"volume\" (Stage 1047)") {
	pupil::Pupil p("data/benches/lab.json", "data/tutorials/demo.json");
	to_step(p, 23); // ("Watch the flask's water": a material, then water, then its measure)
	p.play({ .what = "edit:kind:material" });
	p.play({ .what = "edit:material:water" });
	std::set<std::string> labels;
	std::string volume;
	int measures = 0;
	for (const lab::a11y::Element &e : tree(p)) {
		if (e.name.rfind("edit:measure:", 0) == 0) {
			++measures;
			CHECK_MESSAGE(labels.insert(e.label).second, e.name << " named \"" << e.label << "\" as another is");
			volume = e.name == "edit:measure:ml" ? e.label : volume;
		}
	}
	CHECK(measures >= 4);
	CHECK(volume == "volume");
}

// (Playtest dem6, r-demo: "Not now" eight times at a square the monitor stood on)
TEST_CASE("screen truth: a step that asks a part set on a free square, given a taken one, says what stands there (Stage 1047)") {
	pupil::Pupil p("data/benches/lab.json", "data/tutorials/demo.json");
	to_step(p, 27); // ("An alarm": from the parts' tab onto a free square)
	std::string why, on;
	for (const lab::ItemView &v : p.ui->lab().view().items) {
		on = on.empty() && v.place == "bench" && v.col >= 0 ? v.id : on;
	}
	REQUIRE(!on.empty());
	(void)p.lab::Pupil::drag("drawer:alarm", "item:" + on, why); // (played; the screen refuses it)
	p.ui->frame(1.0 / 60.0);
	CHECK_MESSAGE(p.ui->message().find("\"" + on + "\" stands there") != std::string::npos, p.ui->message());
	CHECK(p.ui->message().find("free square") != std::string::npos);
}

// (Playtest p-metals, p-earths: a report's text read as the record buttons' names, "B is", "grow less soluble")
TEST_CASE("screen truth: under a report, no record button is in the element tree (Stage 1047)") {
	pupil::Pupil p("data/benches/oil_and_water.json", "data/tutorials/oil_and_water.json");
	pupil::follow_through(p, 600);
	std::string why;
	(void)p.lab::Pupil::click("item:blue", why);
	float rx = 0.0f, ry = 0.0f;
	p.at("report:0:0", rx, ry); // (the details open on it, as a person opens them)
	int records = 0, reports = 0;
	for (const lab::a11y::Element &e : tree(p)) {
		records += e.name.rfind("record:", 0) == 0 ? 1 : 0;
		reports += e.name.rfind("report:", 0) == 0 ? 1 : 0;
	}
	REQUIRE(reports > 0);
	CHECK(records == 0);
}

// (Playtest: a flame test can't be done by who reads the screen) sodium's flame named yellow or orange in words
TEST_CASE("screen truth: a burner's flame coloured by sodium is told in the element tree, yellow or orange (Stage 1047)") {
	pupil::Pupil p("data/benches/flames.json", "data/tutorials/flames.json");
	to_step(p, 4); // (sodium in the flame)
	(void)reach::to_dip_peak(*p.ui); // (Stage 1575: its salt comes into the flame as its loop dries and heats; told when it is in)
	std::string said;
	for (const lab::a11y::Element &e : tree(p)) {
		said = e.name == "item:burner" ? e.value : said;
	}
	MESSAGE(said);
	const size_t at = said.find("its flame coloured ");
	REQUIRE(at != std::string::npos);
	const std::string colour = said.substr(at + 19);
	CHECK_MESSAGE((colour.find("yellow") != std::string::npos || colour.find("orange") != std::string::npos), colour);
}

// (the inbox, request 909: a placement gesture is tested at a person's pace) standard_addition's step 1 asks the
// spectrophotometer set on a free square: carried to a square something stands on and let go there, refused with what
// stands there named; carried again to a free one, it is set down and the step passes
TEST_CASE("screen truth: standard_addition's step 1 at a person's pace: the spectrophotometer set on a taken square is refused with what stands there, then set on a free one (Stage 1047)") {
	Hand hand("standard_addition");
	REQUIRE(hand.ui->tutorial() != nullptr);
	REQUIRE(hand.ui->tutorial()->view().step == 0);
	std::string on;
	float ox = 0.0f, oy = 0.0f;
	for (const lab::ItemView &v : hand.ui->lab().view().items) {
		if (on.empty() && v.place == "bench" && v.kind == "vessel" && hand.seen("item:" + v.id, ox, oy)) {
			on = v.id;
		}
	}
	REQUIRE_MESSAGE(!on.empty(), "a vessel on the bench, in sight");
	hand.play(R"({"to": "item:spec", "button": "click"}, {"to": [960, 300], "frames": 30})"); // (taken up from Storage)
	hand.glide(ox, oy, 0.8, 14.0f);
	hand.pause(0.3);
	hand.click();
	hand.pause(0.3);
	CHECK_MESSAGE(hand.ui->message().find("\"" + on + "\" stands there") != std::string::npos, hand.ui->message());
	CHECK(hand.ui->message().find("free square") != std::string::npos);
	CHECK(hand.ui->tutorial()->view().step == 0);
	// again, onto the square the step names (free)
	if (hand.item("spec") == nullptr || hand.item("spec")->place != "bench") { // (back in Storage, refused)
		hand.play(R"({"to": "item:spec", "button": "click"}, {"to": [960, 300], "frames": 30})");
	}
	float fx = 0.0f, fy = 0.0f;
	REQUIRE(hand.seen("square:17,28", fx, fy));
	hand.glide(fx, fy, 0.8, 14.0f);
	hand.pause(0.3);
	hand.click();
	hand.pause(0.5);
	REQUIRE(hand.item("spec") != nullptr);
	CHECK(hand.item("spec")->place == "bench");
	CHECK_MESSAGE(hand.ui->tutorial()->view().step >= 1, "at step " << hand.ui->tutorial()->view().step << "; said: " << hand.ui->message());
}
