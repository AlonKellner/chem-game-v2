// The layers bar's boundaries (Stage 1658, GAME_SPEC §13.26; the user's play, 2026-12-27, item 5d: "layers bar with clear
// boundaries even between same-colour layers"): a 1 px line of contrasting ink between every two layers of a hovered
// vessel's bar, and the layer the pointer is on outlined, read off the draw list at a person's pace.
#include <regex>
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/limits.hpp"
#include "lab/name_cards.hpp"
#include "lab/tables.hpp"
#include "lab/play.hpp"
#include "lab/pour_range.hpp"
#include "lab/ui.hpp"
#include "lab/bar_monotone.hpp"

#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <cmath>
#include <functional>
#include <iterator>
#include <map>
#include <set>
#include <memory>
#include <optional>
#include <nlohmann/json.hpp>
#include <random>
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
	// (Stage 1798: the hover bar's columns are 24 px wider each, for a tag: its inner width 50, its outline 48; a pour's stay 26 and 24)
	const bool wide = std::any_of(d.commands.begin(), d.commands.end(), [](const lab::DrawCommand &c) { return (c.type == lab::DrawCommand::Outline && std::fabs(c.w - 48.0f) < 0.01f) || (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 50.0f) < 0.01f); });
	const float iw = wide ? 50.0f : 26.0f, ow = wide ? 48.0f : 24.0f;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - iw) < 0.01f && (std::fabs(c.h - 1.0f) < 0.01f || c.h > 1.5f)) {
			x0 = std::min(x0, c.x);
		}
	}
	const float want = x0 + (iw + 10.0f) * static_cast<float>(side);
	for (const lab::DrawCommand &c : d.commands) {
		if (side >= 0 && ((c.type == lab::DrawCommand::Rect && std::fabs(c.w - iw) < 0.01f && std::fabs(c.x - want) > 0.01f) || (c.type == lab::DrawCommand::Outline && std::fabs(c.w - ow) < 0.01f && std::fabs(c.x - want - 1.0f) > 0.01f))) {
			continue;
		}
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - iw) < 0.01f && std::fabs(c.h - 1.0f) < 0.01f) {
			// (the bar's own level line is edged by a 3 px rect of the bar's width + 2 about it: not a boundary)
			const bool level = std::any_of(d.commands.begin(), d.commands.end(), [&](const lab::DrawCommand &e) { return e.type == lab::DrawCommand::Rect && std::fabs(e.w - (iw + 2.0f)) < 0.01f && std::fabs(e.h - 3.0f) < 0.01f && std::fabs(e.y + 1.5f - (c.y + 0.5f)) < 0.01f; });
			if (!level) {
				m.lines.push_back(c);
			}
		} else if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - iw) < 0.01f && c.h > 1.5f) {
			m.fills.push_back(c);
		} else if (c.type == lab::DrawCommand::Outline && std::fabs(c.w - ow) < 0.01f && !(wide && std::fabs(c.h - 20.0f) < 0.01f)) { // (a tag's box, 20 px tall, is no layer's outline)
			m.outlines.push_back(c);
		}
	}
	return m;
}

} // namespace

// (Stage 1798) the hover bar's layers' column: its middle, right of the wide mL column's middle (was 36 px on the narrow bar)
constexpr float HOVER_LAYERS_DX = 60.0f;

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

std::unique_ptr<lab::Ui> bench_hovered(const std::string &items, bool facts = false) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [)" + items + "]}", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_card_facts(facts);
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
		{"to": "view:whole", "frames": 20, "button": "click"}, {"to": "item:green", "frames": 20, "button": "click"}, {"to": "item:beaker", "frames": 60}, {"frames": 30}, {"button": "down"}, {"frames": 30}]})", play, why), why);
	while (play.next(*ui)) {
		ui->frame(1.0 / 60.0);
		ui->draw();
		REQUIRE_MESSAGE(play.missed().empty(), play.missed());
	}
	const Marks m = marks_of(*ui, -1); // (both bars, both sides)
	// (a pair: some line's x, and another line's x 36 px right of it, one for each column; the heights differ by design: a volume, a slot)
	size_t pairs = 0;
	for (const lab::DrawCommand &a : m.lines) {
		for (const lab::DrawCommand &b : m.lines) {
			if (std::fabs(b.x - a.x - 36.0f) < 0.01f) {
				++pairs;
			}
		}
	}
	CHECK_MESSAGE(pairs >= size_t(1), "a boundary line on each of the target bar's two columns, 36 px apart: ", pairs);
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
	// (the line under the air is the target line's place when the card's bar is at what it holds: edged over, not counted)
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
	CHECK(ml.lines.size() == by_layer.lines.size());
	// the pointer on a layer outlines it on both sides
	float tx = 0.0f, ty = 0.0f;
	REQUIRE(p.ui->locate("card-layer:beaker@0", tx, ty));
	p.reach(tx, ty, 0.8, 0.6);
	CHECK_MESSAGE(marks_of(*p.ui, 0).outlines.size() == 1, "outlined on the mL side");
	CHECK_MESSAGE(marks_of(*p.ui, 1).outlines.size() == 1, "outlined on the layers' side");
}

TEST_CASE("bar boundaries: at a person's pace, the layers' side gives three unequal layers one height each, the mL side their volumes (Stage 1665)") {
	std::unique_ptr<lab::Ui> three = bench_hovered(R"({"id": "v", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22], "layers": [
		{"mercury": {"g": 300.0}}, {"water": {"g": 90.0}}, {"cyclohexane": {"g": 25.0}}]})");
	const lab::LabView v = three->lab().view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "v"; });
	REQUIRE(it != v.items.end());
	REQUIRE_MESSAGE(it->layers.size() == 3, "three layers: ", it->layers.size());
	const Marks ml = marks_of(*three, 0), by_layer = marks_of(*three, 1);
	REQUIRE(by_layer.fills.size() == 3);
	REQUIRE(by_layer.lines.size() == 2); // (the line under the air is the target's)
	// the slots: three layers and the air, each a quarter of the bar
	const float slot = by_layer.fills[0].h;
	for (const lab::DrawCommand &f : by_layer.fills) {
		CHECK_MESSAGE(std::fabs(f.h - slot) < 0.6f, "one height for every layer: ", f.h, " against ", slot);
	}
	std::vector<float> a, b;
	for (const lab::DrawCommand &l : by_layer.lines) {
		a.push_back(l.y);
	}
	for (const lab::DrawCommand &l : ml.lines) {
		b.push_back(l.y);
	}
	std::sort(a.begin(), a.end());
	std::sort(b.begin(), b.end());
	REQUIRE(b.size() == 2);
	CHECK_MESSAGE(std::fabs((a[1] - a[0]) - slot) < 0.6f, "the lines a slot apart");
	CHECK_MESSAGE(std::fabs((b[1] - b[0]) - slot) > 3.0f, "the mL side's lines are at the volumes, not at a slot: ", b[1] - b[0], " against ", slot);
}

TEST_CASE("bar boundaries: at a person's pace, the pointer on the layers' column picks the layer of its slot (Stage 1665)") {
	Person p("layers");
	float vx = 0.0f, vy = 0.0f, bx = 0.0f, foot = 0.0f, top = 0.0f;
	REQUIRE(p.ui->locate("item:beaker", vx, vy));
	p.reach(vx, vy, 0.7, 0.8); // (the card and its bar shown)
	REQUIRE(p.ui->locate("card-bar:beaker@0", bx, foot));
	REQUIRE(p.ui->locate("card-bar:beaker@1", bx, top));
	const float px = foot - top, col = bx + HOVER_LAYERS_DX; // (the layers' column: 60 px right of the wide mL column's middle)
	// the beaker's two layers and the air over them: three slots, the lowest slot the bottom layer's, the next the top layer's
	p.reach(col, foot - px / 6.0f, 0.8, 0.6);
	const Marks low = marks_of(*p.ui, 1);
	REQUIRE_MESSAGE(low.outlines.size() == 1, "the slot's layer outlined on the layers' side: ", low.outlines.size());
	p.reach(col, foot - px / 2.0f, 0.8, 0.6);
	const Marks mid = marks_of(*p.ui, 1);
	REQUIRE_MESSAGE(mid.outlines.size() == 1, "the next slot's layer outlined: ", mid.outlines.size());
	CHECK_MESSAGE(mid.outlines[0].y < low.outlines[0].y - 4.0f, "the outline went up a slot with the pointer");
	// (over the air slot the last layer is kept, as over a vessel top with nothing)
	p.reach(col, foot - px * 5.0f / 6.0f, 0.8, 0.6);
	CHECK_MESSAGE(marks_of(*p.ui, 1).outlines.size() == mid.outlines.size(), "the last layer kept over the air");
}

TEST_CASE("bar boundaries: at a person's pace, no word of a vessel card's bar notes lies over another of its words (Stage 1665)") {
	Person p("layers");
	float vx = 0.0f, vy = 0.0f;
	REQUIRE(p.ui->locate("item:beaker", vx, vy));
	p.reach(vx, vy, 0.7, 0.8);
	const lab::DrawList &d = p.ui->draw();
	// a word's box: from its x, 0.5 of its size wide a character (as the screen lays them out: 13 px at size 15 is the widest)
	struct Box { float x0, x1, y0, y1; std::string s; };
	std::vector<Box> words;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && c.first >= 0 && static_cast<size_t>(c.first) < d.text.size()) {
			const std::string s(d.text.c_str() + c.first);
			if (!s.empty() && c.width < 3.0f) { // (plain or bold, not turned)
				words.push_back({ c.x, c.x + 0.55f * c.h * static_cast<float>(s.size()), c.y - 0.8f * c.h, c.y + 0.2f * c.h, s });
			}
		}
	}
	REQUIRE(words.size() > 4);
	for (size_t i = 0; i < words.size(); ++i) {
		for (size_t j = i + 1; j < words.size(); ++j) {
			const Box &a = words[i], &b = words[j];
			if (a.s == b.s) {
				continue; // (a word drawn twice, edged)
			}
			const bool over = a.x0 < b.x1 - 2.0f && b.x0 < a.x1 - 2.0f && a.y0 < b.y1 - 3.0f && b.y0 < a.y1 - 3.0f;
			CHECK_MESSAGE(!over, "words over each other: '", a.s, "' and '", b.s, "'");
		}
	}
}

namespace {

// (Stage 1665) a vessel's card from a fresh start: no layer told over the vessel above what it holds; then the pointer straight onto the
// layers' column at its lowest slot, and the card tells a layer (one liquid: "its liquid"); then from the mL column, again from a start
struct Told2 {
	bool none_first = false, layers_tell = false, none_again = false, ml_tells = false;
};

Told2 told_from_both_columns(const std::string &contents) {
	Told2 r;
	std::unique_ptr<lab::Ui> ui = bench_hovered(R"({"id": "v", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22], "contents": )" + contents + "}", true); // (Stage 1773: the older card's rows, which this reads; the player's default is the bar alone)
	const Marks ml = marks_of(*ui, 0), by = marks_of(*ui, 1);
	REQUIRE(!ml.fills.empty());
	REQUIRE(!by.fills.empty());
	const auto has = [&](const std::string &word, bool prefix) {
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && c.first >= 0 && static_cast<size_t>(c.first) < d.text.size()) {
				const std::string t(d.text.c_str() + c.first);
				if (prefix ? t.rfind(word, 0) == 0 : t == word) {
					return true;
				}
			}
		}
		return false;
	};
	const auto point = [&](float x, float y) {
		for (int k = 0; k < 90; ++k) {
			ui->pointer(x, y, false);
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
	};
	float vx = 0.0f, vy = 0.0f;
	REQUIRE(ui->locate("item:v", vx, vy));
	// (the card shown with no layer told: up the vessel from its middle; the card says its mass whenever it is shown)
	const auto above = [&]() {
		point(vx + 900.0f, vy + 300.0f); // (away: the card gone)
		for (float up = 20.0f; up <= 200.0f; up += 12.0f) {
			point(vx, vy - up);
			if (has("mass ", true) && !has("its liquid", false)) {
				return vy - up;
			}
		}
		return -1.0f;
	};
	const lab::DrawCommand &f = ml.fills[0], &g = by.fills[0];
	const float first = above();
	r.none_first = first > 0.0f;
	point(g.x + 0.5f * g.w, g.y + 0.5f * g.h);
	r.layers_tell = has("its liquid", false);
	r.none_again = above() > 0.0f;
	point(f.x + 0.5f * f.w, f.y + 0.5f * f.h);
	r.ml_tells = has("its liquid", false);
	return r;
}

} // namespace

TEST_CASE("bar boundaries: at a person's pace, the pointer on the layers' column over a vessel of one liquid tells it, as the mL column does (Stage 1665)") {
	const Told2 t = told_from_both_columns(R"({"water": {"g": 120.0}})");
	CHECK_MESSAGE(t.none_first, "nothing told over the vessel above its liquid");
	CHECK_MESSAGE(t.layers_tell, "the layers' column tells the liquid");
	CHECK_MESSAGE(t.none_again, "nothing told again from a start");
	CHECK_MESSAGE(t.ml_tells, "the mL column tells it too");
}

TEST_CASE("bar boundaries: at a person's pace, the layers' column over a bed tells a layer even where it holds no liquid or all of it in its gaps (Stage 1665)") {
	// a dry powder: a bed and no liquid; and a wet bed: its water in its gaps, none standing over it
	const Told2 dry = told_from_both_columns(R"({"quartz": {"g": 60.0, "particles": 10000000}})");
	CHECK_MESSAGE(dry.none_first, "nothing told over the dry bed's vessel above it");
	CHECK_MESSAGE(dry.layers_tell, "a dry bed's slot tells");
	const Told2 wet = told_from_both_columns(R"({"water": {"g": 12.0}, "quartz": {"g": 100.0, "particles": 10000000}})");
	CHECK_MESSAGE(wet.none_first, "nothing told over the wet bed's vessel above it");
	CHECK_MESSAGE(wet.layers_tell, "a wet bed's slot tells");
}

TEST_CASE("bar boundaries: at a person's pace, the layers' column over a bed under two liquids tells the bottom layer at the bed's slot (Stage 1665)") {
	std::unique_ptr<lab::Ui> ui = bench_hovered(R"({"id": "v", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22], "layers": [
		{"cyclohexane": {"g": 25.0}}, {"water": {"g": 60.0}, "quartz": {"g": 60.0, "particles": 10000000}}]})");
	const lab::LabView v = ui->lab().view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "v"; });
	REQUIRE(it != v.items.end());
	REQUIRE_MESSAGE(it->layers.size() == 2, "two layers: ", it->layers.size());
	const Marks by = marks_of(*ui, 1);
	REQUIRE(!by.fills.empty());
	// the lowest fill of the layers' column is the bed's slot (or the bottom layer's when the bed has none): the card says "layer 2 of 2"
	const lab::DrawCommand *low = &by.fills[0];
	for (const lab::DrawCommand &c : by.fills) {
		if (c.y > low->y) {
			low = &c;
		}
	}
	for (int k = 0; k < 90; ++k) {
		ui->pointer(low->x + 0.5f * low->w, low->y + 0.5f * low->h, false);
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	bool bottom = false;
	const lab::DrawList &d = ui->draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && c.first >= 0 && static_cast<size_t>(c.first) < d.text.size()) {
			bottom = bottom || std::string(d.text.c_str() + c.first).rfind("layer 2 of 2", 0) == 0;
		}
	}
	CHECK_MESSAGE(bottom, "the lowest slot tells layer 2 of 2, the bottom");
}

namespace {

// (Stage 1665, the user via the inbox: "the mL numbers, notes and stubs stand to the LEFT of the mL column on every bar and card, touching the
// mL column at their own heights; nothing in mL touches the layers column") each word of mL (the notes "166 mL", "max 250 mL", the marks'
// numbers) lies wholly left of a mL column, and each note's stub (4 px) ends at that column's left edge, at the word's height
void mL_words_left_of_the_mL_column(lab::Ui &ui, bool cards) {
	const lab::DrawList &d = ui.draw();
	const Marks m = marks_of(ui, -1); // (every bar's, both columns)
	REQUIRE(!m.fills.empty());
	std::vector<float> columns; // (a mL column's left edge: its fill's x less the 1 px frame; the layers' column is the one 36 px on from it)
	for (const lab::DrawCommand &f : m.fills) {
		const bool layers = std::any_of(m.fills.begin(), m.fills.end(), [&](const lab::DrawCommand &o) { return std::fabs(o.x + 36.0f - f.x) < 0.01f; });
		if (!layers && std::none_of(columns.begin(), columns.end(), [&](float x) { return std::fabs(x - (f.x - 1.0f)) < 0.01f; })) {
			columns.push_back(f.x - 1.0f);
		}
	}
	REQUIRE(!columns.empty());
	size_t words = 0, stubs = 0;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type != lab::DrawCommand::Text || c.first < 0 || static_cast<size_t>(c.first) >= d.text.size() || c.width >= 3.0f) {
			continue;
		}
		const std::string s(d.text.c_str() + c.first);
		const bool note = s.size() > 3 && s.compare(s.size() - 3, 3, " mL") == 0 && (std::isdigit(static_cast<unsigned char>(s[0])) != 0 || s.rfind("max ", 0) == 0) && s.find(',') == std::string::npos;
		if (!note || s.find("after") != std::string::npos) { // (a bar's own notes: "166 mL", "max 250 mL")
			continue;
		}
		const float x1 = c.x + 0.58f * c.h * static_cast<float>(s.size());
		const bool inside = cards && std::any_of(columns.begin(), columns.end(), [&](float col) { return c.x >= col && x1 <= col + 52.0f; }); // (Stage 1798, the Judge 01-01 for the user's 12-31 word: on a card's bar the volumes are tags inside the mL column)
		const bool left = inside || std::any_of(columns.begin(), columns.end(), [&](float col) { return x1 <= col - 3.0f && c.x >= col - (cards ? 150.0f : 190.0f); }); // (Stage 1736: the pour bars' rail and drops take 40 px more of the words' room; the cards have no rails)
		CHECK_MESSAGE(left, "'", s, "' (x ", c.x, " to ", x1, ") is not left of a mL column (", columns.size(), " of them, the first at ", columns[0], ")");
		++words;
		for (const lab::DrawCommand &r : d.commands) {
			if (r.type == lab::DrawCommand::Rect && std::fabs(r.w - 4.0f) < 0.01f && std::fabs(r.y + 0.5f - (c.y - 5.0f)) < 1.5f) {
				stubs += std::any_of(columns.begin(), columns.end(), [&](float col) { return std::fabs(r.x + 4.0f - col) < 0.01f; }) ? 1 : 0;
			}
		}
	}
	CHECK_MESSAGE(words >= (cards ? 2u : 1u), "words of mL drawn: ", words);
	CHECK_MESSAGE((cards || stubs >= 1u), "stubs of notes at a mL column's left edge: ", stubs);
}

} // namespace

TEST_CASE("bar boundaries: at a person's pace, every word of mL on a vessel card's bar is drawn left of the mL column (Stage 1665)") {
	Person p("layers");
	float vx = 0.0f, vy = 0.0f;
	REQUIRE(p.ui->locate("item:beaker", vx, vy));
	p.reach(vx, vy, 0.7, 0.8);
	mL_words_left_of_the_mL_column(*p.ui, true);
}

TEST_CASE("bar boundaries: at a person's pace, every word of mL on a pour's bars is drawn left of the mL column, whichever side the bar is (Stage 1665)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "menu:experiments", "button": "click"}, {"to": "experiment:layers", "button": "click"},
		{"to": "view:whole", "frames": 20, "button": "click"}, {"to": "item:green", "frames": 20, "button": "click"}, {"to": "item:beaker", "frames": 60}, {"frames": 30}, {"button": "down"}, {"frames": 60}]})", play, why), why);
	while (play.next(*ui)) {
		ui->frame(1.0 / 60.0);
		ui->draw();
		REQUIRE_MESSAGE(play.missed().empty(), play.missed());
	}
	mL_words_left_of_the_mL_column(*ui, false);
}

// (Stage 1678, S2c) the layered beaker in hand over the green bottle, the button held, read at a person's pace: its pour bar
// stands, since Stage 1685, as the upper of two pairs stacked about the press (the lower the green bottle's), at x 799 (mL) and
// 835 (layers) with its foot at y 750, on the layers bench (the stack shifted up to fit the bench's height); the centre line is at x 830
namespace {

double held_by(lab::Ui &ui, const std::string &id); // (below)
constexpr float kMl = 799.0f, kLy = 835.0f, kFoot = 750.0f, kPourBelow = 764.0f; // (the upper pair's mL column, layers' column, foot; the stack's centre)

struct Pouring {
	std::unique_ptr<lab::Ui> ui;
	float x = 0.0f, y = 0.0f;
	bool off_screen = false; // (the sweep: the pour could not be set up, a vessel off the screen at this zoom)
	// (`stands`: the clock held from the start, so a sweep judges the bars' height with no liquid on the move: a held press pours while the lab runs)
	// (`film`: the top layer a film of about 1 mL, set into the bench's own text)
	explicit Pouring(bool reach_now = true, bool stands = false, bool film = false, bool crowded = false, const std::string *bench_text = nullptr, float zoom = 0.0f) {
		std::string why;
		std::string bench = pupil::read("data/benches/lab.json");
		const std::string steps = std::string(stands ? R"({"to": "pause", "frames": 5, "button": "click"}, )" : "") + R"({"to": "item:beaker", "frames": 20, "button": "click"}, {"to": "item:green", "frames": 60}, {"frames": 30}, {"button": "down"}, {"frames": 30}]})";
		if (film) {
			bench = pupil::read("data/benches/layers.json");
			// (the bench's text: the first "g": 80.0 and the "mol": 0.064 after "layers" are the top layer's)
			const size_t at = bench.find("\"layers\"");
			REQUIRE(at != std::string::npos);
			const size_t g = bench.find("80.0", at), m = bench.find("0.064", at);
			REQUIRE((g != std::string::npos && m != std::string::npos && g < m));
			bench.replace(m, 5, "0.0008");
			bench.replace(g, 4, "0.9");
		}
		if (crowded) { // (Stage 1736: the target a 250 mL beaker with its 200 g of water in it, so the pour's regions are all there)
			bench = pupil::read("data/benches/layers.json");
			const size_t at = bench.find("\"id\": \"green\"");
			REQUIRE(at != std::string::npos);
			for (const auto &r : std::vector<std::pair<std::string, std::string>>{ { "\"volume_ml\": 500", "\"volume_ml\": 250" }, { "\"bottle\"", "\"beaker\"" }, { "\"wall_g\": 250", "\"wall_g\": 80" } }) {
				const size_t k = bench.find(r.first, at);
				REQUIRE_MESSAGE(k != std::string::npos, r.first);
				bench.replace(k, r.first.size(), r.second);
			}
		}
		if (bench_text != nullptr) { // (Stage 1736's sweep: a bench of its own, at a zoom)
			bench = *bench_text;
			crowded = true;
		}
		ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		lab::Play play;
		const std::string zoom_step = zoom > 0.0f ? std::string(R"({"to": "view:whole", "frames": 20, "button": "click"}, {"to": [960, 540], "frames": 2}, {"frames": 6, "zoom": )") + std::to_string(zoom) + "}, " : std::string();
		REQUIRE_MESSAGE(lab::Play::read(std::string(R"({"format": "chem-play/1", "steps": [)") + zoom_step + (film || crowded ? "" : R"({"to": "menu:experiments", "button": "click"}, {"to": "experiment:layers", "button": "click"}, {"to": "view:whole", "frames": 20, "button": "click"}, )") + steps, play, why), why);
		while (play.next(*ui)) {
			ui->frame(1.0 / 60.0);
			ui->draw();
			if (bench_text != nullptr && !play.missed().empty()) { // (the sweep: a vessel zoomed off the screen is counted, not a failure)
				off_screen = true;
				return;
			}
			REQUIRE_MESSAGE(play.missed().empty(), play.missed());
		}
		REQUIRE((!stands || ui->paused())); // (the clock held from the start)
		x = 880.0f;
		y = 600.0f;
		if (bench_text != nullptr) {
			ui->locate("item:green", x, y);
		}
		if (reach_now)
			reach(850.0f, 600.0f, 0.5, 0.2); // (the pointer comes to the bar's layers' column, the button held)
	}
	void frame() {
		ui->pointer(x, y, true);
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

// the centre heights of the target lines (28 wide, 3 tall) at a column's x, and of its 1 px boundary lines (26 wide)
std::vector<float> levels_at(lab::Ui &ui, float col) {
	std::vector<float> ys;
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 28.0f) < 0.01f && std::fabs(c.h - 3.0f) < 0.01f && std::fabs(c.x + 1.0f - col) < 0.6f && c.y < kPourBelow) {
			ys.push_back(c.y + 1.5f);
		}
	}
	return ys;
}
std::vector<float> bounds_at(lab::Ui &ui, float col) {
	std::vector<float> ys;
	const std::vector<float> lv = levels_at(ui, col);
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && std::fabs(c.h - 1.0f) < 0.01f && std::fabs(c.x - col) < 0.6f && c.y < kPourBelow && std::none_of(lv.begin(), lv.end(), [&](float l) { return std::fabs(l - (c.y + 0.5f)) < 0.01f; })) {
			ys.push_back(c.y + 0.5f);
		}
	}
	// (the liquid's surface, the top of the topmost fill, counted also where the target's line covers its 1 px line)
	float top = 1.0e9f;
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && c.h > 1.5f && std::fabs(c.x - col) < 0.6f && c.y < kPourBelow) {
			top = std::min(top, c.y);
		}
	}
	if (top < 1.0e8f && std::none_of(ys.begin(), ys.end(), [&](float y) { return std::fabs(y - top - 0.5f) < 1.5f; }) &&
			std::any_of(lv.begin(), lv.end(), [&](float l) { return std::fabs(l - top - 0.5f) < 2.5f; })) {
		ys.push_back(top + 0.5f);
	}
	std::sort(ys.begin(), ys.end());
	return ys;
}

} // namespace

TEST_CASE("bar target by side: at a person's pace, the pointer on the layers' column of a pour's bar puts the mL line at the same volume as the line it is on (Stage 1678)") {
	Pouring p;
	const float ml_col = kMl, layer_col = kLy;
	std::vector<float> b_ml = bounds_at(*p.ui, ml_col), b_ly = bounds_at(*p.ui, layer_col);
	REQUIRE_MESSAGE((b_ml.size() >= 1 && b_ly.size() >= 1), "the beaker's target bar has its lines: ", b_ml.size(), ", ", b_ly.size());
	// the pointer on the first boundary of the layers' column, a few pixels off it: the target stands at that boundary on both columns
	const float at = b_ly.back() + 3.0f; // (the lowest boundary on the layers' column)
	p.reach(850.0f, at, 0.6, 0.6);
	const std::vector<float> lv_ml = levels_at(*p.ui, ml_col), lv_ly = levels_at(*p.ui, layer_col);
	REQUIRE_MESSAGE((lv_ml.size() == 1 && lv_ly.size() == 1), "one target line on each column: ", lv_ml.size(), ", ", lv_ly.size());
	CHECK_MESSAGE(std::fabs(lv_ly[0] - b_ly.back()) < 0.6f, "the layers' line stands on the boundary the pointer locked onto: ", lv_ly[0], " against ", b_ly.back());
	CHECK_MESSAGE(std::fabs(lv_ml[0] - b_ml.back()) < 0.6f, "the mL line stands at that boundary's volume: ", lv_ml[0], " against ", b_ml.back());
}

TEST_CASE("bar target by side: at a person's pace, part way up a layer the layers' column puts the mL line part way up the layer's volumes (Stage 1678)") {
	Pouring p;
	const float ml_col = kMl, layer_col = kLy;
	const std::vector<float> b_ml = bounds_at(*p.ui, ml_col), b_ly = bounds_at(*p.ui, layer_col);
	REQUIRE(b_ml.size() >= 1);
	REQUIRE(b_ly.size() >= 2);
	// the top layer's top on the mL column: its fill's top
	float top_ml = 1.0e9f;
	for (const lab::DrawCommand &c : p.ui->draw().commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && c.h > 1.5f && std::fabs(c.x - ml_col) < 0.6f) {
			top_ml = std::min(top_ml, c.y);
		}
	}
	// halfway up the layers' column's second slot (the top layer's: from its lower boundary to the next, far from either: no lock)
	const float at = 0.5f * (b_ly[b_ly.size() - 1] + b_ly[b_ly.size() - 2]);
	p.reach(850.0f, at, 0.6, 0.6);
	const std::vector<float> lv_ml = levels_at(*p.ui, ml_col), lv_ly = levels_at(*p.ui, layer_col);
	REQUIRE(lv_ml.size() == 1);
	REQUIRE(lv_ly.size() == 1);
	CHECK_MESSAGE(std::fabs(lv_ly[0] - at) < 1.5f, "the layers' line under the pointer: ", lv_ly[0], " against ", at);
	const float want = 0.5f * (b_ml.back() + top_ml);
	CHECK_MESSAGE(std::fabs(lv_ml[0] - want) < 1.5f, "the mL line half way between the same two boundaries' volumes: ", lv_ml[0], " against ", want);
}

namespace {

std::vector<std::string> words_of(lab::Ui &ui) {
	std::vector<std::string> w;
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && c.first >= 0 && static_cast<size_t>(c.first) < d.text.size()) {
			w.emplace_back(d.text.c_str() + c.first);
		}
	}
	return w;
}
bool says(lab::Ui &ui, const std::string &part) {
	const std::vector<std::string> w = words_of(ui);
	return std::any_of(w.begin(), w.end(), [&](const std::string &s) { return s.find(part) != std::string::npos; });
}

} // namespace

TEST_CASE("bar target by side: at a person's pace, the target's words are a percentage of the layer on the layers' column and mL on the mL column (Stage 1678)") {
	Pouring p;
	p.reach(810.0f, 600.0f, 0.5, 0.5); // (the mL column)
	CHECK_MESSAGE(says(*p.ui, " mL left"), "mL words on the mL column");
	CHECK_MESSAGE(!says(*p.ui, "% of"), "no percentage on the mL column");
	p.reach(850.0f, 600.0f, 0.3, 0.6); // (the layers' column, the middle of the top layer's slot)
	CHECK_MESSAGE(says(*p.ui, "50% of the layer"), "half of the layer on the layers' column");
	CHECK_MESSAGE(!says(*p.ui, " mL left"), "no mL words on the layers' column");
}

TEST_CASE("bar target by side: at a person's pace, the line is eased when the pointer crosses from one column to the other (SM1, Stage 1678)") {
	Pouring p;
	const float ml_col = kMl;
	p.reach(810.0f, 600.0f, 0.5, 0.6);
	const std::vector<float> was = levels_at(*p.ui, ml_col);
	REQUIRE(was.size() == 1);
	float last = was[0], biggest = 0.0f, moved = 0.0f;
	for (int k = 0; k < 40; ++k) { // (across at a person's pace: 36 px in 0.15 s, then still)
		const float tx = k < 9 ? 810.0f + 40.0f * static_cast<float>(k + 1) / 9.0f : 850.0f;
		p.x = tx;
		p.frame();
		const std::vector<float> now = levels_at(*p.ui, ml_col);
		REQUIRE(now.size() == 1);
		biggest = std::max(biggest, std::fabs(now[0] - last));
		moved += std::fabs(now[0] - last);
		last = now[0];
	}
	CHECK_MESSAGE(moved > 20.0f, "the mL line moves to the other column's volume: ", moved);
	CHECK_MESSAGE(biggest < 8.0f, "no frame moves the line by more than 8 px: ", biggest);
}

TEST_CASE("bar target by side: at a person's pace, every boundary between layers has a wedge each side of its line on both columns (Stage 1678, the user's play note 7)") {
	Pouring p; // (the fixture's own reach to the press's height: nothing has poured yet, so the vessel is full and its surface is a stop on both columns)
	const lab::DrawList &d = p.ui->draw();
	for (const float col : { kMl, kLy }) {
		std::vector<float> bs = bounds_at(*p.ui, col);
		REQUIRE_MESSAGE(!bs.empty(), "boundaries on column ", col);
		if (col > 800.0f) { // (the layers' column's wedges are on the held slots' edges, evenly spaced from the bar's foot at 750 and 300 px high:
			bs.assign({ kFoot - 200.0f, kFoot - 100.0f });
		}
		for (const float y : bs) {
			int wedges = 0;
			for (const lab::DrawCommand &c : d.commands) {
				if (c.type == lab::DrawCommand::Polygon && c.count == 3) {
					const size_t at = 2 * static_cast<size_t>(c.first); // (`first` counts points: a pair of floats each)
					const float cx = (d.points[at] + d.points[at + 2] + d.points[at + 4]) / 3.0f;
					const float cy = d.points[at + 3];
					wedges += cx > col - 1.0f && cx < col + 28.0f && std::fabs(cy - y) < 0.6f ? 1 : 0;
				}
			}
			CHECK_MESSAGE(wedges >= 4, "a wedge pair (edge and ink) each side of the boundary at ", y, " on column ", col, ": ", wedges);
		}
	}
}

TEST_CASE("bar target by side: at a person's pace, the layers' column's slot of a layer poured away drains and nothing jumps while it does (SM1, Stage 1678)") {
	Pouring p;
	const float layer_col = kLy;
	const std::vector<float> b_ly = bounds_at(*p.ui, layer_col);
	REQUIRE(b_ly.size() >= 2);
	p.reach(850.0f, b_ly.back() + 3.0f, 0.6, 0.0); // (the lowest boundary: the top layer is to be poured away)
	const auto top_of_fills = [&]() {
		float top = 0.0f; // (the sum of the fills' heights: what a layer's slot poured away would change at once)
		size_t n = 0;
		for (const lab::DrawCommand &c : p.ui->draw().commands) {
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && c.h > 1.5f && std::fabs(c.x - layer_col) < 0.6f) {
				top += c.h;
				++n;
			}
		}
		return std::pair<float, size_t>(top, n);
	};
	const size_t before = top_of_fills().second;
	float biggest = 0.0f, last = top_of_fills().first;
	int after = 0;
	for (int k = 0; k < 60 * 40 && after < 60; ++k) { // (up to 40 s: until a layer's slot is gone, and a second after)
		p.frame();
		const std::pair<float, size_t> now = top_of_fills();
		biggest = std::max(biggest, std::fabs(now.first - last));
		last = now.first;
		after += now.second < before ? 1 : 0;
	}
	REQUIRE_MESSAGE(after > 0, "a layer was poured away: ", before, " slots with fills at first");
	CHECK_MESSAGE(biggest < 8.0f, "no frame changes the coloured height by 8 px or more as the slot drains: ", biggest);
}

namespace {

double held_by(lab::Ui &ui, const std::string &id) {
	const lab::LabView view = ui.lab().view();
	const lab::ItemView *v = lab::item_of(view, id);
	REQUIRE_MESSAGE(v != nullptr, id);
	return v->held_ml();
}
std::vector<double> layers_of(lab::Ui &ui, const std::string &id) {
	const lab::LabView view = ui.lab().view();
	const lab::ItemView *v = lab::item_of(view, id);
	REQUIRE_MESSAGE(v != nullptr, id);
	std::vector<double> ml;
	for (const auto &l : v->layers) {
		ml.push_back(l.liquid_ml);
	}
	return ml;
}

} // namespace

TEST_CASE("bar target by side: at a person's pace, a pour aimed at a boundary on the layers' column stops exactly at it, a hand's shake of a pixel or two not moving it (Stage 1678)") {
	Pouring p;
	const std::vector<double> before = layers_of(*p.ui, "beaker");
	REQUIRE(before.size() >= 2);
	const std::vector<float> bs = bounds_at(*p.ui, kLy);
	REQUIRE(bs.size() >= 2);
	const float at = bs.back() + 4.0f; // (the boundary between the two layers (the other is the liquid's surface): the top layer is to go)
	const std::vector<float> b_ml = bounds_at(*p.ui, kMl);
	REQUIRE(b_ml.size() >= 1);
	p.reach(850.0f, at, 0.5, 0.3);
	for (int k = 0; k < 60 * 30; ++k) { // (30 s, the hand shaking by a pixel or two)
		p.x = 850.0f + static_cast<float>(k % 3) - 1.0f;
		p.y = at + static_cast<float>((k / 2) % 3) - 1.0f;
		p.frame();
		if (k == 150) {
			CHECK_MESSAGE(says(*p.ui, "100% of the layer"), "the words said the whole of the layer, the boundary, the hand shaking");
			const std::vector<float> lv = levels_at(*p.ui, kMl);
			REQUIRE(lv.size() == 1);
			// (the target itself, exact: the mL line on the boundary's volume, whatever the hand shakes by a pixel or two)
			CHECK_MESSAGE(std::fabs(lv[0] - b_ml.back()) < 0.6f, "the target is the boundary's volume exactly: ", lv[0], " against ", b_ml.back());
		}
	}
	const double want = before.back(); // (the bottom layer: the view's layers are from the top)
	MESSAGE("layers before: ", before.front(), " and ", before.back());
	REQUIRE_MESSAGE(std::fabs(before.front() - before.back()) > 0.5, "the two layers differ, so the wrong one would fail");
	// (the target was exactly the boundary, as the line and the words said; a pour's own run-on after it shuts (a stream in flight, about a
	// mL at this rate) takes it a little under, never over it: the two layers differ by 0.7 mL, the run-on is larger, so the layer a pour
	// kept is told by the line and the words, which are exact)
	CHECK_MESSAGE(held_by(*p.ui, "beaker") <= want + 0.05, "never over it: ", want, " mL, left ", held_by(*p.ui, "beaker"));
	CHECK_MESSAGE(held_by(*p.ui, "beaker") > want - 1.5, "a pour's run-on only: ", want, " mL, left ", held_by(*p.ui, "beaker"));
}

TEST_CASE("bar target by side: at a person's pace, a pour aimed part way up a layer leaves that share of it, a hand's shake not moving it (Stage 1678)") {
	Pouring p;
	const std::vector<double> before = layers_of(*p.ui, "beaker");
	REQUIRE(before.size() >= 2);
	const std::vector<float> bs = bounds_at(*p.ui, kLy);
	REQUIRE(bs.size() >= 2);
	const float mid = bs.back() + 0.5f * (bs.back() - bs.front()); // (halfway up the bottom layer's slot: slots of one height)
	p.reach(850.0f, mid, 0.5, 0.3);
	const double held0 = held_by(*p.ui, "beaker");
	for (int k = 0; k < 900 && held_by(*p.ui, "beaker") > 60.0; ++k) {
		p.frame(); // (held still until the top layer is gone and the bottom's part way poured, 60 mL of its 80 left: main's 3.8 s, 230 frames, got there at pace 1 and the doubled pace gets there sooner; the layers pouring away under the line)
	}
	const double mid_pour = held_by(*p.ui, "beaker");
	REQUIRE_MESSAGE(mid_pour <= 60.0, "the pour reached 60 mL held: ", mid_pour);
	REQUIRE_MESSAGE((mid_pour < before.back() - 1.0 && mid_pour > 0.5 * before.back() + 1.0), "the pour is part way through the bottom layer at 3.8 s: ", held0, " to ", mid_pour);
	for (int k = 0; k < 60 * 20; ++k) {
		p.y = mid + (k < 2 ? 1.0f : 0.0f); // (a pixel's nudge mid-pour, then still again)
		p.frame();
		if (k == 1) { // (the line on the layers' column stands where the pointer is, as the layers pour away under it)
			const std::vector<float> lv = levels_at(*p.ui, kLy);
			REQUIRE(lv.size() == 1);
			CHECK_MESSAGE(std::fabs(lv[0] - (mid + 1.0f)) < 1.5f, "the layers' line under the pointer mid-pour: ", lv[0], " against ", mid + 1.0f);
		}
	}
	const double want = 0.5 * before.back(); // (the bottom layer, as the view's layers are from the top)
	CHECK_MESSAGE(std::fabs(held_by(*p.ui, "beaker") - want) < 1.0, "what is left is half the bottom layer: ", want, " mL, left ", held_by(*p.ui, "beaker"));
}

TEST_CASE("bar target by side: at a person's pace, a hovered vessel's card bar has no snap wedges, as it has no target to lock (Stage 1678)") {
	Person p("layers");
	const auto triangles = [&]() {
		int n = 0;
		for (const lab::DrawCommand &c : p.ui->draw().commands) {
			n += c.type == lab::DrawCommand::Polygon && c.count == 3 ? 1 : 0;
		}
		return n;
	};
	p.reach(40.0f, 40.0f, 0.5, 0.5);
	const int away = triangles();
	float vx = 0.0f, vy = 0.0f;
	REQUIRE(p.ui->locate("item:beaker", vx, vy));
	p.reach(vx, vy, 0.7, 0.8);
	CHECK_MESSAGE(triangles() == away, "triangles with the card open ", triangles(), ", without ", away);
}

TEST_CASE("bar target by side: at a person's pace, the words are a share when the pointer is on the layers' column's x but off the bar's height (Stage 1678; Stage 1709: the unit follows the place, the words standing on the pointer's side)") {
	Pouring p;
	p.reach(850.0f, 600.0f, 0.3, 0.6);
	REQUIRE(says(*p.ui, "% of the layer"));
	p.reach(850.0f, 300.0f, 0.5, 0.3); // (far above the bar: the target is the bar's top; its words stand on the layers' side and read there as a share)
	CHECK_MESSAGE(says(*p.ui, "% of"), "a share where the words stand on the layers' side");
	CHECK_MESSAGE(!says(*p.ui, " mL left"), "no mL words on the layers' side");
}

TEST_CASE("bar target by side: at a person's pace, a second pour of the same vessel reads the layers it then has, not those of the first (Stage 1678)") {
	Pouring p;
	const std::vector<double> before = layers_of(*p.ui, "beaker");
	REQUIRE(before.size() >= 2);
	const std::vector<float> bs = bounds_at(*p.ui, kLy);
	REQUIRE(bs.size() >= 2);
	p.reach(850.0f, bs.back() + 4.0f, 0.5, 0.3);
	for (int k = 0; k < 60 * 10; ++k) {
		p.frame(); // (the top layer poured away: a layer and the air left)
	}
	const double one = held_by(*p.ui, "beaker");
	REQUIRE_MESSAGE(one < 0.6 * before[0] + 0.6 * before.back() + 10.0, "the top layer is poured away: ", one, " mL left");
	for (int k = 0; k < 22; ++k) {
		p.ui->pointer(p.x, p.y, false); // (let go, and press again before the vessel is back in hand: 22 frames on, the last pair of bars has gone from the screen [Stage 1830: a press on it, drawn as it goes, is at its height]; at 3 frames the press at (850, 700) was on it)
		p.ui->frame(1.0 / 60.0);
		p.ui->draw();
	}
	p.x = 850.0f; // (pressed at (850, 700): its pair stands 14 px above it, the foot at 686, the columns at 818 and 854)
	p.y = 700.0f;
	p.reach(850.0f, 700.0f, 0.2, 0.2); // [1754: parked 0.4 s under the wait: 0.5 s for the target to set, then the pour; the user, 2026-12-28T19:00:59Z; Judge 2026-12-31] (was 0.3 + 0.2 and 0.4 + 0.3: 1.2 s, the bar of the new pour settling)
	const float col = 854.0f; // (the new press's bar: its layers' column)
	// (halfway up the one layer's slot: the bar's two slots, the layer and the air, are 150 px each, from the foot at 686)
	const float aim = 686.0f - 75.0f;
	p.reach(col + 11.0f, aim, 0.5, 0.3);
	for (int k = 0; k < 60 * 20; ++k) {
		p.frame();
	}
	CHECK_MESSAGE(std::fabs(held_by(*p.ui, "beaker") - 0.5 * one) < 1.5, "half of the one layer is left, as its own slot says: ", 0.5 * one, " mL, left ", held_by(*p.ui, "beaker"));
}

TEST_CASE("bar target by side: at a person's pace, a second pour of the same vessel, the pointer parked 0.7 s under the bar's foot, has the target at empty: once the aim moves above what is still in, nothing leaves from the next frame on (Stage 1754)") {
	Pouring p;
	const std::vector<double> before = layers_of(*p.ui, "beaker");
	REQUIRE(before.size() >= 2);
	const std::vector<float> bs = bounds_at(*p.ui, kLy);
	REQUIRE(bs.size() >= 2);
	p.reach(850.0f, bs.back() + 4.0f, 0.5, 0.3);
	for (int k = 0; k < 60 * 10; ++k) {
		p.frame(); // (the top layer poured away: a layer and the air left)
	}
	const double one = held_by(*p.ui, "beaker");
	REQUIRE_MESSAGE(one < 0.6 * before[0] + 0.6 * before.back() + 10.0, "the top layer is poured away: ", one, " mL left");
	for (int k = 0; k < 3; ++k) {
		p.ui->pointer(p.x, p.y, false); // (let go, and at once press again: a new pour before the vessel is back in hand)
		p.ui->frame(1.0 / 60.0);
		p.ui->draw();
	}
	p.x = 850.0f; // (pressed at (850, 700): its pair stands 14 px above it, the foot at 686, the columns at 818 and 854)
	p.y = 700.0f;
	p.reach(850.0f, 700.0f, 0.3, 0.2);
	p.reach(850.0f, 700.0f, 0.1, 0.1); // [1754: parked 0.7 s: past the 0.5 s the target sets in, the pour is at empty; Judge 2026-12-31]
	const float col = 854.0f; // (the new press's bar: its layers' column)
	// (halfway up the one layer's slot: the bar's two slots, the layer and the air, are 150 px each, from the foot at 686)
	const float aim = 686.0f - 135.0f; // (nine tenths of the layer's slot: above what is still in after 0.7 s at the foot)
	p.reach(col + 11.0f, aim, 0.5, 0.3);
	const double at_aim = held_by(*p.ui, "beaker");
	for (int k = 0; k < 60 * 20; ++k) {
		p.frame();
		CHECK_MESSAGE(held_by(*p.ui, "beaker") >= at_aim - 1.0e-3, "nothing left from the next frame on: frame ", k, ", ", held_by(*p.ui, "beaker"), " of ", at_aim);
		if (held_by(*p.ui, "beaker") < at_aim - 1.0e-3) {
			break;
		}
	}
}

// (Stage 1685; the user, 2026-12-27 23:53Z "the side of the cursor should dictate the side of the target line") a pour's bar is a pair
// of columns; the centre line between them is at x 830 here: left of it the mL column's line stands at the pointer's height, right of it
// the layers' column's
TEST_CASE("bar target by side: at a person's pace, the target line stands on the side of the pointer, at its height (Stage 1685)") {
	Pouring p;
	p.reach(810.0f, 650.0f, 0.5, 0.4); // (left of the centre line: the mL column's line at the pointer's height)
	std::vector<float> lv = levels_at(*p.ui, kMl);
	REQUIRE(lv.size() == 1);
	CHECK_MESSAGE(std::fabs(lv[0] - 650.0f) < 1.5f, "the mL line at the pointer, left of the centre line: ", lv[0]);
	p.reach(850.0f, 590.0f, 0.5, 0.4); // (right of it: the layers' column's line at the pointer's height)
	lv = levels_at(*p.ui, kLy);
	REQUIRE(lv.size() == 1);
	CHECK_MESSAGE(std::fabs(lv[0] - 590.0f) < 1.5f, "the layers' line at the pointer, right of the centre line: ", lv[0]);
	p.reach(822.0f, 625.0f, 0.4, 0.4); // (more than the play, 5 px, left of the centre line: the mL column's)
	lv = levels_at(*p.ui, kMl);
	REQUIRE(lv.size() == 1);
	CHECK_MESSAGE(std::fabs(lv[0] - 625.0f) < 1.5f, "the centre line is where the sides change: ", lv[0]);
	p.reach(842.0f, 625.0f, 0.4, 0.4);
	lv = levels_at(*p.ui, kLy);
	REQUIRE(lv.size() == 1);
	CHECK_MESSAGE(std::fabs(lv[0] - 625.0f) < 1.5f, "past the play right of the centre line: the layers' column's line: ", lv[0]);
}

namespace {

// the centre heights of the target lines at a column's x between two heights
std::vector<float> levels_between(lab::Ui &ui, float col, float lo, float hi) {
	std::vector<float> ys;
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 28.0f) < 0.01f && std::fabs(c.h - 3.0f) < 0.01f && std::fabs(c.x + 1.0f - col) < 0.6f && c.y >= lo && c.y < hi) {
			ys.push_back(c.y + 1.5f);
		}
	}
	return ys;
}

} // namespace

// (Stage 1685; the user: "the bars of the pouring vessel and the bars of the target vessel horizontally aligned, both an equal vertical small
// margin distance from the pouring click position, and always the same height") the pouring vessel's pair above the press, the target's below
// it, one margin each side, the one columns; the stack shifted as one where the press is near the view's edge (here the bench's foot)
TEST_CASE("bar target by side: at a person's pace, the pouring pair and the target pair stand one above the other at one height and in one pair of columns (Stage 1685)") {
	Pouring p;
	p.reach(850.0f, 600.0f, 0.3, 0.3);
	const std::vector<float> up = levels_between(*p.ui, kMl, 0.0f, kPourBelow), down = levels_between(*p.ui, kMl, kPourBelow, 5000.0f);
	REQUIRE_MESSAGE(!up.empty(), "a line in the pouring pair");
	REQUIRE_MESSAGE(!down.empty(), "a line in the target pair");
	CHECK_MESSAGE(!levels_between(*p.ui, kLy, kPourBelow, 5000.0f).empty(), "the target pair has its layers' column under the pouring pair's");
	// the pairs' lines inside two heights of 300 px, 28 px apart (the margin 14 each side of the press at 764)
	CHECK_MESSAGE(up.front() >= kFoot - 300.0f - 1.5f, "the pouring pair is under its top: ", up.front());
	CHECK_MESSAGE(up.back() <= kFoot + 1.6f, "the pouring pair is over its foot: ", up.back());
	CHECK_MESSAGE(down.front() >= kFoot + 28.0f - 1.6f, "the target pair starts a gap under the pouring pair's foot: ", down.front());
	CHECK_MESSAGE(down.back() <= kFoot + 28.0f + 300.0f + 1.6f, "the target pair is as tall as the pouring pair: ", down.back());
}

// (Stage 1685; "nothing pours in the gap or before the cursor rests", Stage 1709: the gap pours all after the bar's wait, as the foot does)
TEST_CASE("bar target by side: at a person's pace, a press held in the gap between the pairs pours all after the bar's wait, as at the pair's foot (Stage 1709, was Stage 1685's nothing pours in the gap)") {
	// (the user, 2026-12-08 23:21Z, quoted in 1685's TDD; the gap answers what its neighbours do, so the line never leaps at the press)
	Pouring p;
	const double held = held_by(*p.ui, "beaker");
	p.reach(850.0f, kFoot + 14.0f, 0.4, 0.2); // (the gap's middle)
	const std::vector<float> in_gap = levels_at(*p.ui, kLy);
	p.reach(850.0f, kFoot + 14.0f, 0.1, 6.0); // (held still: the pour runs)
	CHECK_MESSAGE(held_by(*p.ui, "beaker") < held - 1.0, "the beaker pours from the gap: ", held, " then ", held_by(*p.ui, "beaker"));
	Pouring q;
	q.reach(850.0f, kFoot - 4.0f, 0.4, 0.2);
	const std::vector<float> at_foot = levels_at(*q.ui, kLy);
	q.reach(850.0f, kFoot - 4.0f, 0.1, 6.0); // (the pouring pair's foot itself pours, after the line has rested: main's check, kept)
	CHECK_MESSAGE(held_by(*q.ui, "beaker") < held - 1.0, "and from the foot of the pouring pair it pours: ", held_by(*q.ui, "beaker"));
	REQUIRE(!in_gap.empty());
	REQUIRE(!at_foot.empty());
	CHECK_MESSAGE(std::fabs(in_gap.front() - at_foot.front()) < 2.0f, "the pouring pair's line in the gap stands where it does at its foot: ", in_gap.front(), " and ", at_foot.front());
}

// (Stage 1685; the user: "semi transparent, so the player can see the rendered pour animation. Maybe 25% opacity?") a running pour's
// bars are drawn at a quarter of their opacity but for the target line, solid
TEST_CASE("bar target by side: at a person's pace, a running pour's bars are a quarter opaque but for the target's line (Stage 1685)") {
	Pouring p;
	const auto tick_alpha = [&]() { // (a mark of the vessel's own, 7 px wide at the mL column's left)
		for (const lab::DrawCommand &c : p.ui->draw().commands) {
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.h - 1.0f) < 0.01f && c.w > 6.9f && c.w < 17.0f && std::fabs(c.x - (kMl - 1.0f)) < 0.6f && c.y < kPourBelow) {
				return static_cast<float>(c.color & 0xffu);
			}
		}
		return -1.0f;
	};
	const auto line_alpha = [&]() {
		for (const lab::DrawCommand &c : p.ui->draw().commands) {
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 28.0f) < 0.01f && std::fabs(c.h - 3.0f) < 0.01f && std::fabs(c.x + 1.0f - kMl) < 0.6f && c.y < kPourBelow) {
				return static_cast<float>(c.color & 0xffu);
			}
		}
		return -1.0f;
	};
	p.reach(810.0f, kFoot - 4.0f, 0.4, 0.2);
	const float whole = tick_alpha(), solid = line_alpha();
	REQUIRE(whole > 0.0f);
	REQUIRE(solid > 0.0f);
	p.reach(810.0f, kFoot - 4.0f, 0.1, 0.0); // (held still: the pour begins, and runs; read half a second into it, whatever pace the hand pours at)
	const auto pouring_now = [&]() {
		for (const lab::ItemView &v : p.ui->lab().view().items) {
			if (v.id == "beaker") {
				return v.pours_ml_s;
			}
		}
		return 0.0;
	};
	for (int k = 0; k < 900 && !(pouring_now() > 0.0); ++k) {
		p.frame();
	}
	REQUIRE_MESSAGE(pouring_now() > 0.0, "the pour began within 900 frames");
	for (int k = 0; k < 30; ++k) {
		p.frame();
	}
	REQUIRE_MESSAGE(pouring_now() > 0.0, "and still runs half a second on");
	CHECK_MESSAGE((tick_alpha() < 0.4f * whole && tick_alpha() > 0.1f * whole), "a mark's alpha is a quarter of what it was: ", tick_alpha(), " of ", whole);
	CHECK_MESSAGE(line_alpha() == doctest::Approx(solid), "the target's line stays solid: ", line_alpha(), " of ", solid);
	const float running = tick_alpha();
	for (int k = 0; k < 3000 && tick_alpha() < 0.9f * whole; ++k) {
		p.frame(); // (the button still down, the pointer where it was: the target is reached and the stream stops)
	}
	CHECK_MESSAGE(tick_alpha() > 0.9f * whole, "the target reached with the button held, the bars are whole again: ", tick_alpha(), " of ", whole, ", ", running, " while it ran");
	CHECK_MESSAGE(line_alpha() == doctest::Approx(solid), "and the target's line the same: ", line_alpha(), " of ", solid);
}

// (Stage 1685, 1678's review: "wedges only where the line can lock") a pair's wedges stand where a pour can end: the target pair's, the
// beaker's layers' boundaries as they would lie in the green bottle, and no more
TEST_CASE("bar target by side: at a person's pace, a wedge is drawn only where the line can lock (Stage 1685)") {
	Pouring p;
	p.reach(850.0f, 600.0f, 0.3, 0.3);
	const lab::DrawList &d = p.ui->draw();
	int up = 0, down = 0;
	std::vector<float> where;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Polygon && c.count == 3 && (c.color & 0xffffff00u) != 0xa51d2b00u && (c.color & 0xffffff00u) != 0x1d4f9c00u) { // (Stage 1836: not a reading's trend triangle, dark red or blue)
			const size_t at = 2 * static_cast<size_t>(c.first);
			const float cx = (d.points[at] + d.points[at + 2] + d.points[at + 4]) / 3.0f, cy = d.points[at + 3];
			if (cx > kMl - 1.0f && cx < kMl + 28.0f) {
				(cy < kPourBelow ? up : down) += 1;
				where.push_back(cy);
			}
		}
	}
	std::string says_where;
	for (float y : where) {
		says_where += std::to_string(y) + " ";
	}
	CHECK_MESSAGE(up >= 4, "the pouring pair has its wedges: ", up, " at ", says_where);
	CHECK_MESSAGE(down == 4, "the target pair has one boundary's wedges, the beaker's layers' (four triangles, an edge and an ink each side): ", down, " at ", says_where);
}

// (Stage 1685, q1877) the pouring pair's layers' column locks only within what the vessel still holds: once the top layer has gone, no wedge
// stands at a slot's edge above the surface
TEST_CASE("bar target by side: at a person's pace, once part of the top layer has poured no wedge stands above the surface on the layers' column (Stage 1685)") {
	Pouring p;
	const auto above = [&](float surface) {
		int n = 0;
		const lab::DrawList &d = p.ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Polygon && c.count == 3) {
				const size_t at = 2 * static_cast<size_t>(c.first);
				const float cx = (d.points[at] + d.points[at + 2] + d.points[at + 4]) / 3.0f, cy = d.points[at + 3];
				n += cx > kLy - 1.0f && cx < kLy + 28.0f && cy < kPourBelow && cy < surface - 1.0f ? 1 : 0;
			}
		}
		return n;
	};
	const std::vector<float> first = bounds_at(*p.ui, kLy);
	REQUIRE(first.size() >= 2);
	CHECK_MESSAGE(above(first.front() - 100.0f) == 0, "the bar's own top is far above any edge");
	// (the vessel full, nothing poured: the surface is a stop, its edge has its wedges; the half of 1678's case that main asks)
	const auto at_edge = [&](float y) {
		int n = 0;
		const lab::DrawList &d = p.ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Polygon && c.count == 3) {
				const size_t at = 2 * static_cast<size_t>(c.first);
				const float cx = (d.points[at] + d.points[at + 2] + d.points[at + 4]) / 3.0f, cy = d.points[at + 3];
				n += cx > kLy - 1.0f && cx < kLy + 28.0f && std::fabs(cy - y) < 0.6f ? 1 : 0;
			}
		}
		return n;
	};
	CHECK_MESSAGE(at_edge(kFoot - 200.0f) >= 4, "while the vessel is full its surface's edge has its wedges");
	p.reach(850.0f, 600.0f, 0.5, 0.3); // (a part of the top layer pours: 1.4 mL)
	CHECK_MESSAGE(at_edge(kFoot - 200.0f) == 0, "part poured, the edge above the surface has none");
	CHECK_MESSAGE(at_edge(kFoot - 100.0f) >= 4, "and the boundary's own wedges stay on the layers' column while the pour runs");
	for (int k = 0; k < 120; ++k) {
		p.frame();
	}
	const std::vector<float> later = bounds_at(*p.ui, kLy);
	REQUIRE(!later.empty());
	CHECK_MESSAGE(above(later.front()) == 0, "no wedge above the surface, at ", later.front(), " (part of the top layer has poured)");
}

// (Stage 1685, Judge's ask on the user's rule that the cursor's side decides) the target's words stand on the pointer's side: left of the mL
// column while the aim is on it, right of the layers' column while it is on that
TEST_CASE("bar target by side: at a person's pace, the target's words stand on the pointer's side (Stage 1685)") {
	Pouring p;
	const auto words_x = [&](const char *needle) {
		float x = -1.0f;
		const lab::DrawList &d = p.ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && c.first >= 0 && static_cast<size_t>(c.first) < d.text.size() && c.y < kPourBelow && std::string(d.text.c_str() + c.first).find(needle) != std::string::npos) {
				x = c.x;
			}
		}
		return x;
	};
	p.reach(850.0f, 650.0f, 0.5, 0.8);
	const float right_x = words_x("% of");
	CHECK_MESSAGE(right_x >= kLy + 28.0f, "aimed on the layers' column, its words are right of that column: ", right_x);
	p.reach(810.0f, 650.0f, 0.5, 0.8);
	const float left_x = words_x(" mL");
	CHECK_MESSAGE((left_x >= 0.0f && left_x < kMl), "aimed on the mL column, its words are left of it: ", left_x);
}

// (Stage 1709, Judge's sign-off words on 1685, picture 5) the words' unit agrees with their place: the pointer on the layers' side but beyond the
// pair's height (over its top, under its foot), the words stand right of the layers' column and read as a share, never "0 mL left" there
TEST_CASE("bar target by side: at a person's pace, the target's words stand where their unit says, on the layers' side beyond the pair's height too (Stage 1709)") {
	for (const float y : { 40.0f, 400.0f, 640.0f, 760.0f }) { // (over the pair's top, in it, and under its foot)
		CAPTURE(y);
		Pouring p;
		p.reach(850.0f, y, 0.5, 0.8);
		const lab::DrawList &d = p.ui->draw();
		int right_mL = 0, left_share = 0, right_share = 0;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type != lab::DrawCommand::Text || c.first < 0 || static_cast<size_t>(c.first) >= d.text.size() || c.y >= kPourBelow) {
				continue;
			}
			const std::string t = d.text.c_str() + c.first;
			const bool on_layers = c.x >= kLy + 28.0f;
			if (t.find("left") != std::string::npos || t.find("after") != std::string::npos) {
				right_mL += on_layers ? 1 : 0;
			}
			if (t.find("% of") != std::string::npos) {
				(on_layers ? right_share : left_share) += 1;
			}
		}
		CHECK_MESSAGE(right_mL == 0, "no mL words right of the layers' column: ", right_mL);
		CHECK_MESSAGE(left_share == 0, "no share words left of it: ", left_share);
		CHECK_MESSAGE(right_share > 0, "the words are there, as a share, right of it: ", right_share);
	}
}

// (Stage 1685, the review of e83ce49b6, Judge's ruling) a hand's pixel of shake at the centre line is no crossing: going straight up from the
// press, the pointer within 3 px of the line each frame, the side stays the mL's and the words never change to the layers'
TEST_CASE("bar target by side: at a person's pace, a hand shaking by 3 px at the centre line going straight up stays on one side (Stage 1685)") {
	Pouring p;
	p.reach(810.0f, 650.0f, 0.5, 0.8); // (the mL side)
	int flips = 0;
	for (int k = 0; k < 90; ++k) {
		p.x = 830.0f + static_cast<float>(k % 7) - 3.0f; // (the centre line's x, shaking by 3 px)
		p.y = 650.0f - 0.3f * static_cast<float>(k);
		p.frame();
		flips += says(*p.ui, "of the layer") ? 1 : 0;
	}
	CHECK_MESSAGE(flips == 0, "the words stay the mL's while the hand shakes at the line: ", flips, " frames read the layers");
	p.reach(850.0f, p.y, 0.3, 0.6); // (past the play: the layers' side, kept)
	CHECK_MESSAGE(says(*p.ui, "of the layer"), "past the play, the layers' side");
	for (int k = 0; k < 60; ++k) {
		p.x = 830.0f + static_cast<float>(k % 7) - 3.0f;
		p.frame();
	}
	CHECK_MESSAGE(says(*p.ui, "of the layer"), "kept on the layers' side while the hand shakes at the line");
}

// (Stage 1685, Judge q1886) a press near the screen's side stands its pair shifted in, so the press is off the centre line, and the pointer stands
// on the layers' side of it at the right edge, the mL side at the left. The press takes that side itself (`pour_layers` at the press, not the mL
// side the old first pixel of movement turned over). Nothing is drawn of the side in the first frames: the pointer is below the pouring pair's foot,
// both columns' lines stand at what is held (the frames before the pointer enters the pair are the same as the old code's, checked), so this case
// holds what the player sees: from the pointer's entry into the pair, a shaking hand going straight up reads one side, the words never changing
TEST_CASE("bar target by side: at a person's pace, a press at the screen's edge reads the side the pointer stands on from its entry into the pair to the last frame, a shaking hand going straight up (Stage 1685)") {
	for (const float edge : { 1915.0f, 10.0f }) {
		CAPTURE(edge);
		Pouring p;
		for (int k = 0; k < 3; ++k) {
			p.ui->pointer(p.x, p.y, false); // (let go, and press again at the screen's edge)
			p.ui->frame(1.0 / 60.0);
			p.ui->draw();
		}
		p.x = edge;
		p.y = 500.0f;
		p.ui->pointer(p.x, p.y, true); // (the press)
		p.ui->frame(1.0 / 60.0);
		p.ui->draw();
		int layers = 0, ml = 0, frames = 0;
		for (int k = 0; k < 90; ++k) {
			p.x = edge + static_cast<float>(k % 7) - 3.0f; // (a hand's shake of up to 3 px)
			p.y = 500.0f - 0.8f * static_cast<float>(k);
			p.frame();
			if (k < 25) {
				continue; // (the pointer climbs from the press to the pair's foot, 14 px over it, and into it: the words read the bar's height too)
			}
			if (says(*p.ui, "of the layer") || says(*p.ui, "% of")) {
				++layers;
			} else if (says(*p.ui, " mL")) {
				++ml;
			}
			++frames;
		}
		const bool want_layers = edge > 800.0f; // (the pair, held in the screen, shifted left of the press at the right edge: the pointer is right of the line; at the left edge, the pair shifted right: left of it)
		CHECK_MESSAGE((want_layers ? ml == 0 && layers > 0 : layers == 0 && ml > 0), "one side from the pointer's entry to the last frame: ", layers, " frames read the layers, ", ml, " the mL, of ", frames);
	}
}

// (the review) the lower pair's words stand on the pointer's side, whatever the pouring pair's reading: a pointer on the target pair's layers' column
TEST_CASE("bar target by side: at a person's pace, the target pair's words stand right of the layers' column when the pointer is there (Stage 1685)") {
	Pouring p;
	p.reach(850.0f, 900.0f, 0.6, 0.8); // (in the target pair, on its layers' column)
	const lab::DrawList &d = p.ui->draw();
	float x = -1.0f;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && c.first >= 0 && static_cast<size_t>(c.first) < d.text.size() && c.y >= kPourBelow && std::string(d.text.c_str() + c.first).find("% of") != std::string::npos) {
			x = c.x;
		}
	}
	CHECK_MESSAGE(x >= kLy + 28.0f, "the target pair's words are right of its layers' column: ", x);
}

// (Stage 1685, Judge) the unshifted stack: a press in the middle of the screen (850, 500) stands the gap centred on it, both pairs whole
TEST_CASE("bar target by side: at a person's pace, a press in the middle of the screen stands both pairs whole about it (Stage 1685)") {
	Pouring p;
	for (int k = 0; k < 22; ++k) {
		p.ui->pointer(p.x, p.y, false); // (let go, and press again where the screen is open: 22 frames on, the last pair of bars has gone from the screen [Stage 1830: a press on it, drawn as it goes, is at its height; at 3 frames the press at (850, 500) was on it])
		p.ui->frame(1.0 / 60.0);
		p.ui->draw();
	}
	p.x = 850.0f;
	p.y = 500.0f;
	p.reach(850.0f, 500.0f, 0.3, 0.2);
	p.reach(850.0f, 500.0f, 0.4, 0.6);
	const float col = 819.0f; // (the stack's mL column's line, from the press's x less half the pair's width)
	const std::vector<float> up = levels_between(*p.ui, col, 0.0f, 500.0f), down = levels_between(*p.ui, col, 500.0f, 5000.0f);
	REQUIRE_MESSAGE(!up.empty(), "a line in the pouring pair");
	REQUIRE_MESSAGE(!down.empty(), "a line in the target pair");
	CHECK_MESSAGE(up.front() >= 500.0f - 14.0f - 300.0f - 1.5f, "the pouring pair is under its top, whole: ", up.front());
	CHECK_MESSAGE(up.back() <= 500.0f - 14.0f + 1.6f, "the pouring pair ends a margin over the press: ", up.back());
	CHECK_MESSAGE(down.front() >= 500.0f + 14.0f - 1.6f, "the target pair starts a margin under the press: ", down.front());
	CHECK_MESSAGE(down.back() <= 500.0f + 14.0f + 300.0f + 1.6f, "the target pair is whole, as tall as the pouring pair: ", down.back());
}

TEST_CASE("bar target by side: at a person's pace, a pour aimed part way up a layer leaves that share of it, whenever the hand's pixel nudges the pointer, from the pour's start to its end (Stage 1693, Judge: the sweep)") {
	// the aim is what the player sees under the pointer when it last moved, (this layer, this share): the liquid pouring away does not change it,
	// a pixel's nudge moves it by a pixel's worth; the nudge at every twentieth frame of the pour and past it, each leaving what it should, 1 mL
	for (int kn = 0; kn <= 400; kn += 20) {
		CAPTURE(kn);
		Pouring p;
		const std::vector<double> before = layers_of(*p.ui, "beaker");
		REQUIRE(before.size() >= 2);
		const std::vector<float> bs = bounds_at(*p.ui, kLy);
		REQUIRE(bs.size() >= 2);
		const float mid = 0.5f * (bs.back() + kFoot); // (halfway up the bottom layer's slot: from the line above it to the bar's foot; the top line is the liquid's surface, which goes down as it pours)
		p.reach(850.0f, mid, 0.5, 0.3);
		for (int k = 0; k < 60 * 12; ++k) {
			p.y = mid + (k >= kn && k < kn + 2 ? 1.0f : 0.0f);
			p.frame();
		}
		const double want = 0.5 * before.back();
		CHECK_MESSAGE(std::fabs(held_by(*p.ui, "beaker") - want) < 1.0, "a nudge at frame ", kn, ": half the bottom layer, ", want, " mL, is left, not ", held_by(*p.ui, "beaker"));
	}
}

TEST_CASE("bar target by side: at a person's pace, a pointer coming late to the layers' column, the top layer having poured meanwhile, aims at what it sees: the line between the layers stands, and half the bottom layer is left (Stage 1693: a guard; main holds it too)") {
	Pouring p;
	const std::vector<float> first = bounds_at(*p.ui, kLy);
	REQUIRE(first.size() >= 2);
	const std::vector<double> before = layers_of(*p.ui, "beaker");
	// (Judge, 2026-12-28: the case tests what its name says: the pointer rests on the target until the beaker has visibly begun to pour, 5 mL
	// of it gone (where the case starts, not a limit; main's 120 frames at pace 1 poured nothing at all in them), leaves the column for a
	// moment, and comes back late)
	const double h0 = held_by(*p.ui, "beaker");
	for (int k = 0; k < 900 && held_by(*p.ui, "beaker") > h0 - 5.0; ++k) {
		p.frame();
	}
	REQUIRE_MESSAGE(held_by(*p.ui, "beaker") <= h0 - 5.0, "the pour began: 5 mL gone, ", h0, " mL held before and ", held_by(*p.ui, "beaker"), " after 900 frames");
	for (int k = 0; k < 60; ++k) { // (the pointer off the column)
		p.x = 760.0f;
		p.frame();
	}
	const std::vector<float> later = bounds_at(*p.ui, kLy);
	REQUIRE(later.size() == first.size());
	// (the boundary between the layers, the bottom layer's top, stands where it stood: the slots are as they were when the pour began; the
	// line at the liquid's surface goes down with it, a layer poured away leaving its slot as it was)
	CHECK_MESSAGE(std::fabs(later.back() - first.back()) < 0.6f, "the line between the layers stands where it stood: ", first.back(), ", ", later.back());
	const float mid = 0.5f * (later.back() + kFoot);
	p.reach(850.0f, mid, 0.5, 0.3);
	for (int k = 0; k < 60 * 12; ++k) {
		p.frame();
	}
	const double want = 0.5 * before.back();
	CHECK_MESSAGE(std::fabs(held_by(*p.ui, "beaker") - want) < 1.0, "half the bottom layer, ", want, " mL, is left, not ", held_by(*p.ui, "beaker"));
}

TEST_CASE("bar target by side: at a person's pace, a pointer coming late to the layers' column, a part of the top layer having poured meanwhile (Stage 1685), aims at what it sees: the line between the layers stands, and half the bottom layer is left (Stage 1685: the stacked pairs' own)") {
	Pouring p;
	const std::vector<float> first = bounds_at(*p.ui, kLy);
	REQUIRE(first.size() >= 2);
	const std::vector<double> before = layers_of(*p.ui, "beaker");
	// (the aim is on the mL side inside the top layer, 100 mL on its bar's scale; the pour begins after the bar's second and runs until a part of the
	// top layer has truly poured, by what the vessel holds)
	const double held0 = held_by(*p.ui, "beaker");
	REQUIRE(held0 > 150.0);
	p.reach(kMl - 20.0f, kFoot - 100.0f / 323.0f * 300.0f, 0.4, 0.2);
	int k = 0;
	for (; k < 60 * 20 && held_by(*p.ui, "beaker") > held0 - 8.0; ++k) {
		p.frame();
	}
	REQUIRE_MESSAGE(held_by(*p.ui, "beaker") <= held0 - 8.0, "part of the top layer has poured: held ", held_by(*p.ui, "beaker"), " of ", held0);
	// (then the pointer comes over to the layers' column, late)
	p.reach(850.0f, kFoot - 50.0f, 0.4, 0.3);
	const std::vector<float> later = bounds_at(*p.ui, kLy); // (the target stands in the bottom layer, off both lines: neither is hidden under it)
	CHECK_MESSAGE(later.size() == first.size(), "both lines stand, the surface's and the boundary's: ", later.size(), " against ", first.size());
	REQUIRE(!later.empty());
	// (the boundary between the layers, the bottom layer's top, stands where it stood: the slots are as they were when the pour began; the
	// line at the liquid's surface has gone down with what poured, a layer poured away leaving its slot as it was)
	CHECK_MESSAGE(std::fabs(later.back() - first.back()) < 0.6f, "the line between the layers stands where it stood: ", first.back(), ", ", later.back());
	CHECK_MESSAGE(later.front() > first.front() + 0.5f, "the surface's line has come down with what poured: ", first.front(), ", ", later.front());
	const float mid = 0.5f * (later.back() + kFoot);
	p.reach(850.0f, mid, 0.5, 0.3);
	for (int j = 0; j < 60 * 12; ++j) {
		p.frame();
	}
	const double want = 0.5 * before.back();
	CHECK_MESSAGE(std::fabs(held_by(*p.ui, "beaker") - want) < 1.0, "half the bottom layer, ", want, " mL, is left, not ", held_by(*p.ui, "beaker"));
}

TEST_CASE("bar target by side: at a person's pace, a true move of the pointer by four pixels either way, at any frame of the pour, leaves what it asked for by what has not yet poured, and the band is no step (Stage 1693, Judge: the sweep of a true move)") {
	// (down: four pixels lower, the aim half a pixel behind the pointer, 0.8 mL a pixel on this bar: less is left; up: more is left,
	// but what has poured cannot come back, so no more than the aim and no less than what is left of the pour by then) the figures by frame are
	// in the TDD (docs/TDD_1693_POUR_AIM_HELD.md)
	for (int kn = 0; kn <= 400; kn += 20) {
		for (const float dir : { 4.0f, -4.0f }) {
			CAPTURE(kn);
			CAPTURE(dir);
			Pouring p;
			const std::vector<double> before = layers_of(*p.ui, "beaker");
			REQUIRE(before.size() >= 2);
			const std::vector<float> bs = bounds_at(*p.ui, kLy);
			REQUIRE(bs.size() >= 2);
			const float mid = 0.5f * (bs.back() + kFoot); // (halfway up the bottom layer's slot: from the line above it to the bar's foot; the top line is the liquid's surface, which goes down as it pours)
			p.reach(850.0f, mid, 0.5, 0.3);
			for (int k = 0; k < 60 * 12; ++k) {
				p.y = mid + (k >= kn ? dir : 0.0f);
				p.frame();
			}
			const double want = 0.5 * before.back(), per_px = before.back() / 100.0, left = held_by(*p.ui, "beaker");
			MESSAGE("MOVE kn ", kn, " dir ", dir, " left ", left, " diff ", left - want);
			const double past = 3.5 * per_px; // (the aim half a pixel behind the pointer once it is out of the band)
			if (dir > 0.0f) {
				CHECK_MESSAGE(std::fabs(left - (want - past)) < 1.0, "a move down at frame ", kn, " leaves the aim, ", want - past, " mL: ", left);
			} else {
				CHECK_MESSAGE(left <= want + past + 1.0, "a move up at frame ", kn, " leaves no more than the aim: ", left, " of ", want + past); // (and the pour already past it cannot come back)
				CHECK_MESSAGE(left > want - 2.5, "a move up at frame ", kn, " leaves the pour short of empty: ", left, " of ", want);
			}
		}
	}
}

TEST_CASE("bar target by side: at a person's pace, a move of four pixels over eight frames moves the aim by no more than the pointer does a frame and a pixel, and a nudge after it is a pixel's worth (Stage 1693)") {
	for (const int kn : { 20, 100, 200 }) {
		CAPTURE(kn);
		Pouring p;
		const std::vector<double> before = layers_of(*p.ui, "beaker");
		const std::vector<float> bs = bounds_at(*p.ui, kLy);
		REQUIRE(bs.size() >= 2);
		const float mid = 0.5f * (bs.back() + kFoot);
		p.reach(850.0f, mid, 0.5, 0.3);
		float last = -1.0f, biggest = 0.0f, first_line = 0.0f;
		for (int k = 0; k < 60 * 6; ++k) {
			const float moved = k < kn ? 0.0f : std::min(4.0f, 4.0f * static_cast<float>(k - kn + 1) / 8.0f);
			p.y = mid + moved + (k >= kn + 40 && k < kn + 42 ? 1.0f : 0.0f); // (a pixel's nudge a moment after the move)
			p.frame();
			const std::vector<float> lv = levels_at(*p.ui, kLy);
			REQUIRE_MESSAGE(lv.size() == 1, "the target line is drawn at frame ", k);
			biggest = last >= 0.0f ? std::max(biggest, std::fabs(lv[0] - last)) : 0.0f;
			if (k == 0) {
				first_line = lv[0];
			}
			last = lv[0];
		}
		CHECK_MESSAGE(std::fabs(first_line - last) > 2.5f, "the line came along with the pointer's four pixels: ", first_line, " to ", last);
		CHECK_MESSAGE(biggest <= 1.0f, "no frame moves the target line by more than the pointer's own 0.5 px, a nudge's pixel at the most: ", biggest);
	}
}

TEST_CASE("bar target by side: at a person's pace, crossing from the layers' column to the mL column at one height mid-pour is a new aim, the band no hold on it (Stage 1693)") {
	Pouring p;
	const std::vector<float> bs = bounds_at(*p.ui, kLy);
	REQUIRE(bs.size() >= 2);
	const float mid = 0.5f * (bs.back() + kFoot);
	p.reach(850.0f, mid, 0.5, 0.3);
	for (int k = 0; k < 90; ++k) {
		p.frame();
	}
	CHECK_MESSAGE(says(*p.ui, "of the layer"), "the words are the layer's on the layers' column");
	p.x = 810.0f; // (the mL column, the same height)
	for (int k = 0; k < 20; ++k) {
		p.frame();
	}
	CHECK_MESSAGE(says(*p.ui, " mL left"), "the words are mL on the mL column");
	const std::vector<float> lv = levels_at(*p.ui, kMl);
	REQUIRE(lv.size() == 1);
	CHECK_MESSAGE(std::fabs(lv[0] - p.y) < 6.5f, "the line is at the pointer, within the marks' snap, on the mL column: ", lv[0], " against ", p.y);
}

TEST_CASE("bar target by side: at a person's pace, a hand that trembles by a pixel for a second in the pour's last second, never standing, leaves the aim where it was (Stage 1693)") {
	Pouring p;
	const std::vector<double> before = layers_of(*p.ui, "beaker");
	const std::vector<float> bs = bounds_at(*p.ui, kLy);
	REQUIRE(bs.size() >= 2);
	const float mid = 0.5f * (bs.back() + kFoot);
	p.reach(850.0f, mid, 0.5, 0.3);
	for (int k = 0; k < 60 * 12; ++k) {
		p.y = mid + (k >= 250 && k < 310 ? 0.3f + 0.6f * static_cast<float>(k % 2) : 0.0f); // (never still: a fraction of a pixel, then another)
		p.frame();
	}
	const double want = 0.5 * before.back();
	CHECK_MESSAGE(std::fabs(held_by(*p.ui, "beaker") - want) < 1.0, "half the bottom layer, ", want, " mL, is left, not ", held_by(*p.ui, "beaker"));
}

// (Stage 1709; the user, 2026-12-28 18:02Z: "I want you to guarantee full monotonicity ... moving the cursor in one direction may make the target
// line jump to the other direction") as the pointer goes away from the press, no line of the pair it drives goes back, and the other pair's goes the
// opposite way, no leap, read off the drawn lines at every frame
namespace {

struct Lines {
	float pour_ml = -1.0f, pour_ly = -1.0f, into_ml = -1.0f, into_ly = -1.0f;
};

Lines lines_of(lab::Ui &ui) {
	const auto one = [&](float col, float lo, float hi) {
		const std::vector<float> v = levels_between(ui, col, lo, hi);
		return v.empty() ? -1.0f : v.front();
	};
	return Lines{ one(kMl, 0.0f, kPourBelow), one(kLy, 0.0f, kPourBelow), one(kMl, kPourBelow, 5000.0f), one(kLy, kPourBelow, 5000.0f) };
}

// (a line locked onto a stop at what the vessel holds follows the liquid's own level as it drifts: evaporation, a drip too small to be a stream. The
// most a frame has moved such a line in these sweeps with no stream on the vessel is 0.14 px; BM1's step is this, measured, not chosen to fit)
constexpr float kLevelDrift = 0.2f;
constexpr float kCentre = 764.0f; // (the gap's centre: the press's height on the stack)

// a sweep of the pointer at `x`, from `y0` to `y1` by `step` px a frame; a turn is a fault where a line moves against the pointer's distance from the press.
// Returns the faults, each described
// the sweep ends where a pour begins (an aim that stood still its second pours, and the liquid falling pulls a line down to what is held: the pour's
// own cases below); `frames` counts the frames read
size_t judged_frames = 0; // (the pairs of frames of the last sweep BM1 compared: not the liquid's own motion, not a crossing's glide, a line found)
// the frames of a sweep, by BM1's frame: the pointer from y0 to y1 by `step` a frame, its side crossed every `cross_every` frames (0: never)
std::vector<lab::BarFrame> sweep_frames(Pouring &p, float x, float y0, float y1, float step, int cross_every = 0, int rest = 0, int ease_frames = static_cast<int>(lab::CROSSING_S * 60.0)) {
	std::vector<lab::BarFrame> out;
	p.reach(x, y0, 0.6, 0.5); // (the pointer comes to the start at a person's pace and rests: the lines are where the aim puts them)
	int since_pour = 9, after_cross = 99, n = 0;
	const float dir = y1 >= y0 ? 1.0f : -1.0f;
	for (float y = y0; (y1 - y) * dir > 0.0f;) {
		y += dir * step;
		p.y = y;
		if (cross_every > 0 && ++n % cross_every == 0) {
			p.x = p.x < 830.0f ? 850.0f : 810.0f; // (a side crossing: the hand moves over the press's centre line)
			after_cross = 0;
		}
		p.frame();
		bool poured = false; // (the liquid's own motion: a vessel's stream, its drips or its solid running; evaporation's drift is not one)
		for (const lab::ItemView &v : p.ui->lab().view().items) {
			poured = poured || v.pours_ml_s > 0.0 || v.drips_ml_s > 0.0 || v.pours_solid_ml_s > 0.0;
		}
		poured = poured && !p.ui->paused(); // (a held clock: a planned pour reads its rate and moves nothing)
		lab::BarFrame f;
		f.pointer_y = y;
		f.centre = kCentre;
		const Lines now = lines_of(*p.ui);
		f.line[0] = now.pour_ml, f.line[1] = now.pour_ly, f.line[2] = now.into_ml, f.line[3] = now.into_ly;
		f.liquid_moving = poured || since_pour < 3; // (a frame's liquid reaches the lines a frame or two on: the bars read the vessels as drawn)
		since_pour = poured ? 0 : since_pour + 1;
		f.crossing = after_cross < ease_frames; // (main's ease of a crossing, 0.25 s from the crossing frame: BM1 does not judge it)
		++after_cross;
		out.push_back(f);
	}
	for (int k = 0; k < rest; ++k) { // (the hand stops: the pointer rests, its lines go on closing what is left)
		p.frame();
		bool poured = false;
		for (const lab::ItemView &v : p.ui->lab().view().items) {
			poured = poured || v.pours_ml_s > 0.0 || v.drips_ml_s > 0.0 || v.pours_solid_ml_s > 0.0;
		}
		poured = poured && !p.ui->paused(); // (a held clock: a planned pour reads its rate and moves nothing)
		lab::BarFrame f;
		f.pointer_y = p.y;
		f.centre = kCentre;
		const Lines now = lines_of(*p.ui);
		f.line[0] = now.pour_ml, f.line[1] = now.pour_ly, f.line[2] = now.into_ml, f.line[3] = now.into_ly;
		f.liquid_moving = poured || since_pour < 3;
		since_pour = poured ? 0 : since_pour + 1;
		f.crossing = after_cross < ease_frames;
		++after_cross;
		out.push_back(f);
	}
	judged_frames = lab::judged_BM1(out);
	return out;
}

} // namespace

// (Stage 1709, the review's case, asked by Judge to be seen working) a hand that crosses from the mL column to the layers' column and goes on up 100 px at 2 px a
// frame: inside the 0.25 s after the crossing the lines glide (main's ease) so they differ from a hand that stood on the layers' side throughout, by more than
// 2 px at some height; from 0.25 s on every drawn line (both pairs, both columns) is where that hand's is. A control that agrees at once would be a blind case
TEST_CASE("bar target monotone: at a person's pace, a hand that crosses sides and goes on up: the lines glide in the 0.25 s, then are where a hand that stood on the layers' side puts them (Stage 1709)") {
	float most_inside = 0.0f, worst_after = 0.0f;
	for (const float y0 : { 420.0f, 520.0f, 600.0f, 680.0f, 730.0f, 745.0f, 800.0f, 900.0f }) {
		Pouring a(false, true), c(false, true);
		a.reach(810.0f, y0, 0.6, 0.5);
		c.reach(850.0f, y0, 0.6, 0.5);
		a.x = 850.0f; // (the crossing frame)
		float inside = 0.0f, after = 0.0f;
		for (int k = 0; k <= 70; ++k) {
			const float y = y0 - 2.0f * static_cast<float>(std::min(k, 50));
			a.y = y;
			c.y = y;
			a.frame();
			c.frame();
			const Lines la = lines_of(*a.ui), lc = lines_of(*c.ui);
			const float d = std::max({ std::fabs(la.pour_ml - lc.pour_ml), std::fabs(la.pour_ly - lc.pour_ly), std::fabs(la.into_ml - lc.into_ml), std::fabs(la.into_ly - lc.into_ly) });
			(k < 15 ? inside : after) = std::max(k < 15 ? inside : after, d);
		}
		MESSAGE("from y " << y0 << ": largest difference to the control inside the 0.25 s " << inside << " px, after it " << after << " px");
		most_inside = std::max(most_inside, inside);
		worst_after = std::max(worst_after, after);
	}
	CHECK_MESSAGE(most_inside > 2.0f, "no height shows the glide (largest ", most_inside, " px): the case would be blind");
	CHECK_MESSAGE(worst_after < 0.05f, "a line stood ", worst_after, " px from the control's after the glide");
}

TEST_CASE("bar target monotone: at a person's pace, a pointer sweeping the screen's height by a pixel a frame never turns a line of either pair back, on the pouring vessel's side of the press (Stage 1709)") {
	for (const float x : { 810.0f }) {
		for (const float step : { 1.0f, 0.5f, 0.25f }) {
			CAPTURE(x);
			CAPTURE(step);
			for (const std::pair<float, float> &run : { std::make_pair(kCentre, 60.0f), std::make_pair(kCentre, 1000.0f), std::make_pair(60.0f, kCentre), std::make_pair(1000.0f, kCentre), std::make_pair(60.0f, 1000.0f) }) {
				Pouring p(true, true); // (each run its own press, the lab's clock held: no liquid moves, every frame is the aim's)
				const std::vector<lab::BarFrame> frames = sweep_frames(p, x, run.first, run.second, step);
				CHECK_MESSAGE(lab::check_BM1(frames).empty(), lab::check_BM1(frames), " (run ", run.first, " to ", run.second, ", ", frames.size(), " frames)");
				MESSAGE("BM1 judged ", judged_frames, " of ", frames.size(), " frames, ", lab::faults_BM1(frames).size(), " turns");
				CHECK_MESSAGE(judged_frames * 10 >= frames.size() * 9, "BM1 judged only ", judged_frames, " of ", frames.size(), " frames (run ", run.first, " to ", run.second, ", step ", step, ")");
			}
		}
	}
}

TEST_CASE("bar target monotone: at a person's pace, a pointer sweeping the screen's height by a pixel a frame never turns a line of either pair back, on the target's side of the press (Stage 1709)") {
	for (const float x : { 850.0f }) {
		for (const float step : { 1.0f, 0.5f, 0.25f }) {
			CAPTURE(x);
			CAPTURE(step);
			for (const std::pair<float, float> &run : { std::make_pair(kCentre, 60.0f), std::make_pair(kCentre, 1000.0f), std::make_pair(60.0f, kCentre), std::make_pair(1000.0f, kCentre), std::make_pair(60.0f, 1000.0f) }) {
				Pouring p(true, true); // (each run its own press, the lab's clock held: no liquid moves, every frame is the aim's)
				const std::vector<lab::BarFrame> frames = sweep_frames(p, x, run.first, run.second, step);
				CHECK_MESSAGE(lab::check_BM1(frames).empty(), lab::check_BM1(frames), " (run ", run.first, " to ", run.second, ", ", frames.size(), " frames)");
				MESSAGE("BM1 judged ", judged_frames, " of ", frames.size(), " frames, ", lab::faults_BM1(frames).size(), " turns");
				CHECK_MESSAGE(judged_frames * 10 >= frames.size() * 9, "BM1 judged only ", judged_frames, " of ", frames.size(), " frames (run ", run.first, " to ", run.second, ", step ", step, ")");
			}
		}
	}
}

TEST_CASE("bar target monotone: at a person's pace, a pointer sweeping the screen's height and crossing the press's side every so often never turns a line back, slow (Stage 1709)") {
	for (const int every : { 40, 150 }) {
		for (const float step : { 1.0f, 0.5f }) {
			CAPTURE(every);
			CAPTURE(step);
			for (const std::pair<float, float> &run : { std::make_pair(kCentre, 60.0f), std::make_pair(kCentre, 1000.0f), std::make_pair(60.0f, 1000.0f), std::make_pair(1000.0f, 60.0f) }) {
				Pouring p(true, true);
				const std::vector<lab::BarFrame> frames = sweep_frames(p, 810.0f, run.first, run.second, step, every);
				CHECK_MESSAGE(lab::check_BM1(frames).empty(), lab::check_BM1(frames), " (run ", run.first, " to ", run.second, ")");
				MESSAGE("BM1 judged ", judged_frames, " of ", frames.size(), " frames (the 0.25 s after each crossing are not), ", lab::faults_BM1(frames).size(), " turns");
				CHECK_MESSAGE(judged_frames * 3 >= frames.size(), "BM1 judged only ", judged_frames, " of ", frames.size(), " frames");
			}
		}
	}
}

TEST_CASE("bar target monotone: at a person's pace, a pointer sweeping the screen's height and crossing the press's side every so often never turns a line back, quick (Stage 1709)") {
	for (const int every : { 97 }) {
		for (const float step : { 1.0f, 0.5f }) {
			CAPTURE(every);
			CAPTURE(step);
			for (const std::pair<float, float> &run : { std::make_pair(kCentre, 60.0f), std::make_pair(kCentre, 1000.0f), std::make_pair(60.0f, 1000.0f), std::make_pair(1000.0f, 60.0f) }) {
				Pouring p(true, true);
				const std::vector<lab::BarFrame> frames = sweep_frames(p, 810.0f, run.first, run.second, step, every);
				CHECK_MESSAGE(lab::check_BM1(frames).empty(), lab::check_BM1(frames), " (run ", run.first, " to ", run.second, ")");
				MESSAGE("BM1 judged ", judged_frames, " of ", frames.size(), " frames (the 0.25 s after each crossing are not), ", lab::faults_BM1(frames).size(), " turns");
				CHECK_MESSAGE(judged_frames * 3 >= frames.size(), "BM1 judged only ", judged_frames, " of ", frames.size(), " frames");
			}
		}
	}
}

TEST_CASE("bar target monotone: seeded random hands (the first six) that go one way for a while, then the other, crossing sides, never turn a line back (Stage 1709)") {
	std::mt19937 rng(1709);
	for (int hand = 0; hand < 6; ++hand) {
		Pouring p(true, true);
		std::vector<lab::BarFrame> frames;
		float y = 100.0f + static_cast<float>(rng() % 800);
		float x = (rng() % 2) ? 810.0f : 850.0f;
		p.reach(x, y, 0.6, 0.0);
		for (int leg = 0; leg < 6; ++leg) {
			const float to = 60.0f + static_cast<float>(rng() % 940), step = 0.25f * static_cast<float>(1 + rng() % 8);
			const int every = 30 + static_cast<int>(rng() % 120);
			const std::vector<lab::BarFrame> part = sweep_frames(p, x, y, to, step, every);
			// (a leg is one way: its frames are read alone, a turn of the hand between legs is not a turn of a line)
			CHECK_MESSAGE(lab::check_BM1(part).empty(), lab::check_BM1(part), " (hand ", hand, " leg ", leg, " from ", y, " to ", to, ")");
			MESSAGE("hand ", hand, " leg ", leg, ": BM1 judged ", judged_frames, " of ", part.size(), " frames (the 0.25 s after each crossing are not)");
			CHECK_MESSAGE((part.size() < 30 || judged_frames * 3 >= part.size()), "BM1 judged only ", judged_frames, " of ", part.size(), " frames");
			y = to;
			x = p.x;
		}
	}
}

TEST_CASE("bar target monotone: seeded random hands (six more) that go one way for a while, then the other, crossing sides, never turn a line back (Stage 1709)") {
	std::mt19937 rng(17091);
	for (int hand = 0; hand < 6; ++hand) {
		Pouring p(true, true);
		std::vector<lab::BarFrame> frames;
		float y = 100.0f + static_cast<float>(rng() % 800);
		float x = (rng() % 2) ? 810.0f : 850.0f;
		p.reach(x, y, 0.6, 0.0);
		for (int leg = 0; leg < 6; ++leg) {
			const float to = 60.0f + static_cast<float>(rng() % 940), step = 0.25f * static_cast<float>(1 + rng() % 8);
			const int every = 30 + static_cast<int>(rng() % 120);
			const std::vector<lab::BarFrame> part = sweep_frames(p, x, y, to, step, every);
			// (a leg is one way: its frames are read alone, a turn of the hand between legs is not a turn of a line)
			CHECK_MESSAGE(lab::check_BM1(part).empty(), lab::check_BM1(part), " (hand ", hand, " leg ", leg, " from ", y, " to ", to, ")");
			MESSAGE("hand ", hand, " leg ", leg, ": BM1 judged ", judged_frames, " of ", part.size(), " frames (the 0.25 s after each crossing are not)");
			CHECK_MESSAGE((part.size() < 30 || judged_frames * 3 >= part.size()), "BM1 judged only ", judged_frames, " of ", part.size(), " frames");
			y = to;
			x = p.x;
		}
	}
}

TEST_CASE("bar target monotone: at a person's pace, with the lab's clock running, a sweep above the press's centre up and down never turns a line back at the liquid's own drift (Stage 1709)") {
	// (evaporation moves a held line by up to 0.14 px a frame with no pointer; kLevelDrift = 0.2 px was set after those numbers, for this case alone: the strict ones, eps 1e-4, hold the clock)
	for (const std::pair<float, float> &run : { std::make_pair(kCentre, 60.0f), std::make_pair(60.0f, kCentre) }) {
		Pouring p(true, false);
		const std::vector<lab::BarFrame> frames = sweep_frames(p, 810.0f, run.first, run.second, 1.0f);
		CHECK_MESSAGE(lab::check_BM1(frames, kLevelDrift).empty(), lab::check_BM1(frames, kLevelDrift), " (run ", run.first, " to ", run.second, ")");
		MESSAGE("BM1 clock running: judged ", judged_frames, " of ", frames.size(), " frames, ", lab::faults_BM1(frames, kLevelDrift).size(), " turns at ", kLevelDrift, " px, ", lab::faults_BM1(frames).size(), " at 1e-4");
		CHECK_MESSAGE(judged_frames * 10 >= frames.size() * 9, "judged only ", judged_frames, " of ", frames.size());
	}
}

TEST_CASE("bar target monotone: at a person's pace, a film of 1 mL on top, the pointer above the liquid on either side reads none and pours nothing: the bar's top end is never dropped for the film's boundary (Stage 1709)") {
	for (const float x : { 810.0f, 850.0f }) {
		CAPTURE(x);
		Pouring p(true, false, true);
		const double held = held_by(*p.ui, "beaker");
		REQUIRE(layers_of(*p.ui, "beaker").size() == 2);
		REQUIRE_MESSAGE(layers_of(*p.ui, "beaker").front() < 2.0, "a film on top: " << layers_of(*p.ui, "beaker").front() << " mL");
		p.reach(x, 470.0f, 0.5, 6.0); // (above the liquid's surface, in the bar's top)
		CHECK_MESSAGE(held_by(*p.ui, "beaker") > held - 0.05, "nothing pours, the film neither: ", held, " then ", held_by(*p.ui, "beaker"));
	}
}

// BM1's self-test: it fires on a line turned back (either pair), does not judge the 0.25 s after a crossing, and holds a steady trace
TEST_CASE("bar target monotone: BM1 fires on a line that turns back, passes over the frames of a crossing's glide, and holds a steady sweep (Stage 1709)") {
	std::vector<lab::BarFrame> steady;
	for (int k = 0; k < 20; ++k) {
		lab::BarFrame f;
		f.centre = 764.0f;
		f.pointer_y = 700.0f - static_cast<float>(k); // (away from the press)
		f.line[0] = 600.0f - 0.5f * static_cast<float>(k); // (the pouring pair's lines go up)
		f.line[2] = 900.0f + 0.5f * static_cast<float>(k); // (the target's down)
		steady.push_back(f);
	}
	CHECK(lab::check_BM1(steady).empty());
	std::vector<lab::BarFrame> turned = steady;
	turned[10].line[0] = turned[9].line[0] + 3.0f; // (the pouring pair's line down, the pointer going away)
	CHECK(lab::check_BM1(turned).rfind("BM1", 0) == 0);
	std::vector<lab::BarFrame> other = steady;
	other[7].line[2] = other[6].line[2] - 2.0f; // (the target's line up)
	CHECK(lab::check_BM1(other).rfind("BM1", 0) == 0);
	std::vector<lab::BarFrame> glide = turned; // (the same turn, in the frames of a crossing's glide: not judged)
	for (size_t k = 8; k <= 11; ++k) {
		glide[k].crossing = true;
	}
	CHECK(lab::check_BM1(glide).empty());
}

// (Stage 1736; the user, 2026-12-28 18:24Z and 18:29Z "I like rail option A") a pour's four rails: one per bar column, on its outer side, each
// a strip of colour from the least that can be poured to the most, in the regions the pure function gives; read off the drawn rectangles
namespace {

struct RailRect {
	float y0, y1;
	uint32_t colour;
};

std::vector<RailRect> rail_at(lab::Ui &ui, float x, float lo, float hi) {
	std::vector<RailRect> out;
	for (const lab::DrawCommand &c : ui.draw().commands) {
		const uint32_t rgb = c.color | 0xffu; // (a pour's veil cuts the rails' alpha while liquid moves: matched by their colour)
		const bool tint = rgb == 0x3cc060ffu || rgb == 0xf0d428ffu || rgb == 0xf05a5aff;
		if (c.type == lab::DrawCommand::Rect && tint && std::fabs(c.w - 6.0f) < 0.01f && std::fabs(c.x - x) < 0.6f && c.y >= lo - 12.0f && c.y + c.h <= hi + 12.0f) {
			out.push_back(RailRect{ c.y, c.y + c.h, rgb });
		}
	}
	std::sort(out.begin(), out.end(), [](const RailRect &a, const RailRect &b) { return a.y0 < b.y0; });
	return out;
}

// (Stage 1736) the mL rails' x: the leftmost tinted 6-wide rects, waited for up to 6 s of frames (the bar shows once the vessel has tilted: on a
// runner's slower clock the press had not got there when the fixture returned)
float mL_rails_x(Pouring &p) {
	for (int k = 0; k < 60 * 6; ++k) {
		float rx = 1e9f;
		for (const lab::DrawCommand &c : p.ui->draw().commands) {
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 6.0f) < 0.01f && ((c.color | 0xffu) == 0x3cc060ffu || (c.color | 0xffu) == 0xf0d428ffu || (c.color | 0xffu) == 0xf05a5aff)) {
				rx = std::min(rx, c.x);
			}
		}
		if (rx < 1e8f) {
			return rx;
		}
		p.frame();
	}
	return 1e9f;
}

} // namespace

TEST_CASE("pour rails: each of the four bars has its rail on its outer side, its colours run unbroken from one end to the other with a pixel at most between them (Stage 1736)") {
	Pouring p(true, true);
	p.reach(880.0f, 600.0f, 0.3, 0.3);
	const float ml_x = kMl - 9.0f, ly_x = kLy + 29.0f; // (the mL column's left, the layers' column's right)
	for (const float x : { ml_x, ly_x }) {
		for (const bool upper : { true, false }) {
			const std::vector<RailRect> rail = rail_at(*p.ui, x, upper ? 0.0f : kPourBelow, upper ? kPourBelow : 5000.0f);
			REQUIRE_MESSAGE(!rail.empty(), "a rail at x ", x, upper ? " above" : " below", " the press");
			for (size_t k = 1; k < rail.size(); ++k) {
				CHECK_MESSAGE(rail[k].y0 - rail[k - 1].y1 <= 2.01f, "no gap over two pixels between colours at ", rail[k].y0, ": ", rail[k].y0 - rail[k - 1].y1);
				CHECK_MESSAGE(rail[k].colour != rail[k - 1].colour, "a colour is one strip");
			}
		}
	}
	// the target's: green nearest the foot (the least poured), red the farthest (the pouring pair's runs the other way)
	const std::vector<RailRect> into = rail_at(*p.ui, ml_x, kPourBelow, 5000.0f), pour = rail_at(*p.ui, ml_x, 0.0f, kPourBelow);
	CHECK_MESSAGE(into.back().colour == 0x3cc060ffu, "the target's green lies lowest, at its foot side");
	CHECK_MESSAGE(pour.front().colour == 0x3cc060ffu, "the pouring bar's green lies highest, at its top");
}

// (Stage 1736) a real pour aimed just inside each edge of the pouring bar's rail ends as its colour says, in true mL: green at or under the
// target's maximum mark's true volume with nothing spilled, yellow over it with nothing spilled, red with something spilled
TEST_CASE("pour rails: a real pour aimed just inside each region of the pouring rail ends as its colour says, in true mL (Stage 1736)") {
	for (int region = 0; region < 6; ++region) {
		Pouring p(true, false, false, true);
		const float rx = mL_rails_x(p); // (this bench has its pair elsewhere than the others')
		// (the pouring pair's rail: the first run of strips from the top, a gap over 2 px ends it; where the target's begins depends on the layout)
		std::vector<RailRect> rail;
		for (const RailRect &r : rail_at(*p.ui, rx, 0.0f, 5000.0f)) {
			if (rail.empty() || r.y0 - rail.back().y1 <= 2.01f) {
				rail.push_back(r);
			} else {
				break;
			}
		}
		REQUIRE_MESSAGE(rail.size() >= 2, "the pouring bar's rail has regions: ", rail.size(), " strips, the rails' x ", rx);
		const double into0 = held_by(*p.ui, "green");
		const double from0 = held_by(*p.ui, "beaker");
		// (green: nearest the top; its low end, then each next strip's two ends, a pixel inside)
		std::vector<std::pair<float, uint32_t>> aims;
		for (const RailRect &r : rail) {
			aims.push_back({ r.y0 + 1.5f, r.colour });
			aims.push_back({ r.y1 - 1.5f, r.colour });
		}
		REQUIRE(static_cast<size_t>(region) < aims.size());
		const std::pair<float, uint32_t> aim = aims[static_cast<size_t>(region)];
		p.reach(rx + 18.0f, aim.first, 0.5, 0.3);
		for (int k = 0; k < 60 * 20; ++k) {
			p.frame();
		}
		const double poured = from0 - held_by(*p.ui, "beaker"), gained = held_by(*p.ui, "green") - into0, spilled = poured - gained;
		INFO("region ", region, " aim y ", aim.first, " colour ", aim.second, ": poured ", poured, " gained ", gained, " spilled ", spilled, " into0 ", into0);
		// (a rail's last pixel is 1.1 mL: a pour aimed 1.5 px inside a strip ends in it, at its colour's word. The red's start is not held to a
		// spill: the liquid heaps some 15 mL over the glass's brim before it runs over, older than this stage; the red's far end spills)
		// (the target's maximum mark stands at its TRUE place, the nominal volume over the vessel's own print scale (Stage 345), which is not
		// the pouring vessel's: the green ends there, the yellow begins there, a few mL either way for the pixels aimed inside)
		const lab::LabView view = p.ui->lab().view();
		const lab::ItemView *into_v = lab::item_of(view, "green"), *from_v = lab::item_of(view, "beaker");
		REQUIRE((into_v != nullptr && from_v != nullptr));
		REQUIRE_MESSAGE(std::fabs(into_v->print_scale - 1.0) > 0.015, "the target's print is off by over 1.5 %, or this test cannot tell true marks from printed ones: ", into_v->print_scale);
		const double mark_true = 250.0 / into_v->print_scale, total = into0 + gained;
		if (region == 1) {
			CHECK_MESSAGE((total <= mark_true + 0.5 && total >= mark_true - 3.0), "the green ends at the mark's true volume ", mark_true, " (print scale ", into_v->print_scale, ", the pouring vessel's ", from_v->print_scale, "): ", total);
		}
		if (region == 2) {
			CHECK_MESSAGE((total >= mark_true - 0.5 && total <= mark_true + 3.0), "the yellow begins at the mark's true volume ", mark_true, ": ", total);
		}
		const bool red_start = region == 4;
		if (aim.second == 0xf05a5affu) {
			CHECK((red_start || spilled > 0.2));
		} else {
			CHECK(spilled < 0.2);
		}
	}
}

// (Stage 1736) both lines of the mL column take their region's colour from the first frame of the aim, with the pour not begun (the clock held: the
// hand waits) and again as it pours: the line's drawn colour is the colour of the rail's strip at its height
namespace {

void lines_take_the_rails_colour(const bool pours) {
	Pouring p(true, !pours, false, true);
	const float ml_x = mL_rails_x(p); // (this bench has its pair elsewhere than the others')
	const float kMlHere = ml_x + 9.0f;
	size_t judged = 0;
	std::set<uint32_t> seen_colours;
	size_t judged_first = 0;
	for (const float aim : { 0.9f, 0.6f, 0.3f }) { // (low in the target's rail to high: 0.9 is near the rail's top, its red or yellow, 0.3 near its green, as the bench's pair allows)
		const std::vector<RailRect> into = rail_at(*p.ui, ml_x, 780.0f, 5000.0f);
		REQUIRE(!into.empty());
		const float y = into.back().y1 - aim * (into.back().y1 - into.front().y0);
		p.reach(kMlHere + 6.0f, y, 0.4, 0.3);
		if (pours) { // (held on until liquid has left the vessel poured from: the pour runs, not the hand's wait)
			const double held = held_by(*p.ui, "beaker");
			for (int k = 0; k < (aim > 0.8f ? 600 : 20) && held_by(*p.ui, "beaker") >= held - 0.2; ++k) {
				p.frame();
			}
			if (aim > 0.8f) { // (the first aim: the pour must run; the later ones are held under STILL_S, so they wait)
				REQUIRE_MESSAGE(held_by(*p.ui, "beaker") < held - 0.2, "the pour runs at aim ", aim, ": held ", held, ", now ", held_by(*p.ui, "beaker"));
			}
		}
		const std::vector<RailRect> rails = rail_at(*p.ui, ml_x, 0.0f, 5000.0f);
		for (const lab::DrawCommand &c : p.ui->draw().commands) {
			if (c.type != lab::DrawCommand::Rect || std::fabs(c.w - 26.0f) > 0.01f || c.h < 0.9f || c.h > 1.1f || std::fabs(c.x - (kMlHere + 1.0f)) > 1.5f) {
				continue;
			}
			for (const RailRect &r : rails) {
				if (c.y + 0.5f > r.y0 + 0.5f && c.y + 0.5f < r.y1 - 0.5f && ((c.color | 0xffu) == 0x3cc060ffu || (c.color | 0xffu) == 0xf0d428ffu || (c.color | 0xffu) == 0xf05a5aff || (c.color | 0xffu) == 0x78c88cff || (c.color | 0xffu) == 0xe0a040ff)) {
					const int al = static_cast<int>(c.color & 0xffu); // (Stage 1757: the alpha its own check: a stream running, a quarter; waiting, the nearest whole or the others half)
					CHECK_MESSAGE((std::abs(al - 64) <= 2 || std::abs(al - 255) <= 2 || std::abs(al - 128) <= 2), (pours ? "pouring" : "waiting"), ": the line's alpha ", al);
					CHECK_MESSAGE((c.color | 0xffu) == r.colour, (pours ? "pouring" : "waiting"), ": the line at y ", c.y, " is ", c.color, ", its rail's strip ", r.colour);
					seen_colours.insert(c.color | 0xffu);
					++judged;
					judged_first += aim > 0.8f ? 1 : 0;
				}
			}
		}
	}
	CHECK_MESSAGE(judged >= 4, "lines judged: ", judged);
	CHECK_MESSAGE(judged_first >= 2, "at the first aim (the pour running when it pours) both lines of the mL column wear a region's colour: ", judged_first);
	CHECK_MESSAGE(seen_colours.size() >= 2, "more than one region's colour was seen: ", seen_colours.size());
}

} // namespace

TEST_CASE("pour rails: both lines take their region's colour as the aim waits, before any liquid moves (Stage 1736)") {
	lines_take_the_rails_colour(false);
}

TEST_CASE("pour rails: both lines take their region's colour as it pours (Stage 1736)") {
	lines_take_the_rails_colour(true);
}

// (Stage 1736) a rail stands beside its bar: no target line (28 wide) and no boundary line (26 wide) of either column crosses it, whatever the
// aim, with the pointer on either column
TEST_CASE("pour rails: no line of the bars crosses a rail, at any aim on either column (Stage 1736)") {
	Pouring p(true, true, false, true);
	for (const float x : { 810.0f, 850.0f }) {
		for (float y = 560.0f; y <= 760.0f; y += 40.0f) {
			p.reach(x, y, 0.2, 0.1);
			const lab::DrawList &list = p.ui->draw();
			std::vector<const lab::DrawCommand *> rails, lines;
			for (const lab::DrawCommand &c : list.commands) {
				if (c.type != lab::DrawCommand::Rect) {
					continue;
				}
				if (std::fabs(c.w - 6.0f) < 0.01f && ((c.color | 0xffu) == 0x3cc060ffu || (c.color | 0xffu) == 0xf0d428ffu || (c.color | 0xffu) == 0xf05a5aff)) {
					rails.push_back(&c);
				} else if ((std::fabs(c.w - 26.0f) < 0.01f || std::fabs(c.w - 28.0f) < 0.01f) && c.h <= 3.01f) {
					lines.push_back(&c);
				}
			}
			for (const lab::DrawCommand *r : rails) {
				for (const lab::DrawCommand *l : lines) {
					const bool over = r->x < l->x + l->w && l->x < r->x + r->w && r->y < l->y + l->h && l->y < r->y + r->h;
					CHECK_MESSAGE(!over, "a line at (", l->x, ", ", l->y, ") crosses a rail at (", r->x, ", ", r->y, ")");
				}
			}
		}
	}
}

// (Stage 1736, Judge 2026-12-29) ONE sweep: every pair of a short list of vessels, at the zooms fit, 1x, 2x, 4x. The rails' strips stand at
// the volumes `pour_range` gives, within a pixel, by their bar's own map; no strip over another or the bar; a drop level with its end; no word
// over a rail or a drop; nothing drawn where the range is empty. A rail the screen's edge cuts off (the bar runs off it) is counted and printed.
namespace {

struct Vess {
	const char *kind;
	double ml;
};

std::string sweep_bench(const Vess &src, const Vess &dst) {
	nlohmann::json j = nlohmann::json::parse(pupil::read("data/benches/layers.json"));
	const std::function<void(nlohmann::json &)> walk = [&](nlohmann::json &o) {
		if (o.is_object()) {
			if (o.contains("id") && o["id"] == "beaker") {
				o["glassware"] = src.kind;
				o["volume_ml"] = src.ml;
				o["wall_g"] = std::max(5.0, 80.0 * std::cbrt(src.ml / 250.0));
				const double k = src.ml / 250.0; // (its two layers: a quarter of its volume each)
				o["layers"] = nlohmann::json::array({ { { "water", { { "g", 40.0 * k } } }, { "nickel_sulfate_aq", { { "mol", 0.032 * k } } } }, { { "water", { { "g", 40.0 * k } } }, { "copper_sulfate_aq", { { "mol", 0.056 * k } } } } });
			} else if (o.contains("id") && o["id"] == "green") {
				o["glassware"] = dst.kind;
				o["volume_ml"] = dst.ml;
				o["wall_g"] = std::max(5.0, 80.0 * std::cbrt(dst.ml / 250.0));
				const double k = dst.ml / 250.0; // (a third full)
				o["contents"] = { { "water", { { "g", 70.0 * k } } }, { "nickel_sulfate_aq", { { "mol", 0.05 * k } } } };
			}
			for (auto &kv : o.items()) {
				walk(kv.value());
			}
		} else if (o.is_array()) {
			for (auto &v : o) {
				walk(v);
			}
		}
	};
	walk(j);
	return j.dump();
}

std::string draw_text(const lab::DrawList &d, const lab::DrawCommand &c) {
	return std::string(d.text.c_str() + c.first);
}

} // namespace

namespace {

void sweep_at(const float zoom) {
	const std::vector<Vess> list = { { "test_tube", 18 }, { "beaker", 50 }, { "beaker", 2000 }, { "conical_flask", 250 }, { "bottle", 500 }, { "round_flask", 250 }, { "volumetric_flask", 250 } };
	int no_marks = 0, drops = 0, built = 0, off_screen = 0, with_rails = 0, cut_rails = 0, edges = 0, yellow_pairs = 0;
	for (const Vess &src : list) {
		for (const Vess &dst : list) {
			const std::string bench = sweep_bench(src, dst);
			{
				Pouring p(false, true, false, false, &bench, zoom);
				if (p.off_screen) {
					++off_screen;
					continue;
				}
				++built;
				const lab::LabView view = p.ui->lab().view();
				const lab::ItemView *into_v = lab::item_of(view, "green"), *from_v = lab::item_of(view, "beaker");
				REQUIRE((into_v != nullptr && from_v != nullptr));
				for (int k = 0; k < 20; ++k) {
					p.frame();
				}
				const std::string name = std::string(src.kind) + " " + std::to_string(static_cast<int>(src.ml)) + " -> " + dst.kind + " " + std::to_string(static_cast<int>(dst.ml)) + " at zoom " + std::to_string(zoom);
				INFO(name);
				const lab::DrawList &d = p.ui->draw();
				// the rails: tinted 6-wide rects, grouped by x
				std::map<int, std::vector<RailRect>> by_x;
				std::vector<lab::DrawCommand> rects;
				for (const lab::DrawCommand &c : d.commands) {
					if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 6.0f) < 0.01f && ((c.color | 0xffu) == 0x3cc060ffu || (c.color | 0xffu) == 0xf0d428ffu || (c.color | 0xffu) == 0xf05a5aff)) {
						by_x[static_cast<int>(std::lround(c.x * 4.0f))].push_back(RailRect{ c.y, c.y + c.h, c.color | 0xffu });
						CHECK_MESSAGE((std::abs(static_cast<int>(c.color & 0xffu) - 255) <= 2 || std::abs(static_cast<int>(c.color & 0xffu) - 128) <= 2), "(Stage 1757) at rest a rail is whole (the nearest bar) or half: alpha ", c.color & 0xffu);
						rects.push_back(c);
					}
				}
				CHECK_MESSAGE(std::any_of(rects.begin(), rects.end(), [](const lab::DrawCommand &r) { return (r.color & 0xffu) >= 253u; }), "(Stage 1757) at rest the nearest bar's rail is whole (", name, ")");
				if (by_x.empty()) {
					// nothing drawn where the range is empty: no drop of the rails' white either
					continue;
				}
				++with_rails;
				// a target with no top graduation: the green runs to the brim, no yellow anywhere
				if (lab::glass::find(dst.kind, dst.ml)->marks.empty() && !lab::glass::find(dst.kind, dst.ml)->mark) {
					for (const lab::DrawCommand &r : rects) {
						CHECK_MESSAGE((r.color | 0xffu) != 0xf0d428ffu, "no yellow where the target has no printed marks (", name, ")");
					}
					++no_marks;
				}
				for (auto &kv : by_x) {
					std::vector<RailRect> &rail = kv.second;
					std::sort(rail.begin(), rail.end(), [](const RailRect &a, const RailRect &b) { return a.y0 < b.y0; });
					for (size_t k = 1; k < rail.size(); ++k) {
						CHECK_MESSAGE(rail[k].y0 >= rail[k - 1].y1 - 0.01f, "no strip over another at ", rail[k].y0, " (", name, ")");
						if (rail[k].y0 - rail[k - 1].y1 <= 2.01f) { // (touching strips: one rail; a gap wider, the next pair's rail)
							CHECK_MESSAGE(rail[k].colour != rail[k - 1].colour, "a colour is one strip (", name, ")");
						}
					}
					for (const RailRect &r : rail) {
						CHECK_MESSAGE(r.y1 > r.y0, "a strip has height (", name, ")");
					}
					if (rail.front().y0 < -1.0f || rail.back().y1 > 1081.0f) {
						++cut_rails; // (the bar runs off the screen's edge: counted, printed below)
					}
				}
				// the mL rails' edges at `pour_range`'s volumes, by their bar's own map (linear in true mL over the vessel's brim, 300 px)
				{
					const int lx = by_x.begin()->first; // (the leftmost rails: the mL column's, the pouring pair's above, the target's below)
					std::vector<RailRect> rail = by_x.begin()->second;
					const float rx = static_cast<float>(lx) / 4.0f;
					std::vector<std::vector<RailRect>> runs;
					for (const RailRect &r : rail) {
						if (runs.empty() || r.y0 - runs.back().back().y1 > 2.01f) {
							runs.emplace_back();
						}
						runs.back().push_back(r);
					}
					REQUIRE_MESSAGE(runs.size() <= 2, "at most a rail a pair (", name, ")");
					const double from0 = held_by(*p.ui, "beaker"), into0 = held_by(*p.ui, "green");
					const lab::glass::Vessel *gs = lab::glass::find(src.kind, src.ml), *gd = lab::glass::find(dst.kind, dst.ml);
					REQUIRE((gs != nullptr && gd != nullptr));
					const double mark = (!gd->marks.empty() || gd->mark) && gd->nominal_ml > 0.0 ? gd->nominal_ml / into_v->print_scale : 0.0;
					const lab::PourRange pr = lab::pour_range(from0, into0, mark, gd->capacity(), 0.05);
					// (the column's foot: the 28-wide bed drawn beside the rail)
					for (size_t which = 0; which < runs.size(); ++which) {
						const bool pours = which == 0 && runs.size() == 2;
						float foot = -1.0f; // (the column's foot: the 28-wide, 3 high cap under the run, the nearest)
						for (const lab::DrawCommand &c : d.commands) {
							if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 28.0f) < 0.01f && std::fabs(c.h - 3.0f) < 0.01f && std::fabs(c.x - (rx + 8.0f)) < 0.6f && c.y + 1.5f >= runs[which].back().y1 - 1.0f && (foot < 0.0f || c.y + 1.5f < foot)) {
								foot = c.y + 1.5f;
							}
						}
						if (foot < 0.0f) {
							continue; // (a column the rail's own run does not match)
						}
						const double cap = pours ? gs->capacity() : gd->capacity();
						// (the bar's height: the screen shortens a bar to fit, so it is read from the rail's own length over the range it stands for, red's stub apart)
						const bool stub = !pours && into0 + pr.most > cap;
						const float span = runs[which].back().y1 - runs[which].front().y0 + (stub ? 1.0f - 10.0f : 2.0f); // (a rail's ends are a pixel inside its bar's, the stub's apart)
						const float px = span / static_cast<float>((pr.most - pr.least) / cap);
						const auto y_of = [&](double ml) { return foot - static_cast<float>(ml / cap) * px; };
						for (size_t k = 1; k < runs[which].size(); ++k) {
							const float edge = 0.5f * (runs[which][k].y0 + runs[which][k - 1].y1);
							const uint32_t first = pours ? runs[which][k - 1].colour : runs[which][k].colour; // (the pouring bar's green at its top, the target's at its foot)
							const double edge_p = first == 0x3cc060ffu ? pr.green_end : pr.yellow_end;
							++edges;
							yellow_pairs += edge_p == pr.yellow_end ? 1 : 0;
							const float want = pours ? y_of(from0 - edge_p) : y_of(into0 + edge_p);
							CHECK_MESSAGE(std::fabs(edge - want) <= 1.5f, "a ", pours ? "pouring" : "target", " rail's edge at ", edge, " stands where pour_range says, ", want, " (", name, ")");
						}
					}
				}
				// each drop stands level with an end of a strip (its tip or its belly on the end's line)
				for (const lab::DrawCommand &c : d.commands) {
					if (c.type == lab::DrawCommand::Polygon && c.count == 3 && (c.color | 0xffu) == 0xecf0f6ffu) {
						const float level = d.points[static_cast<size_t>(c.first) * 2u + 1u], dx = d.points[static_cast<size_t>(c.first) * 2u];
						bool beside = false; // (a drop beside a rail's outer side, within its length)
						for (const lab::DrawCommand &r : rects) {
							beside = beside || ((dx > r.x - 40.0f && dx < r.x + r.w + 40.0f) && level >= r.y - 2.0f && level <= r.y + r.h + 2.0f);
						}
						if (!beside) {
							continue;
						}
						bool at_end = false;
						for (const lab::DrawCommand &r : rects) {
							for (const float end : { r.y, r.y + r.h }) { // (the drop, 12.4 px from its tip to its belly, lies against the end's line: the line at its tip or at its belly)
								at_end = at_end || std::fabs(end - level) <= 1.6f || std::fabs(end - (level + 12.4f)) <= 1.6f;
							}
						}
						CHECK_MESSAGE(at_end, "a drop at ", level, " is level with an end (", name, ")");
						++drops;
					}
				}
				// no word starts over a rail
				for (const lab::DrawCommand &c : d.commands) {
					if (c.type != lab::DrawCommand::Text) {
						continue;
					}
					const std::string words = draw_text(d, c);
					const float w = 0.5f * c.h * static_cast<float>(words.size());
					for (const lab::DrawCommand &r : rects) {
						const bool across = c.x < r.x + r.w && c.x + w > r.x && c.y - c.h < r.y + r.h && c.y > r.y;
						CHECK_MESSAGE(!(across && c.type == lab::DrawCommand::Text && c.width < 3.0f && words.size() > 2 && words.find("mL") != std::string::npos), "words '", words, "' stand over a rail (", name, ")");
					}
				}
			}
		}
	}
	MESSAGE("pour rails sweep: built ", built, ", a vessel off the screen at its zoom ", off_screen, ", with rails ", with_rails, ", rails running off the screen's edge ", cut_rails, ", targets with no marks ", no_marks, ", drops ", drops, ", edges held to pour_range ", edges, " (", yellow_pairs, " of them yellow's)");
	CHECK_MESSAGE(edges >= 15, "the rails' edges were checked: ", edges);
	CHECK_MESSAGE(built >= 49, "the pairs at fit were all built: ", built);
	CHECK_MESSAGE(with_rails == built, "every pair of the bench has rails (each can pour something): ", with_rails, " of ", built);
}

} // namespace

TEST_CASE("pour rails: every pair of seven vessels has its rails right at fit (Stage 1736)") {
	sweep_at(0.0f);
}

TEST_CASE("pour rails: every pair of seven vessels has its rails right at 1x (Stage 1736)") {
	sweep_at(1.0f);
}

TEST_CASE("pour rails: every pair of seven vessels has its rails right at 2x (Stage 1736)") {
	sweep_at(2.0f);
}

TEST_CASE("pour rails: every pair of seven vessels has its rails right at 4x (Stage 1736)") {
	sweep_at(4.0f);
}

// (Stage 1736, Judge) the layers column is held to the mL column without its map: aim the target's line at each edge between strips of the mL rail and
// the line drawn in the layers column stands at the same edge of the layers' rail, within 1.5 px (what a player reads for "how much of this layer")
TEST_CASE("pour rails: aimed at an edge of the mL rail, the target's line in the layers column stands at that edge of the layers' rail (Stage 1736)") {
	const std::vector<std::pair<Vess, Vess>> pairs = { { { "conical_flask", 250 }, { "beaker", 50 } }, { { "bottle", 500 }, { "conical_flask", 250 } }, { { "beaker", 2000 }, { "bottle", 500 } }, { { "beaker", 50 }, { "beaker", 250 } } };
	int held = 0;
	for (const auto &pr : pairs) {
		const std::string bench = sweep_bench(pr.first, pr.second);
		Pouring p(false, true, false, false, &bench, 0.0f);
		REQUIRE(!p.off_screen);
		for (int k = 0; k < 10; ++k) {
			p.frame();
		}
		float rx = 1e9f, lx = -1e9f;
		for (const lab::DrawCommand &c : p.ui->draw().commands) {
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 6.0f) < 0.01f && ((c.color | 0xffu) == 0x3cc060ffu || (c.color | 0xffu) == 0xf0d428ffu || (c.color | 0xffu) == 0xf05a5aff)) {
				rx = std::min(rx, c.x);
				lx = std::max(lx, c.x);
			}
		}
		const auto target_run = [&](float x) { // (the lowest rail of the group at x: the target pair's)
			std::vector<RailRect> all = rail_at(*p.ui, x, 0.0f, 5000.0f), run;
			for (const RailRect &r : all) {
				if (!run.empty() && r.y0 - run.back().y1 > 2.01f) {
					run.clear();
				}
				run.push_back(r);
			}
			return run;
		};
		const std::vector<RailRect> ml = target_run(rx);
		for (size_t k = 1; k < ml.size(); ++k) {
			const float edge = 0.5f * (ml[k].y0 + ml[k - 1].y1);
			p.reach(rx + 18.0f, edge, 0.6, 0.4);
			const std::vector<RailRect> ly = target_run(lx);
			float ml_line = -1e9f, ly_line = -1e9f;
			for (const lab::DrawCommand &c : p.ui->draw().commands) {
				if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 28.0f) < 0.01f && std::fabs(c.h - 3.0f) < 0.01f && c.color == 0x000000ffu && c.y > ml.front().y0 - 20.0f && c.y < ml.back().y1 + 20.0f) {
					if (std::fabs(c.x - (rx + 8.0f)) < 0.6f && std::fabs(c.y + 1.5f - edge) < std::fabs(ml_line - edge)) {
						ml_line = c.y + 1.5f;
					}
					if (std::fabs(c.x - (lx - 30.0f)) < 0.6f) {
						ly_line = c.y + 1.5f;
					}
				}
			}
			INFO(pr.first.kind, " -> ", pr.second.kind, " edge ", edge, " mL line ", ml_line, " layers line ", ly_line);
			if (std::fabs(ml_line - edge) > 1.5f || ly.size() != ml.size()) {
				continue; // (the aim did not come to the edge: a pixel's snap or a layers rail of other strips)
			}
			const float ly_edge = 0.5f * (ly[k].y0 + ly[k - 1].y1);
			CHECK_MESSAGE(std::fabs(ly_line - ly_edge) <= 1.5f, "the layers' line ", ly_line, " at the layers rail's edge ", ly_edge);
			++held;
		}
	}
	CHECK_MESSAGE(held >= 4, "edges held in the layers column: ", held);
}

// (Stage 1773, S3) the second card: a slot of the layers' column rested on 0.2 s opens beside it a card of its compounds, each a link: the hand goes from the slot to
// a row and presses it, and the compound's page is open
TEST_CASE("bar boundaries: at a person's pace, a slot rested on opens its compounds' card, the hand reaches its row and a press opens the page (Stage 1773)") {
	Person p("layers");
	float vx = 0.0f, vy = 0.0f, bx = 0.0f, foot = 0.0f, top = 0.0f;
	REQUIRE(p.ui->locate("item:beaker", vx, vy));
	p.reach(vx, vy, 0.7, 0.8);
	REQUIRE(p.ui->locate("card-bar:beaker@0", bx, foot));
	REQUIRE(p.ui->locate("card-bar:beaker@1", bx, top));
	const float px = foot - top, col = bx + HOVER_LAYERS_DX;
	p.reach(col, foot - px / 6.0f, 0.5, 0.1);
	float cx = 0.0f, cy = 0.0f;
	CHECK_FALSE_MESSAGE(p.ui->locate("slot-card:card", cx, cy), "not yet: 0.2 s of rest first");
	p.reach(col, foot - px / 6.0f, 0.01, 0.3);
	REQUIRE_MESSAGE(p.ui->locate("slot-card:card", cx, cy), "the card stands once the slot is rested on");
	float rx = 0.0f, ry = 0.0f;
	REQUIRE_MESSAGE(p.ui->locate("slot-card:0", rx, ry), "its first compound's row");
	CHECK_MESSAGE(cx > col, "beside the slot, right of the bar");
	p.reach(rx, ry, 0.6, 0.2); // (the way from the slot to the row: the card stays)
	REQUIRE_MESSAGE(p.ui->locate("slot-card:0", rx, ry), "the card stays while the hand crosses to its row");
	CHECK(p.ui->compendium_page().empty());
	p.ui->pointer(rx, ry, true);
	p.frame();
	p.ui->pointer(rx, ry, false);
	p.frame();
	CHECK_MESSAGE(!p.ui->compendium_page().empty(), "a press on a compound opens its page");
}

// (Stage 1773, the second review) the right button on a compound's row opens no page: the press's own buttons are read, not the last event's
TEST_CASE("bar boundaries: a right press on a compound of the second card opens no page, the left press does (Stage 1773)") {
	Person p("layers");
	float vx = 0.0f, vy = 0.0f, bx = 0.0f, foot = 0.0f, top = 0.0f;
	REQUIRE(p.ui->locate("item:beaker", vx, vy));
	p.reach(vx, vy, 0.7, 0.8);
	REQUIRE(p.ui->locate("card-bar:beaker@0", bx, foot));
	REQUIRE(p.ui->locate("card-bar:beaker@1", bx, top));
	const float px = foot - top, col = bx + HOVER_LAYERS_DX;
	p.reach(col, foot - px / 6.0f, 0.5, 0.4);
	float rx = 0.0f, ry = 0.0f;
	REQUIRE(p.ui->locate("slot-card:0", rx, ry));
	p.reach(rx, ry, 0.6, 0.2);
	REQUIRE(p.ui->locate("slot-card:0", rx, ry));
	p.ui->pointer(rx, ry, true, lab::Ui::ModRight);
	p.frame();
	p.ui->pointer(rx, ry, false, lab::Ui::ModRight);
	p.frame();
	CHECK_MESSAGE(p.ui->compendium_page().empty(), "a right press opens no page");
}

// (Stage 1773, Judge's HIDDEN) a secret bench's vessel that hides its contents has no compound name on either card nor above it: every bench
// with "secret": true, every vessel it hides the contents of, hovered and each slot of its bar rested on; what is painted then and was not painted
// before, and what its element tree says, holds no name of what the vessel holds (its id, its everyday name; its formula too where long enough)
TEST_CASE("secret benches: no compound of a vessel that hides its contents is drawn by its cards or its title (Stage 1773)") {
	size_t vessels = 0;
	for (const bool facts : { false, true })
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		std::ifstream in(f.path());
		std::stringstream text;
		text << in.rdbuf();
		const nlohmann::json bench = nlohmann::json::parse(text.str(), nullptr, false);
		if (bench.is_discarded() || !bench.contains("limits") || !bench["limits"].contains("secret")) {
			continue; // (the limit is `true` or the rules' list: Limits reads both)
		}
		std::string why;
		auto lab_ = lab::Lab::open(text.str(), why);
		REQUIRE_MESSAGE(lab_ != nullptr, f.path().string() << ": " << why);
		auto ui = lab::Ui::open(text.str(), why);
		REQUIRE_MESSAGE(ui != nullptr, f.path().string() << ": " << why);
		ui->set_card_facts(facts); // (both: the player's default, the layers bar alone, and the debug facts' old rows: neither a way round a puzzle)
		ui->whole_view();
		const lab::LabView lv = lab_->view();
		const auto painted = [&]() {
			ui->frame(1.0 / 60.0);
			std::string t = ui->draw().text;
			for (const lab::a11y::Element &e : ui->elements()) {
				t += "\n" + e.label + " | " + e.value;
			}
			return t;
		};
		for (int k = 0; k < 30; ++k) {
			ui->pointer(5.0f, 5.0f, false);
			painted();
		}
		const std::string before = painted();
		for (const lab::ItemView &iv : lv.items) {
			if (iv.kind != "vessel" || !lv.limits.hides(iv.id, "contents")) {
				continue;
			}
			std::vector<std::string> names;
			for (const lab::SubstanceView &c : iv.contents) {
				if (c.wall) {
					continue;
				}
				lab::cards::Content of;
				if (lab::cards::content_of("name:" + c.species, lab::builtin_table(), of)) {
					names.push_back(of.label);
				}
				std::string spaced = c.species;
				std::replace(spaced.begin(), spaced.end(), '_', ' ');
				names.push_back(spaced);
				if (c.formula.size() >= 5) {
					names.push_back(c.formula);
				}
			}
			float vx = 0.0f, vy = 0.0f;
			if (!ui->locate("item:" + iv.id, vx, vy)) {
				continue;
			}
			++vessels;
			std::string seen;
			const auto rest = [&](float x, float y, int frames) {
				for (int k = 0; k < frames; ++k) {
					ui->pointer(x, y, false);
					seen += "\n" + painted();
				}
			};
			rest(vx, vy, 60);
			float bx = 0.0f, foot = 0.0f, top = 0.0f;
			if (ui->locate("card-bar:" + iv.id + "@0", bx, foot) && ui->locate("card-bar:" + iv.id + "@1", bx, top)) {
				for (const float at : { 0.1f, 0.3f, 0.5f, 0.7f, 0.9f }) {
					rest(bx + HOVER_LAYERS_DX, foot - at * (foot - top), 40);
				}
			}
			rest(5.0f, 5.0f, 10);
			for (const std::string &n : names) {
				if (n.empty() || before.find(n) != std::string::npos || iv.label.find(n) != std::string::npos) {
					continue; // (told elsewhere on the bench anyway: by a label the puzzle wrote on the vessel, a goal)
				}
				CHECK_MESSAGE(seen.find(n) == std::string::npos, f.path().filename().string() << ": " << iv.id << " hides its contents yet the screen says \"" << n << "\" in: " << [&] { std::string c = seen.substr(seen.find(n) < 80 ? 0 : seen.find(n) - 80, 160); for (char &ch : c) { if (static_cast<unsigned char>(ch) < 32) { ch = '/'; } } return c; }());
			}
		}
	}
	CHECK_MESSAGE(vessels > 0, "no secret vessel was reached: the test checked nothing");
}

// (Stage 1798, the Judge 01-01, point 3) an open second card leaves no word of a tag or a title standing under its edge: what it covers in part is gone wholly
TEST_CASE("an open second card leaves no word partly under it, over every puzzle's vessels (Stage 1798)") {
	size_t cards = 0, words = 0;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		std::ifstream in(f.path());
		std::stringstream text;
		text << in.rdbuf();
		std::string why;
		auto ui = lab::Ui::open(text.str(), why);
		auto lab_ = lab::Lab::open(text.str(), why);
		if (ui == nullptr || lab_ == nullptr) {
			continue;
		}
		ui->set_card_facts(false);
		ui->whole_view();
		const lab::LabView lv = lab_->view();
		for (const lab::ItemView &iv : lv.items) {
			float vx = 0.0f, vy = 0.0f;
			if (iv.kind != "vessel" || iv.place != "bench" || !ui->locate("item:" + iv.id, vx, vy)) {
				continue;
			}
			float hx = 5.0f, hy = 5.0f;
			const auto rest = [&](float x, float y, int n) {
				const float fx = hx, fy = hy;
				for (int k = 1; k <= 30; ++k) {
					hx = fx + (x - fx) * static_cast<float>(k) / 30.0f;
					hy = fy + (y - fy) * static_cast<float>(k) / 30.0f;
					ui->pointer(hx, hy, false);
					ui->frame(1.0 / 60.0);
					ui->draw();
				}
				for (int k = 0; k < n; ++k) {
					ui->pointer(x, y, false);
					ui->frame(1.0 / 60.0);
					ui->draw();
				}
			};
			rest(vx, vy, 40);
			float bx = 0.0f, foot = 0.0f, top = 0.0f;
			if (!ui->locate("card-bar:" + iv.id + "@0", bx, foot) || !ui->locate("card-bar:" + iv.id + "@1", bx, top)) {
				continue;
			}
			rest(bx + HOVER_LAYERS_DX, foot - 0.5f * (foot - top), 60);
			float cx = 0.0f, cy = 0.0f;
			if (!ui->locate("slot-card:card", cx, cy)) {
				continue;
			}
			const lab::DrawList &d = ui->draw();
			int card = -1;
			for (int c = 0; c < static_cast<int>(d.commands.size()); ++c) {
				const lab::DrawCommand &k = d.commands[static_cast<size_t>(c)];
				if (k.type == lab::DrawCommand::Outline && k.w < 600.0f && k.x <= cx && cx <= k.x + k.w && k.y <= cy && cy <= k.y + k.h && (card < 0 || k.w * k.h > d.commands[static_cast<size_t>(card)].w * d.commands[static_cast<size_t>(card)].h)) {
					card = c;
				}
			}
			if (card < 0) {
				continue;
			}
			++cards;
			const lab::DrawCommand &box = d.commands[static_cast<size_t>(card)];
			for (int c = 0; c < card; ++c) { // (what was painted before the card, under it)
				const lab::DrawCommand &k = d.commands[static_cast<size_t>(c)];
				if (k.type != lab::DrawCommand::Text || (k.color & 0xffu) < 16u) {
					continue;
				}
				const std::string w(&d.text[static_cast<size_t>(k.first)]);
				if (w.size() < 2) {
					continue;
				}
				const double tw = lab::typeset::width(w.c_str(), k.h, lab::typeset::Face::Regular);
				const bool meets = k.x < box.x + box.w && box.x < k.x + tw && k.y - k.h < box.y + box.h && box.y < k.y;
				++words;
				CHECK_MESSAGE(!meets, f.path().filename().string() << ": " << iv.id << ": \"" << w << "\" lies under the open second card (" << k.x << "," << k.y << ")");
			}
		}
	}
	CHECK_MESSAGE(cards > 0, "no second card was reached");
	CHECK_MESSAGE(words > 0, "no word was measured");
}

// (Stage 1773, Judge's look 3) the second card's words sit inside it with the same margin at the right as at the left: over every puzzle's
// opening bench, every vessel hovered and its slots rested on, each line of the card's text, measured by the real font's advances
// (lab/text_metrics.hpp), lies between the card's left edge + CARD_PAD and its right edge - CARD_PAD
TEST_CASE("the second card's words keep the card's one margin at both sides, over every puzzle's vessels (Stage 1773)") {
	constexpr float PAD = 14.0f, SLACK = 1.0f;
	size_t cards = 0, lines = 0, opened = 0, vessels = 0, barred = 0;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		std::ifstream in(f.path());
		std::stringstream text;
		text << in.rdbuf();
		std::string why;
		auto ui = lab::Ui::open(text.str(), why);
		if (ui == nullptr) {
			continue;
		}
		auto lab_ = lab::Lab::open(text.str(), why);
		if (lab_ == nullptr) {
			continue;
		}
		ui->set_card_facts(false);
		ui->whole_view();
		const lab::LabView lv = lab_->view();
		for (const lab::ItemView &iv : lv.items) {
			float vx = 0.0f, vy = 0.0f;
			if (iv.kind != "vessel" || iv.place != "bench" || !ui->locate("item:" + iv.id, vx, vy)) {
				continue;
			}
			++vessels;
			float hx = 5.0f, hy = 5.0f; // (the hand: it walks from where it was, as a person's does, never jumps)
			const auto rest = [&](float x, float y, int n) {
				const float fx = hx, fy = hy;
				for (int k = 1; k <= 30; ++k) {
					hx = fx + (x - fx) * static_cast<float>(k) / 30.0f;
					hy = fy + (y - fy) * static_cast<float>(k) / 30.0f;
					ui->pointer(hx, hy, false);
					ui->frame(1.0 / 60.0);
					ui->draw();
				}
				for (int k = 0; k < n; ++k) {
					ui->pointer(x, y, false);
					ui->frame(1.0 / 60.0);
					ui->draw();
				}
			};
			rest(vx, vy, 40);
			float bx = 0.0f, foot = 0.0f, top = 0.0f;
			if (!ui->locate("card-bar:" + iv.id + "@0", bx, foot) || !ui->locate("card-bar:" + iv.id + "@1", bx, top)) {
				continue;
			}
			++barred;
			for (const float at : { 0.15f, 0.5f, 0.85f }) {
				rest(bx + HOVER_LAYERS_DX, foot - at * (foot - top), 30);
				float cx = 0.0f, cy = 0.0f;
				if (!ui->locate("slot-card:card", cx, cy)) {
					continue;
				}
				++opened;
				const lab::DrawList &d = ui->draw();
				int card = -1; // (the card's own rounded outline: the largest outline about its middle, under 600 px)
				for (int c = 0; c < static_cast<int>(d.commands.size()); ++c) {
					const lab::DrawCommand &k = d.commands[static_cast<size_t>(c)];
					if (k.type == lab::DrawCommand::Outline && k.w < 600.0f && k.x <= cx && cx <= k.x + k.w && k.y <= cy && cy <= k.y + k.h && (card < 0 || k.w * k.h > d.commands[static_cast<size_t>(card)].w * d.commands[static_cast<size_t>(card)].h)) {
						card = c;
					}
				}
				if (card < 0) {
					continue;
				}
				const lab::DrawCommand &box = d.commands[static_cast<size_t>(card)];
				++cards;
				for (size_t c = static_cast<size_t>(card) + 1; c < d.commands.size(); ++c) {
					const lab::DrawCommand &k = d.commands[c];
					if (k.type != lab::DrawCommand::Text || k.x < box.x || k.x > box.x + box.w || k.y < box.y || k.y > box.y + box.h) {
						continue;
					}
					const double w = lab::typeset::width(d.text.c_str() + k.first, k.h, (k.width == 2.0f || k.width == 4.0f) ? lab::typeset::Face::Bold : lab::typeset::Face::Regular);
					++lines;
					CHECK_MESSAGE(k.x >= box.x + PAD - SLACK, f.path().filename().string() << ": " << iv.id << " writes \"" << (d.text.c_str() + k.first) << "\" closer to the card's left edge than " << PAD);
					CHECK_MESSAGE(k.x + w <= box.x + box.w - PAD + SLACK, f.path().filename().string() << ": " << iv.id << " writes \"" << (d.text.c_str() + k.first) << "\" closer to the card's right edge than " << PAD << " (" << (box.x + box.w - k.x - w) << ")");
				}
			}
		}
	}
	CHECK_MESSAGE(cards > 0, "no second card was reached: the test checked nothing (vessels " << vessels << ", with a bar " << barred << ", opened " << opened << ")");
	CHECK_MESSAGE(lines > 0, "no line of a second card was measured");
}

// (Stage 1798, the Judge's points 1 and 2) over every puzzle's opening bench, every vessel with a layers bar hovered and rested on: the bar stands
// beside its own vessel (its near edge within 200 px of the vessel's middle: its half width, and 90 px clear of it), the bar and its titles lie wholly
// on the screen clear of the side tabs (44 px), and no word the bench drew at rest before the pointer came (a tag, a title, a plate; figures alone
// are left out) stands drawn again at the same place inside the bar's or its titles' rectangle
TEST_CASE("the hover bar stands beside its own vessel, whole on the screen, and no neighbour's word lies in it or its titles, over every puzzle's vessels (Stage 1798)") {
	constexpr float SCREEN_W = 1920.0f, TABS = 44.0f, BAR_FULL_W = 112.0f, COL_HALF = 26.0f;
	size_t bars = 0, words = 0, layered = 0;
	const auto drawn_words = [](lab::Ui &ui) {
		std::vector<std::tuple<std::string, float, float>> out;
		const lab::DrawList &d = ui.draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type != lab::DrawCommand::Text || (c.color & 0xffu) < 16u) { // (a word eased to nothing is not there)
				continue;
			}
			const std::string w(&d.text[static_cast<size_t>(c.first)]);
			if (w.find_first_not_of("0123456789. ") != std::string::npos) {
				out.emplace_back(w, c.x, c.y);
			}
		}
		return out;
	};
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		std::ifstream in(f.path());
		std::stringstream text;
		text << in.rdbuf();
		std::string why;
		auto ui = lab::Ui::open(text.str(), why);
		auto lab_ = lab::Lab::open(text.str(), why);
		if (ui == nullptr || lab_ == nullptr) {
			continue;
		}
		ui->set_card_facts(false);
		ui->whole_view();
		std::string adv;
		lab_->advance(60, adv); // (a fresh view tells no layers before the lab has stepped)
		const lab::LabView lv = lab_->view();
		for (const lab::ItemView &iv : lv.items) {
			float vx = 0.0f, vy = 0.0f;
			if (iv.kind != "vessel" || iv.place != "bench" || !ui->locate("item:" + iv.id, vx, vy)) {
				continue;
			}
			float hx = 5.0f, hy = 5.0f;
			const auto rest = [&](float x, float y, int n) {
				const float fx = hx, fy = hy;
				for (int k = 1; k <= 30; ++k) {
					hx = fx + (x - fx) * static_cast<float>(k) / 30.0f;
					hy = fy + (y - fy) * static_cast<float>(k) / 30.0f;
					ui->pointer(hx, hy, false);
					ui->frame(1.0 / 60.0);
					ui->draw();
				}
				for (int k = 0; k < n; ++k) {
					ui->pointer(x, y, false);
					ui->frame(1.0 / 60.0);
					ui->draw();
				}
			};
			rest(5.0f, 5.0f, 40);
			const auto at_rest = drawn_words(*ui);
			rest(vx, vy, 80);
			float bx = 0.0f, foot = 0.0f, bar_top = 0.0f;
			if (!ui->locate("card-bar:" + iv.id + "@0", bx, foot) || !ui->locate("card-bar:" + iv.id + "@1", bx, bar_top)) {
				continue;
			}
			++bars;
			const float left = bx - COL_HALF, right = left + BAR_FULL_W;
			const std::string where = f.path().filename().string() + ": " + iv.id;
			CHECK_MESSAGE(std::min(std::fabs(left - vx), std::fabs(right - vx)) <= 200.0f, where << ": the bar stands at " << left << ".." << right << ", its vessel's middle at " << vx);
			float zl = 0.0f, zr = 0.0f;
			REQUIRE(ui->locate("card-zone:" + iv.id, zl, zr)); // (what the bar and its titles really cover)
			CHECK_MESSAGE((zl >= TABS && zr <= SCREEN_W - TABS), where << ": the bar " << left << ".." << right << " and its titles do not lie on the screen clear of the side tabs");
			const float zx = zl, zw = zr - zl;
			for (const auto &[w, x, y] : drawn_words(*ui)) {
				if (x < zx || x > zx + zw || y < bar_top - 8.0f || y > foot - 14.0f || w.size() < 2) { // (a plate stands under the foot, its top a few px into the band; a single letter is the bench's own marker)
					continue;
				}
				const bool was = std::any_of(at_rest.begin(), at_rest.end(), [&](const auto &r) { return std::get<0>(r) == w && std::fabs(std::get<1>(r) - x) < 1.5f && std::fabs(std::get<2>(r) - y) < 1.5f; });
				++words;
				CHECK_MESSAGE(!was, where << ": \"" << w << "\" stands where it did at rest (" << x << "," << y << "), inside the bar's rectangle " << zx << ".." << zx + zw << ", y " << bar_top << ".." << foot);
			}
			// (the Judge 01-01, fault 1) each layer's tag and title are its own: the volumes the titles' tags tell are the lab's own layers' (a bed's
			// solids and the liquid over it each told apart), and they sum to the vessel's within a mL each
			const lab::LabView fresh = ui->lab().view(); // (the bench as the screen's own lab holds it now)
			const auto jf = std::find_if(fresh.items.begin(), fresh.items.end(), [&](const lab::ItemView &o) { return o.id == iv.id; });
			const lab::ItemView *jvp = jf == fresh.items.end() ? nullptr : &*jf;
			if (jvp != nullptr && !jvp->contents.empty()) {
				const lab::ItemView &jv = *jvp;
				std::vector<double> told, own;
				const lab::DrawList &dl = ui->draw();
				for (const lab::DrawCommand &c : dl.commands) {
					if (c.type != lab::DrawCommand::Text || c.x < zx || c.x > zx + zw || c.y < bar_top - 40.0f || c.y > foot) {
						continue;
					}
					const std::string w(&dl.text[static_cast<size_t>(c.first)]);
					double ml = 0.0;
					if (w.find(" mL  ") != std::string::npos && w.find("\xC2\xB0" "C") != std::string::npos && std::sscanf(w.c_str(), "%lf mL", &ml) == 1) {
						told.push_back(ml);
					}
				}
				double sum = 0.0;
				const double ps = jv.print_scale > 0.0 ? jv.print_scale : 1.0; // (its marks' print scale: a tag tells mL by the marks)
				// (Stage 1851: a bed under two liquids, salt_from_beach's sand under its brine and oil) the lowest layer's solids lie as a bed: as
				// under one liquid, the bed is told with its pores and the liquid as what is over it, and not the grains' or the liquid's volume alone
				const lab::LayerView *low = nullptr;
				for (const lab::LayerView &l : jv.layers) {
					low = l.solid_ml > 0.0 ? &l : low;
				}
				const double bed = jv.bed_ml();
				const bool bed_under = jv.layers.size() >= 2 && low != nullptr && bed * ps >= 1.5 && low->liquid_ml + low->solid_ml - bed >= 1.5;
				if (bed_under) {
					own.push_back(bed * ps);
					own.push_back((low->liquid_ml + low->solid_ml - bed) * ps);
					CHECK_MESSAGE(std::any_of(told.begin(), told.end(), [&](double t) { return std::fabs(t - bed * ps) <= 1.01; }), where << ": the bed (" << bed * ps << " mL) under its liquids is told by no layer's tag");
				}
				for (const lab::LayerView &l : jv.layers) {
					if (bed_under && &l == low) {
						continue;
					}
					if (l.liquid_ml > 0.0) {
						own.push_back(l.liquid_ml * ps);
					}
					if (l.solid_ml > 0.0) {
						own.push_back(l.solid_ml * ps);
					}
					own.push_back((l.liquid_ml + l.solid_ml) * ps); // (a layer whose solids are not the bed's: told whole)
				}
				if (jv.layers.empty()) { // (one liquid: the vessel's own)
					own.push_back(jv.liquid_ml * ps);
					own.push_back(jv.solid_ml * ps);
					own.push_back(jv.held_ml() * ps);
					own.push_back(jv.bed_ml() * ps);
					own.push_back((jv.held_ml() - jv.bed_ml()) * ps);
					if (told.size() >= 2 && jv.bed_ml() > 0.0 && jv.bed_ml() * ps >= 1.5 && jv.held_ml() - jv.bed_ml() >= 1.5) { // (a bed under its liquid: the bed's own extent is told as well)
						CHECK_MESSAGE(std::any_of(told.begin(), told.end(), [&](double t) { return std::fabs(t - jv.bed_ml() * ps) <= 1.01; }), where << ": the bed (" << jv.bed_ml() * ps << " mL) is told by no layer's tag");
					}
				}
				for (const double t : told) { // (the Judge 01-01, point 1) a layer that is drawn never reads nought
					if (t < 0.005) {
						CHECK_MESSAGE(std::any_of(own.begin(), own.end(), [](double o) { return o < 0.005; }), where << ": a layer's tag reads 0 mL where no layer of it holds none");
					}
				}
				if (!told.empty()) {
					for (const double t : told) {
						sum += t;
						CHECK_MESSAGE(std::any_of(own.begin(), own.end(), [&](double o) { return std::fabs(o - t) <= 1.01; }), where << ": a layer's tag tells " << t << " mL, which no liquid or solid of the vessel's layers holds");
					}
					CHECK_MESSAGE((jv.off_ml > 0.0 || std::fabs(sum - jv.held_ml() * ps) <= static_cast<double>(told.size()) + 1.0), where << ": the layers' tags sum to " << sum << " mL, the vessel holds " << jv.held_ml());
					++layered;
				}
			}
		}
	}
	CHECK_MESSAGE(bars > 0, "no bar was reached: the test checked nothing");
	CHECK_MESSAGE(words > 0, "no word lay in a bar's rectangle");
	CHECK_MESSAGE(layered > 0, "no layer tag was read");
}

// (Stage 1773) the secret bench's two halves: unsolved, the cards name no compound of the cup (and the title is none); solved (its
// game goal met, `solved`), the second card names them: where `hides` alone was read, the solved bench stayed hidden
TEST_CASE("a secret bench: its vessel's cards name no compound while unsolved, and name them once solved (Stage 1773)") {
	nlohmann::json cup = { { "id", "cup" }, { "at", { 20, 12 } }, { "kind", "vessel" }, { "volume_ml", 250 }, { "wall", "glass" }, { "glassware", "beaker" }, { "wall_g", 80 },
		{ "contents", { { "water", { { "g", 100 } } } } } };
	nlohmann::json goal = { { "id", "g" }, { "name", "keep it wet" }, { "slot", 1 }, { "item", "cup" }, { "for_s", 20 },
		{ "terms", { { { "quantity", { { "what", "water" }, { "measure", "g" } } }, { "compare", "at_least" }, { "value", 1 } } } } };
	const nlohmann::json bench = { { "format", "chem-bench/2" }, { "room", { { "celsius", 20 } } }, { "items", nlohmann::json::array({ cup }) },
		{ "goals", nlohmann::json::array({ goal }) }, { "limits", { { "secret", true } } } };
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	const auto look = [&]() { // the pointer walked to the cup, then to the middle of its bar, rested; every word drawn
		float px = 5.0f, py = 5.0f, x = 0.0f, y = 0.0f;
		REQUIRE(ui->locate("item:cup", x, y));
		std::string said;
		const auto step = [&](float tx, float ty, int n, int rest) {
			for (int k = 1; k <= n + rest; ++k) {
				const float s = static_cast<float>(std::min(k, n)) / static_cast<float>(n);
				ui->pointer(px + (tx - px) * s, py + (ty - py) * s, false);
				ui->frame(1.0 / 60.0);
				ui->draw();
			}
			px = tx;
			py = ty;
		};
		step(x, y, 30, 40);
		float bx = 0.0f, foot = 0.0f, top = 0.0f;
		REQUIRE_MESSAGE(ui->locate("card-bar:cup@0", bx, foot), "the cup's card stands");
		REQUIRE(ui->locate("card-bar:cup@1", bx, top));
		step(bx + HOVER_LAYERS_DX, foot - (foot - top) / 6.0f, 30, 40); // (a slot of the layers' column, rested on)
		float sx = 0.0f, sy = 0.0f;
		said += ui->locate("slot-card:card", sx, sy) ? "[second card]|" : "[no second card]|";
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				said += std::string(&d.text[static_cast<size_t>(c.first)]) + "|";
			}
		}
		return said;
	};
	const std::string before = look();
	// (Judge, the user's 12-27 word) a vessel whose contents are kept has a slot over its filled part: the second card stands, says "hidden" and
	// nothing else (no count of layers)
	CHECK_MESSAGE(before.find("[second card]") != std::string::npos, "unsolved: " << before);
	CHECK_MESSAGE(before.find("hidden") != std::string::npos, "unsolved: " << before);
	CHECK_MESSAGE(before.find("layer ") == std::string::npos, "unsolved: " << before);
	CHECK_MESSAGE(before.find("H2O") == std::string::npos, "unsolved: " << before);
	CHECK_MESSAGE(before.find("water") == std::string::npos, "unsolved: " << before);
	for (int k = 0; k < 2000 && !ui->lab().view().solved; ++k) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE(ui->lab().view().solved);
	const std::string after = look();
	CHECK_MESSAGE(after.find("H2O") != std::string::npos, "solved: " << after);
}

// (Stage 1773, the review) a bench that keeps the volume: the bar says "hidden" and no card, facts on or off, prints a millilitre of it
TEST_CASE("a secret bench: a vessel whose volume the bench hides reads \"hidden\" on its bar and prints no mL anywhere, facts on or off (Stage 1773)") {
	nlohmann::json cup = { { "id", "cup" }, { "at", { 20, 12 } }, { "kind", "vessel" }, { "volume_ml", 250 }, { "wall", "glass" }, { "glassware", "beaker" }, { "wall_g", 80 },
		{ "contents", { { "water", { { "g", 100 } } } } } };
	const nlohmann::json bench = { { "format", "chem-bench/2" }, { "room", { { "celsius", 20 } } }, { "items", nlohmann::json::array({ cup }) },
		{ "limits", { { "secret", nlohmann::json::array({ { { "hides", { "volume" } } } }) } } } };
	for (const bool facts : { false, true }) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench.dump(), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->whole_view();
		ui->set_card_facts(facts);
		float px = 5.0f, py = 5.0f, x = 0.0f, y = 0.0f;
		REQUIRE(ui->locate("item:cup", x, y));
		float lx = x, ly = y, bx = 0.0f, by = 0.0f;
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == "item:cup" && e.h > 0.0f) { // (the liquid: 100 of 250 mL, low in the glass)
				lx = e.x + 0.5f * e.w;
				ly = e.y + 0.9f * e.h;
			}
		}
		// (the review) the pointer rested over the middle (above the liquid), on the liquid, then on the bar: every word each shows
		float tx[3] = { x, lx, 0.0f }, ty[3] = { y, ly, 0.0f };
		for (int at = 0; at < 3; ++at) {
			if (at == 2) {
				REQUIRE(ui->locate("card-bar:cup@0.3", bx, by));
				tx[2] = bx;
				ty[2] = by;
			}
			for (int k = 1; k <= 70; ++k) {
				const float s = static_cast<float>(std::min(k, 30)) / 30.0f;
				ui->pointer(px + (tx[at] - px) * s, py + (ty[at] - py) * s, false);
				ui->frame(1.0 / 60.0);
				ui->draw();
			}
			px = tx[at];
			py = ty[at];
			const lab::DrawList &d = ui->draw();
			std::string said;
			for (const lab::DrawCommand &c : d.commands) {
				if (c.type == lab::DrawCommand::Text) {
					said += std::string(&d.text[static_cast<size_t>(c.first)]) + "|";
				}
			}
			CHECK_MESSAGE(said.find("hidden") != std::string::npos, "facts " << facts << " at " << at << ": " << said);
			said = std::regex_replace(said, std::regex("max [0-9]+ mL"), ""); // (the glass's size, not what is in it)
			CHECK_MESSAGE(said.find(" mL") == std::string::npos, "facts " << facts << " at " << at << ": " << said);
		}
	}
}

// (Stage 1773, the review) a kept vessel's slot is as drawn: any slot with something in it (a little water in a big beaker: its slot, half
// the column) opens the card, which says "hidden"; the air's slot opens none
TEST_CASE("a secret bench: a kept vessel's slot opens by the slots as drawn, whatever the volume held (Stage 1773)") {
	nlohmann::json cup = { { "id", "cup" }, { "at", { 20, 12 } }, { "kind", "vessel" }, { "volume_ml", 250 }, { "wall", "glass" }, { "glassware", "beaker" }, { "wall_g", 80 },
		{ "contents", { { "water", { { "g", 20 } } } } } };
	const nlohmann::json bench = { { "format", "chem-bench/2" }, { "room", { { "celsius", 20 } } }, { "items", nlohmann::json::array({ cup }) },
		{ "limits", { { "secret", true } } } };
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	float x = 0.0f, y = 0.0f, bx = 0.0f, foot = 0.0f, top = 0.0f;
	REQUIRE(ui->locate("item:cup", x, y));
	float px = 5.0f, py = 5.0f;
	const auto walk = [&](float tx, float ty) {
		for (int k = 1; k <= 70; ++k) {
			const float s = static_cast<float>(std::min(k, 30)) / 30.0f;
			ui->pointer(px + (tx - px) * s, py + (ty - py) * s, false);
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
		px = tx;
		py = ty;
	};
	walk(x, y);
	REQUIRE(ui->locate("card-bar:cup@0", bx, foot));
	REQUIRE(ui->locate("card-bar:cup@1", bx, top));
	// (a column's slots: the bed's and the air's, of one height: the lower half is water's, the upper the air's)
	float sx = 0.0f, sy = 0.0f;
	walk(bx + HOVER_LAYERS_DX, foot - (foot - top) * 0.2f);
	CHECK_MESSAGE(ui->locate("slot-card:card", sx, sy), "no second card over the water's slot");
	walk(bx + HOVER_LAYERS_DX, foot - (foot - top) * 0.9f);
	CHECK_MESSAGE(!ui->locate("slot-card:card", sx, sy), "a second card over the air's slot");
}

// (Stage 1773, the review; Stage 1787 the user's rule: by what weighs most) the second card is in the element tree, its rows pressed
TEST_CASE("bar boundaries: a beaker of sulfuric acid in water is titled by what weighs most, 91 % water; its second card lists the acid; its card is told in the element tree, a row for each compound (Stage 1773)") {
	std::unique_ptr<lab::Ui> ui = bench_hovered(R"({"id": "v", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22],
		"contents": {"water": {"g": 240.5}, "sulfuric_acid_aq": {"mol": 0.25}}})");
	const auto said = [&]() {
		const lab::DrawList &d = ui->draw();
		std::vector<std::string> words;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				words.emplace_back(&d.text[static_cast<size_t>(c.first)]);
			}
		}
		return words;
	};
	bool acid = false, share = false;
	for (const std::string &w : said()) {
		share = share || w == "91 % water";
		acid = acid || w.find("sulfuric acid") != std::string::npos;
	}
	CHECK_MESSAGE(share, "no title says 91 % water");
	float bx = 0.0f, foot = 0.0f, top = 0.0f, px = 0.0f, py = 0.0f;
	REQUIRE(ui->locate("card-bar:v@0", bx, foot));
	REQUIRE(ui->locate("card-bar:v@1", bx, top));
	REQUIRE(ui->locate("item:v", px, py));
	const float tx = bx + HOVER_LAYERS_DX, ty = foot - (foot - top) / 6.0f;
	for (int k = 1; k <= 70; ++k) {
		const float s = static_cast<float>(std::min(k, 30)) / 30.0f;
		ui->pointer(px + (tx - px) * s, py + (ty - py) * s, false);
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	float sx = 0.0f, sy = 0.0f;
	REQUIRE_MESSAGE(ui->locate("slot-card:card", sx, sy), "the second card did not open");
	int regions = 0, buttons = 0;
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name == "slot-card:card") {
			++regions;
			CHECK_MESSAGE(e.value.find("91 % water") != std::string::npos, "the card's words: " << e.value);
		} else if (e.name.rfind("slot-card:", 0) == 0) {
			++buttons;
			CHECK_MESSAGE(!e.label.empty(), e.name << " has no words");
		}
	}
	CHECK(regions == 1);
	CHECK_MESSAGE(buttons >= 1, "no compound row in the tree");
}

// (Stage 1773, Judge, the user's 12-27 word) the title above a vessel never stands under a drawn label: where its place meets a label's
// rectangle (a goal's label stands just there, over the vessel), it stands directly above that label
TEST_CASE("bar boundaries: the vessel's title stands above a goal's label where it would meet it (Stage 1773)") {
	nlohmann::json cup = { { "id", "cup" }, { "at", { 20, 12 } }, { "kind", "vessel" }, { "volume_ml", 250 }, { "wall", "glass" }, { "glassware", "beaker" }, { "wall_g", 80 },
		{ "contents", { { "water", { { "g", 100 } } } } } };
	nlohmann::json goal = { { "id", "g" }, { "name", "keep it wet" }, { "slot", 1 }, { "item", "cup" }, { "for_s", 20 },
		{ "terms", { { { "quantity", { { "what", "water" }, { "measure", "g" } } }, { "compare", "at_least" }, { "value", 1 } } } } };
	const nlohmann::json bench = { { "format", "chem-bench/2" }, { "room", { { "celsius", 20 } } }, { "items", nlohmann::json::array({ cup }) },
		{ "goals", nlohmann::json::array({ goal }) } };
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("item:cup", x, y));
	float px = 5.0f, py = 5.0f;
	for (int k = 1; k <= 120; ++k) {
		ui->pointer(px, py, false); // (Stage 1798: at rest; a hovered vessel's bar eases the label away where it lies)
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	std::vector<lab::a11y::Element> labels;
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name.rfind("label:", 0) == 0 && e.w > 0.0f) {
			labels.push_back(e);
		}
	}
	REQUIRE_MESSAGE(!labels.empty(), "the goal's label is not told");
	const lab::DrawList &d = ui->draw();
	bool title = false;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type != lab::DrawCommand::Text || std::string(&d.text[static_cast<size_t>(c.first)]) != "100 % water" || c.h != 15.0f || c.width != 2.0f) {
			continue;
		}
		title = true;
		for (const lab::a11y::Element &l : labels) {
			const bool under = c.x + 4.0f >= l.x && c.x + 4.0f <= l.x + l.w && c.y - 8.0f >= l.y && c.y - 8.0f <= l.y + l.h;
			CHECK_MESSAGE(!under, "the title stands under the label " << l.name << " at " << l.x << "," << l.y << " (title at " << c.x << "," << c.y << ")");
		}
	}
	std::string all;
	const lab::LabView seen_view = ui->lab().view();
	for (const lab::SubstanceView &c : seen_view.items[0].contents) {
		all += c.species + " " + std::to_string(c.g) + " " + c.phase + "; ";
	}
	CHECK_MESSAGE(title, "no title was drawn; the cup holds: " << all);
}

// (Stage 1787, the user's 12-31 rule) a title is the share of the mass, the everyday name of what weighs most, its formula small beside it; "100 %"
// is said only of what is exactly pure (the air's dissolved gases and water's own ions aside), and asked of the amounts themselves, bench by bench
namespace {

struct Titled {
	std::string bench, vessel, title;
};

// (the amounts' own answer to "exactly pure": every species but the one weighing most is the air's own, or has none)
bool exactly_pure(const lab::ItemView &v) {
	const auto bare = [](std::string sp) {
		if (sp.size() > 3 && sp.compare(sp.size() - 3, 3, "_aq") == 0) {
			sp.resize(sp.size() - 3);
		}
		return sp;
	};
	double co2_mol = 0.0, water_g = 0.0; // (carbon dioxide with its ions is the air's up to 1e-4 mol per kg of water)
	for (const lab::SubstanceView &s : v.contents) {
		const std::string sp = bare(s.species);
		co2_mol += !s.wall && s.phase != 'g' && (sp == "carbon_dioxide" || sp == "bicarbonate_ion" || sp == "carbonate_ion") ? std::max(0.0, s.mol) : 0.0;
		water_g += !s.wall && s.phase != 'g' && sp == "water" ? std::max(0.0, s.g) : 0.0;
	}
	const bool co2_air = co2_mol <= 1e-4 * std::max(water_g, 1e-9) / 1000.0;
	const lab::SubstanceView *top = nullptr;
	for (const lab::SubstanceView &s : v.contents) {
		if (!s.wall && s.phase != 'g' && (top == nullptr || s.g > top->g)) {
			top = &s;
		}
	}
	if (top == nullptr) {
		return false;
	}
	for (const lab::SubstanceView &s : v.contents) {
		const std::string sp = bare(s.species);
		const bool own = sp == "nitrogen" || sp == "oxygen" || sp == "argon" || sp == "hydrogen_ion" || sp == "hydroxide_ion" || ((sp == "carbon_dioxide" || sp == "bicarbonate_ion" || sp == "carbonate_ion") && co2_air);
		if (!s.wall && s.phase != 'g' && &s != top && s.mol > 0.0 && !own) {
			return false;
		}
	}
	return true;
}

std::vector<Titled> titles_of_benches(const std::vector<std::string> &dirs, std::vector<std::string> &wrong) {
	std::vector<Titled> all;
	for (const std::string &dir : dirs) {
		std::vector<std::string> paths;
		for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/" + dir)) {
			if (f.path().extension() == ".json") {
				paths.push_back(f.path().filename().string());
			}
		}
		std::sort(paths.begin(), paths.end());
		for (const std::string &name : paths) {
			std::string why;
			std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read(dir + "/" + name), why);
			if (ui == nullptr) { // (a file of the folder that is no bench: a catalogue; a bench that does not open says so)
				if (nlohmann::json::parse(pupil::read(dir + "/" + name), nullptr, false).contains("items")) {
					wrong.push_back(dir + "/" + name + " did not open: " + why);
				}
				continue;
			}
			ui->frame(1.0 / 60.0);
			for (const lab::ItemView &v : ui->lab().view().items) {
				if (v.kind != "vessel") {
					continue;
				}
				const std::string title = ui->vessel_title(v.id);
				all.push_back({ dir + "/" + name, v.id, title });
				const bool says_100 = title.rfind("100 %", 0) == 0;
				// IV (the invariant): "100 %" if and only if exactly pure, where the bench tells the contents at all
				if (title != "hidden" && !title.empty() && says_100 != exactly_pure(v)) {
					wrong.push_back(dir + "/" + name + " " + v.id + ": \"" + title + "\" and pure is " + (exactly_pure(v) ? "true" : "false"));
				}
			}
		}
	}
	return all;
}

} // namespace

TEST_CASE("bar boundaries: over every vessel of every bench and puzzle, \"100 %\" is said if and only if it is exactly pure (Stage 1787)") {
	std::vector<std::string> wrong;
	const std::vector<Titled> all = titles_of_benches({ "data/benches", "data/puzzles" }, wrong);
	REQUIRE(all.size() > 200);
	for (const std::string &w : wrong) {
		CHECK_MESSAGE(false, w);
	}
}

TEST_CASE("bar boundaries: the title's invariant fires where a title says 100 % over a vessel with something else in it (Stage 1787)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [{"id": "v", "kind": "vessel", "volume_ml": 500, "wall": "glass", "glassware": "bottle", "wall_g": 250, "at": [26, 22], "contents": {"water": {"g": 400}, "sodium_chloride_aq": {"mol": 1.0e-9}}}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	const std::string title = ui->vessel_title("v");
	CHECK_MESSAGE(title.rfind("100 %", 0) != 0, "a title over a trace of salt: " << title);
	for (const lab::ItemView &v : ui->lab().view().items) {
		if (v.id == "v") {
			CHECK_FALSE(exactly_pure(v)); // (a corrupted title "100 % water" over this would be caught by the comparison above)
		}
	}
}

TEST_CASE("bar boundaries: a title is its share, its name and its formula; 100 % only where pure; never rounded up to 100; a layer's the same (Stage 1787)") {
	const auto title = [&](const std::string &contents) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [{"id": "v", "kind": "vessel", "volume_ml": 500, "wall": "glass", "glassware": "bottle", "wall_g": 250, "at": [26, 22], "contents": )" + contents + "}]}", why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->frame(1.0 / 60.0);
		return ui->vessel_title("v");
	};
	CHECK(title(R"({"water": {"g": 400}})") == "100 % water H2O");
	CHECK(title(R"({"water": {"g": 400}, "carbon_dioxide_aq": {"mol": 1.0e-6}})") == "100 % water H2O"); // (the room's own gas is not another substance)
	CHECK(title(R"({"water": {"g": 250}, "carbon_dioxide_aq": {"mol": 0.05}})") == "99.8 % water H2O"); // (fizzy water: above 1e-4 mol per kg the gas is a substance; the bottle keeps what its headspace lets it, so 0.0075 mol reads 99.9 %)
	CHECK(title(R"({"water": {"g": 91}, "sodium_chloride_aq": {"g": 9}})") == "91 % water H2O");
	CHECK(title(R"({"water": {"g": 100}, "ethanol": {"g": 4}})") == "96 % water H2O");
	CHECK_MESSAGE(title(R"({"water": {"g": 400}, "sodium_chloride_aq": {"mol": 0.02}})").rfind("99.7 % water", 0) == 0, title(R"({"water": {"g": 400}, "sodium_chloride_aq": {"mol": 0.02}})"));
	CHECK_MESSAGE(title(R"({"water": {"g": 400}, "sodium_chloride_aq": {"mol": 0.00001}})").rfind(">99.99 % water", 0) == 0, title(R"({"water": {"g": 400}, "sodium_chloride_aq": {"mol": 0.00001}})"));
	CHECK_MESSAGE(title(R"({"water": {"g": 100}, "calcium_nitrate_aq": {"mol": 1.0}})").find("calcium nitrate Ca(NO3)2") != std::string::npos, title(R"({"water": {"g": 100}, "calcium_nitrate_aq": {"mol": 1.0}})"));
	CHECK_MESSAGE(title(R"({"water": {"g": 100}, "copper_nitrate_aq": {"mol": 1.0}})").find("Cu(NO3)2") != std::string::npos, title(R"({"water": {"g": 100}, "copper_nitrate_aq": {"mol": 1.0}})"));
	CHECK_MESSAGE(title(R"({"ethanol": {"g": 100}, "acetone": {"g": 100}})").find(" %") != std::string::npos, title(R"({"ethanol": {"g": 100}, "acetone": {"g": 100}})"));
	CHECK(title(R"({"water": {"g": 100}, "ethanol": {"g": 300}})") == "75 % alcohol C2H6O");
}

// (Stage 1812, the user 01-01) a vessel's title rested on opens every part of the whole, each with its share, largest first: the shares sum to 100
// within rounding, a trace says "< 0.1 %", and the list is the title's own (its first row is what the title names)
TEST_CASE("at a person's pace, a title rested on opens the whole list of parts with their shares, largest first (Stage 1812)") {
	Person p("layers");
	float tx = 0.0f, ty = 0.0f;
	REQUIRE(p.ui->locate("vessel-title:beaker", tx, ty));
	float cx = 0.0f, cy = 0.0f;
	p.reach(tx, ty, 0.15, 0.1);
	CHECK_FALSE_MESSAGE(p.ui->locate("parts-card:card", cx, cy), "not yet: the rest is 0.5 s");
	p.reach(tx, ty, 0.01, 0.6);
	REQUIRE_MESSAGE(p.ui->locate("parts-card:card", cx, cy), "resting on the title opens the list");
	double sum = 0.0, last = 1e9;
	int rows = 0;
	for (const lab::a11y::Element &e : p.ui->elements()) {
		if (e.name.rfind("parts-card:", 0) != 0 || e.name == "parts-card:card") {
			continue;
		}
		++rows;
		const std::string &w = e.label; // "97 %  water  H2O", "< 0.1 %  ..."
		double pct = 0.0;
		if (w.rfind("< 0.1", 0) == 0) {
			pct = 0.05;
		} else {
			pct = std::atof(w.c_str());
		}
		CHECK_MESSAGE(pct <= last + 1e-9, "largest first: " << w);
		last = pct;
		sum += pct;
	}
	CHECK_MESSAGE(rows >= 2, "a beaker of layers has more than one part");
	bool trace = false;
	for (const lab::a11y::Element &e : p.ui->elements()) {
		trace = trace || (e.name.rfind("parts-card:", 0) == 0 && e.label.rfind("< 0.1 %", 0) == 0);
	}
	CHECK_MESSAGE(trace, "a part under a tenth of a percent reads \"< 0.1 %\"");
	CHECK_MESSAGE(std::fabs(sum - 100.0) <= 0.5 * rows + 0.5, "the shares sum to 100 within rounding: " << sum);
	p.reach(1700.0f, 900.0f, 0.5, 0.3);
	CHECK_FALSE_MESSAGE(p.ui->locate("parts-card:card", cx, cy), "the pointer leaves: the list goes");
}

// (Stage 1812) at a person's pace: take a vessel, carry it, put it down: its title is there in every frame and moves with it, nothing jumps
TEST_CASE("at a person's pace, a vessel carried keeps its title in every frame, and it moves with the vessel (Stage 1812)") {
	Person p("layers");
	float vx = 0.0f, vy = 0.0f, tx = 0.0f, ty = 0.0f;
	REQUIRE(p.ui->locate("item:beaker", vx, vy));
	p.reach(vx, vy, 0.7, 0.3);
	REQUIRE(p.ui->locate("vessel-title:beaker", tx, ty));
	(void)ty;
	p.ui->pointer(p.x, p.y, true);
	p.ui->frame(1.0 / 60.0);
	p.ui->draw();
	float last_x = tx, last_y = ty, pstep_x = 0.0f, pstep_y = 0.0f;
	for (int k = 1; k <= 60; ++k) {
		p.x = vx + 3.0f * static_cast<float>(k);
		p.y = vy + 1.0f * static_cast<float>(k);
		p.ui->pointer(p.x, p.y, true);
		p.ui->frame(1.0 / 60.0);
		p.ui->draw();
		float nx = 0.0f, ny = 0.0f;
		REQUIRE_MESSAGE(p.ui->locate("vessel-title:beaker", nx, ny), "the title is there in frame " << k << " of the carry");
		const float sx = nx - last_x, sy = ny - last_y; // (this frame's step: the hand's 3,1 and the vessel's own lift and glide into the hand, as the vessel itself moves: the title is never left behind or out)
		CHECK_MESSAGE(std::max(std::fabs(sx - pstep_x), std::fabs(sy - pstep_y)) < 30.0f, "the title jumped in frame " << k << ": " << sx << "," << sy << " after " << pstep_x << "," << pstep_y);
		pstep_x = sx;
		pstep_y = sy;
		last_x = nx;
		last_y = ny;
	}
	CHECK_MESSAGE(last_x > tx + 100.0f, "the title went with the vessel");
	p.ui->pointer(p.x, p.y, false);
	for (int k = 0; k < 30; ++k) {
		p.ui->frame(1.0 / 60.0);
		p.ui->draw();
		float nx = 0.0f, ny = 0.0f;
		REQUIRE_MESSAGE(p.ui->locate("vessel-title:beaker", nx, ny), "the title is there after the set-down, frame " << k);
	}
}

// (Stage 1812, the inbox q2209) the title is held to the SEEN vessel in every frame, whichever way it is taken: pressed and dragged, or clicked, carried and clicked
TEST_CASE("at a person's pace, a title stays over the vessel seen, in every frame, taken by a drag or by a click (Stage 1812)") {
	for (const bool by_click : {false, true}) {
		const std::string way = by_click ? "click: " : "drag: ";
		Person p("layers");
		float vx = 0.0f, vy = 0.0f, tx = 0.0f, ty = 0.0f;
		REQUIRE(p.ui->locate("item:beaker", vx, vy));
		p.reach(vx, vy, 0.7, 0.3);
		REQUIRE(p.ui->locate("vessel-title:beaker", tx, ty));
		const float dx0 = tx - vx;
		auto step = [&](bool down) {
			p.ui->pointer(p.x, p.y, down);
			p.ui->frame(1.0 / 60.0);
			p.ui->draw();
		};
		auto follows = [&](int k, const char *where) {
			float nx = 0.0f, ny = 0.0f, ix = 0.0f, iy = 0.0f;
			REQUIRE_MESSAGE(p.ui->locate("vessel-title:beaker", nx, ny), way << where << " frame " << k << ": no title");
			REQUIRE(p.ui->locate("seen:beaker", ix, iy));
			CHECK_MESSAGE(std::fabs((nx - ix) - dx0) < 8.0f, way << where << " frame " << k << ": the title's middle is " << (nx - ix) << " px from the vessel's axis, it began at " << dx0);
			CHECK_MESSAGE(std::fabs(ny - iy) < std::fabs(ty - vy) + 40.0f, way << where << " frame " << k << ": the title is " << (ny - iy) << " px under the vessel's middle");
		};
		if (by_click) {
			step(true);
			step(false);
		} else {
			step(true);
		}
		for (int k = 1; k <= 60; ++k) {
			p.x = vx + 3.0f * static_cast<float>(k);
			p.y = vy + 1.5f * static_cast<float>(k);
			step(!by_click);
			follows(k, "carry");
			if (k == 60) { // (Stage 1832, owed from 1812) the vessel MOVED: a take that failed would keep the title over a vessel that stayed, and pass
				float sx = 0.0f, sy = 0.0f;
				REQUIRE(p.ui->locate("seen:beaker", sx, sy));
				CHECK_MESSAGE(std::hypot(sx - vx, sy - vy) > 100.0f, way << "the vessel seen did not move with the hand: " << (sx - vx) << "," << (sy - vy) << " from its start");
			}
		}
		if (by_click) {
			step(true);
		}
		step(false);
		for (int k = 0; k < 40; ++k) {
			step(false);
			follows(k, "set-down");
		}
	}
}

// (Stage 1812, the inbox q2209) a bench that hides the mass: each share reads "? %" and the rows are by name, so that the order tells nothing of the mass
TEST_CASE("at a person's pace, a bench hiding the mass lists its parts as '? %', by name (Stage 1812)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "limits": {"secret": [{"hides": ["mass"]}]}, "items": [
		{"id": "cup", "at": [8, 2], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 20,
			"contents": {"water": {"g": 100}, "sodium_chloride": {"g": 10}, "ethanol": {"g": 5}}}],
		"goals": [{"id": "wet", "name": "hand it in", "slot": 1, "terms": [{"quantity": {"what": "water", "measure": "g"}, "compare": "at_least", "value": 10}]}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	ui->whole_view();
	for (int k = 0; k < 60; ++k) {
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	float tx = 0.0f, ty = 0.0f;
	REQUIRE(ui->locate("vessel-title:cup", tx, ty));
	for (int k = 0; k < 90; ++k) {
		ui->pointer(tx, ty, false);
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	std::vector<std::string> words;
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name.rfind("parts-card:", 0) == 0 && e.name != "parts-card:card") {
			words.push_back(e.label);
		}
	}
	REQUIRE_MESSAGE(words.size() >= 3, "the parts listed: " << words.size());
	for (const std::string &w : words) {
		CHECK_MESSAGE(w.rfind("? %", 0) == 0, "no share told: " << w);
	}
	CHECK_MESSAGE(words[0].find("  water  ") == std::string::npos, "by name, not by mass: the heaviest part (water) does not lead: " << words[0]);
}
