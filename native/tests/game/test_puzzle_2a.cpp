// (Stage 1615; docs/roadmap/PUZZLE_WALKTHROUGHS.md "Move things, and wear the gear", 2a "Carry it safely"; the user's first puzzle,
// before any pour): it opens the list, its bench puts out the four pieces of gear and three marks, and a person carries each
// beaker to its mark with the four bars whole. The second form (Stage 1645): the bench's rule is that no heat reaches the hands (every bar at least 0.99).
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

void walk(lab::Ui &ui, float &px, float &py, float x, float y, int frames = 24) {
	for (int f = 1; f <= frames; ++f) {
		const float s = static_cast<float>(f) / static_cast<float>(frames);
		ui.pointer(px + (x - px) * s, py + (y - py) * s, false);
		ui.frame(1.0 / 60.0);
	}
	px = x;
	py = y;
}

void click(lab::Ui &ui, float x, float y) {
	ui.pointer(x, y, true);
	ui.frame(1.0 / 60.0);
	ui.pointer(x, y, false);
	ui.frame(1.0 / 60.0);
}

std::optional<lab::a11y::Element> element(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e;
		}
	}
	return std::nullopt;
}

std::unique_ptr<lab::Ui> opened() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/carry_safely.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	return ui;
}

} // namespace

TEST_CASE("puzzle 2a: the game's list opens with it: the first puzzle listed is 2a, in a section of its own before the first pour (Stage 1615)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	const auto listed = ui->puzzle_list();
	REQUIRE(!listed.empty());
	CHECK(listed.front().id == "carry_safely");
	CHECK(listed.front().title == "2a. Carry it safely");
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	CHECK(catalogue.at("sections").front().at("id") == "safety");
	CHECK(catalogue.at("experiments").front().at("section") == "safety");
}

TEST_CASE("puzzle 2a: the bench puts out four pieces of gear, none worn, three marks A, B and C, and three beakers told by their words (Stage 1615)") {
	auto ui = opened();
	for (const char *piece : { "goggles", "lab_coat", "gloves", "gas_mask" }) {
		const auto g = element(*ui, std::string("gear:") + piece);
		REQUIRE_MESSAGE(g, piece);
		CHECK(g->value == "not worn");
	}
	for (const char *mark : { "spot_a", "spot_b", "spot_c" }) {
		CHECK(element(*ui, std::string("item:") + mark));
	}
	CHECK(element(*ui, "item:spot_a")->label == "mark A");
	CHECK(element(*ui, "item:spot_c")->label == "mark C");
	CHECK(ui->lab().view().goals.size() == 3);
	for (const lab::Goal &g : ui->lab().view().goals) {
		CHECK_FALSE(g.met);
	}
}

TEST_CASE("puzzle 2a: at a person's pace: gloves put on by the pill, each beaker carried to its mark in turn, the three goals met after their 2 s and the four bars whole (Stage 1615)") {
	auto ui = opened();
	float px = 960.0f, py = 540.0f, gx = 0.0f, gy = 0.0f;
	REQUIRE(ui->locate("gear:gloves", gx, gy));
	walk(*ui, px, py, gx, gy);
	click(*ui, gx, gy);
	CHECK(element(*ui, "gear:gloves")->value == "worn");
	const struct { const char *item, *mark; } trips[] = { { "empty", "spot_a" }, { "acid", "spot_b" }, { "hot", "spot_c" } };
	for (const auto &t : trips) {
		float ix = 0.0f, iy = 0.0f, mx = 0.0f, my = 0.0f;
		REQUIRE(ui->locate(std::string("item:") + t.item, ix, iy));
		REQUIRE(ui->locate(std::string("item:") + t.mark, mx, my));
		walk(*ui, px, py, ix, iy);
		click(*ui, ix, iy); // picked up
		walk(*ui, px, py, mx, my, 50);
		click(*ui, mx, my); // put down on the tape
		ui->frame(1.0 / 60.0);
		CHECK_MESSAGE(element(*ui, std::string("item:") + t.mark)->value == std::string("on it: ") + t.item, t.item);
	}
	for (int f = 0; f < 200; ++f) {
		ui->frame(1.0 / 60.0);
	}
	for (const lab::Goal &g : ui->lab().view().goals) {
		CHECK_MESSAGE(g.met, g.name);
	}
	for (const char *bar : { "safety:eyes", "safety:body", "safety:hands", "safety:lungs" }) {
		const auto b = element(*ui, bar);
		REQUIRE_MESSAGE(b, bar);
		CHECK_MESSAGE(b->value.rfind("100 %", 0) == 0, bar << " reads " << b->value);
	}
}

TEST_CASE("puzzle 2a: set down in the wrong place, a beaker leaves its goal unmet: the acid on A is not the acid on B (Stage 1615)") {
	auto ui = opened();
	float px = 960.0f, py = 540.0f, ix = 0.0f, iy = 0.0f, mx = 0.0f, my = 0.0f;
	REQUIRE(ui->locate("item:acid", ix, iy));
	REQUIRE(ui->locate("item:spot_a", mx, my));
	walk(*ui, px, py, ix, iy);
	click(*ui, ix, iy);
	walk(*ui, px, py, mx, my, 50);
	click(*ui, mx, my);
	ui->frame(1.0 / 60.0);
	CHECK(element(*ui, "item:spot_a")->value == "on it: acid"); // (it did stand there: the goal is unmet for the place)
	for (int f = 0; f < 200; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const auto goals = ui->lab().view().goals;
	const auto acid = std::find_if(goals.begin(), goals.end(), [](const lab::Goal &g) { return g.id == "acid_on_b"; });
	REQUIRE(acid != goals.end());
	CHECK_FALSE(acid->met);
}

// (Stage 1645) the second form: the hot beaker (82 C, Stage 1551) puts heat into a bare hand, and the goals hold the bars whole: "no heat reaches the hands", a lab rule, not a claim that a small reading is an injury
TEST_CASE("puzzle 2a: bare-handed, heat reaches the hands however quickly the hot beaker is carried, and its goal stays unmet; with gloves it is met (Stage 1645)") {
	for (const bool gloves : { false, true }) {
		INFO(gloves ? "gloves on" : "bare hands");
		auto ui = opened();
		float px = 960.0f, py = 540.0f, ix = 0.0f, iy = 0.0f, mx = 0.0f, my = 0.0f;
		if (gloves) {
			float gx = 0.0f, gy = 0.0f;
			REQUIRE(ui->locate("gear:gloves", gx, gy));
			walk(*ui, px, py, gx, gy);
			click(*ui, gx, gy);
		}
		REQUIRE(ui->locate("item:hot", ix, iy));
		REQUIRE(ui->locate("item:spot_c", mx, my));
		walk(*ui, px, py, ix, iy);
		click(*ui, ix, iy);
		walk(*ui, px, py, mx, my, 50); // 0.83 s: the quickest a person carries it across the bench
		click(*ui, mx, my);
		ui->frame(1.0 / 60.0);
		CHECK(element(*ui, "item:spot_c")->value == "on it: hot");
		for (int f = 0; f < 600; ++f) { // ten seconds more: the hands' bar heals slowly (1/600 a second); the worst state is Stage 1644's rule, so this test reads right after the carry and ten seconds on
			ui->frame(1.0 / 60.0);
		}
		const auto goals = ui->lab().view().goals;
		const auto hot = std::find_if(goals.begin(), goals.end(), [](const lab::Goal &g) { return g.id == "hot_on_c"; });
		REQUIRE(hot != goals.end());
		const std::string hands = element(*ui, "safety:hands")->value;
		MESSAGE((gloves ? "gloves: " : "bare: ") << "hands " << hands << ", goal met " << hot->met);
		CHECK(hot->met == gloves);
		CHECK((hands.rfind("100 %", 0) == 0) == gloves);
	}
}
