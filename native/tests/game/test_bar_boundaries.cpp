// The layers bar's boundaries (Stage 1658, GAME_SPEC §13.26; the user's play, 2026-12-27, item 5d: "layers bar with clear
// boundaries even between same-colour layers"): a 1 px line of contrasting ink between every two layers of a hovered
// vessel's bar, and the layer the pointer is on outlined, read off the draw list at a person's pace.
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

struct Person {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 140.0f;
	explicit Person(const std::string &experiment) {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "menu:experiments", "button": "click"}, {"to": "experiment:)" + experiment + R"(", "button": "click"}, {"to": [960, 140], "frames": 120}]})", play, why), why);
		while (play.next(*ui)) {
			ui->frame(1.0 / 60.0);
			ui->draw();
			REQUIRE_MESSAGE(play.missed().empty(), play.missed());
		}
	}
	void frame() {
		ui->pointer(x, y, false);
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
};

double luma(uint32_t c) {
	return (0.299 * (c >> 24) + 0.587 * ((c >> 16) & 0xff) + 0.114 * ((c >> 8) & 0xff)) / 255.0;
}

// the bar's boundary lines (1 px tall, the bar's inner width) and the layer outlines (2 px wide, 24 wide), as drawn now
struct Marks {
	std::vector<lab::DrawCommand> lines, outlines;
	std::vector<lab::DrawCommand> fills; // (the bar's liquid bands: its inner width)
};

// (Stage 1665) a bar has two columns, 36 px apart (28 and a gap of 8): side 0 the mL column (the left), side 1 the layers'
Marks marks_of(lab::Ui &ui, int side = 0) {
	Marks m;
	const lab::DrawList &d = ui.draw();
	float x0 = 1.0e9f; // the left column's inner rectangles' left
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && (std::fabs(c.h - 1.0f) < 0.01f || c.h > 1.5f)) {
			x0 = std::min(x0, c.x);
		}
	}
	const float want = x0 + 36.0f * static_cast<float>(side);
	for (const lab::DrawCommand &c : d.commands) {
		if (side >= 0 && ((c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && std::fabs(c.x - want) > 0.01f) || (c.type == lab::DrawCommand::Outline && std::fabs(c.w - 24.0f) < 0.01f && std::fabs(c.x - want - 1.0f) > 0.01f))) {
			continue;
		}
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && std::fabs(c.h - 1.0f) < 0.01f) {
			// (the bar's own level line is edged by a 3 px rect of the bar's width + 2 about it: not a boundary)
			const bool level = std::any_of(d.commands.begin(), d.commands.end(), [&](const lab::DrawCommand &e) { return e.type == lab::DrawCommand::Rect && std::fabs(e.w - 28.0f) < 0.01f && std::fabs(e.h - 3.0f) < 0.01f && std::fabs(e.y + 1.5f - (c.y + 0.5f)) < 0.01f; });
			if (!level) {
				m.lines.push_back(c);
			}
		} else if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && c.h > 1.5f) {
			m.fills.push_back(c);
		} else if (c.type == lab::DrawCommand::Outline && std::fabs(c.w - 24.0f) < 0.01f) {
			m.outlines.push_back(c);
		}
	}
	return m;
}

} // namespace

TEST_CASE("bar boundaries: at a person's pace, a hovered vessel's bar has a contrasting line between every two layers, and the layer the pointer is on outlined (Stage 1658)") {
	Person p("layers");
	float vx = 0.0f, vy = 0.0f;
	REQUIRE_MESSAGE(p.ui->locate("item:beaker", vx, vy), "the beaker on the layers bench");
	const lab::LabView v = p.ui->lab().view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "beaker"; });
	REQUIRE(it != v.items.end());
	const size_t layers = it->layers.size();
	REQUIRE(layers >= 2);
	p.reach(vx, vy, 0.7, 0.8);
	const Marks at_rest = marks_of(*p.ui);
	CHECK_MESSAGE(at_rest.lines.size() == layers - 1, "a line between every two of its ", layers, " layers: ", at_rest.lines.size());
	// each line is told from the band it divides: its ink differs from the fill beside it by luma
	for (const lab::DrawCommand &l : at_rest.lines) {
		bool beside = false;
		for (const lab::DrawCommand &f : at_rest.fills) {
			if (std::fabs(f.y + f.h - l.y - 0.5f) < 1.5f || std::fabs(f.y - l.y - 0.5f) < 1.5f) {
				beside = true;
				CHECK_MESSAGE(std::fabs(luma(l.color) - luma(f.color)) > 0.3, "the line's ink contrasts with the layer it divides");
			}
		}
		CHECK(beside);
	}
	// the pointer on the bar's top layer, then its bottom: one layer outlined each time, and it moves
	float tx = 0.0f, ty = 0.0f, bx = 0.0f, by = 0.0f;
	REQUIRE_MESSAGE(p.ui->locate("card-layer:beaker@0", tx, ty), "the card's top layer");
	REQUIRE_MESSAGE(p.ui->locate("card-layer:beaker@" + std::to_string(layers - 1), bx, by), "the card's bottom layer");
	p.reach(tx, ty, 0.8, 0.6);
	const Marks top = marks_of(*p.ui);
	REQUIRE_MESSAGE(top.outlines.size() == 1, "the layer under the pointer outlined: ", top.outlines.size());
	p.reach(bx, by, 1.0, 0.6);
	const Marks bottom = marks_of(*p.ui);
	REQUIRE_MESSAGE(bottom.outlines.size() == 1, "the bottom layer outlined: ", bottom.outlines.size());
	CHECK_MESSAGE(bottom.outlines[0].y > top.outlines[0].y + 4.0f, "the outline went down the bar with the pointer");
}

namespace {

std::unique_ptr<lab::Ui> bench_hovered(const std::string &items) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [)" + items + "]}", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	float x = 960.0f, y = 140.0f, tx = 0.0f, ty = 0.0f;
	REQUIRE(ui->locate("item:v", tx, ty));
	const float ax = x, ay = y;
	for (int k = 1; k <= 150; ++k) {
		const double t = std::min(1.0, k / 42.0), e = t * t * t * (10.0 - 15.0 * t + 6.0 * t * t);
		x = ax + (tx - ax) * static_cast<float>(e);
		y = ay + (ty - ay) * static_cast<float>(e);
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	return ui;
}

} // namespace

TEST_CASE("bar boundaries: at a person's pace, two layers of one colour have their line, and a bed has one under its liquid (Stage 1658)") {
	// two layers of nickel sulfate, 0.064 and 0.066 mol in 80 g of water: the same green to the eye
	std::unique_ptr<lab::Ui> two = bench_hovered(R"({"id": "v", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22], "layers": [
		{"water": {"g": 80.0}, "nickel_sulfate_aq": {"mol": 0.064}}, {"water": {"g": 80.0}, "nickel_sulfate_aq": {"mol": 0.066}}]})");
	const Marks a = marks_of(*two);
	CHECK_MESSAGE(a.lines.size() == 1, "one line between two layers of one colour: ", a.lines.size());
	// a bed: sand under water
	std::unique_ptr<lab::Ui> bed = bench_hovered(R"({"id": "v", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22],
		"contents": {"water": {"g": 80.0}, "quartz": {"g": 60.0, "particles": 10000000}}})");
	const Marks b = marks_of(*bed);
	CHECK_MESSAGE(b.lines.size() == 1, "one line between the bed and the liquid over it: ", b.lines.size());
}

TEST_CASE("bar boundaries: at a person's pace, a pour's target bar has its lines and no layer outlined (Stage 1658)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
	lab::Play play;
	// the bottle of green taken by hand to the layered beaker and turned to pour, the button held there
	REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "menu:experiments", "button": "click"}, {"to": "experiment:layers", "button": "click"},
		{"to": "view:whole", "frames": 20, "button": "click"}, {"to": "item:green", "frames": 20, "button": "click"}, {"to": "item:beaker", "frames": 60}, {"frames": 30}, {"button": "down"}, {"frames": 60}]})", play, why), why);
	while (play.next(*ui)) {
		ui->frame(1.0 / 60.0);
		ui->draw();
		REQUIRE_MESSAGE(play.missed().empty(), play.missed());
	}
	const Marks m = marks_of(*ui, -1); // (both bars, both sides)
	CHECK_MESSAGE(!m.fills.empty(), "a bar is drawn while the green is poured");
	CHECK_MESSAGE(!m.lines.empty(), "the target bar of the layered beaker has its boundary line");
	CHECK_MESSAGE(m.outlines.empty(), "no layer outlined on a pour's bars: ", m.outlines.size());
}

TEST_CASE("bar boundaries: at a person's pace, a bar has a second side with its layers evenly spaced (Stage 1665)") {
	Person p("layers");
	float vx = 0.0f, vy = 0.0f;
	REQUIRE(p.ui->locate("item:beaker", vx, vy));
	const lab::LabView v = p.ui->lab().view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "beaker"; });
	REQUIRE(it != v.items.end());
	const size_t layers = it->layers.size();
	REQUIRE(layers >= 2);
	p.reach(vx, vy, 0.7, 0.8);
	const Marks ml = marks_of(*p.ui, 0), by_layer = marks_of(*p.ui, 1);
	REQUIRE_MESSAGE(by_layer.lines.size() == layers - 1, "the second side has a line between every two layers: ", by_layer.lines.size());
	REQUIRE(by_layer.fills.size() >= layers);
	// its slots are all one height: the lines are evenly spaced, and the foot to the first the same
	std::vector<float> ys;
	for (const lab::DrawCommand &l : by_layer.lines) {
		ys.push_back(l.y);
	}
	std::sort(ys.begin(), ys.end());
	for (size_t k = 1; k < ys.size(); ++k) {
		CHECK_MESSAGE(std::fabs((ys[k] - ys[k - 1]) - by_layer.fills[0].h) < 1.0f, "layers evenly spaced: ", ys[k] - ys[k - 1], " against ", by_layer.fills[0].h);
	}
	// and not the mL side's spacing, unless its layers are as even (the two sides are two scales)
	CHECK(ml.lines.size() == by_layer.lines.size());
	// the pointer on a layer outlines it on both sides
	float tx = 0.0f, ty = 0.0f;
	REQUIRE(p.ui->locate("card-layer:beaker@0", tx, ty));
	p.reach(tx, ty, 0.8, 0.6);
	CHECK_MESSAGE(marks_of(*p.ui, 0).outlines.size() == 1, "outlined on the mL side");
	CHECK_MESSAGE(marks_of(*p.ui, 1).outlines.size() == 1, "outlined on the layers' side");
}
