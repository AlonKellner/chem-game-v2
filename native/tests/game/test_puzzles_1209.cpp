// (Stage 1209, GAME_SPEC §13.5 "A spoilt bench"; puzzle system 7) its tests in a file of their own (the inbox,
// 2026-12-24 22:24: each puzzle stage's), out of test_puzzles.cpp, where every puzzle stage met it.
#include "lab/lab.hpp"
#include "lab/a11y.hpp"
#include "lab/conditions.hpp"
#include "lab/hand.hpp"
#include "lab/text_player.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

std::unique_ptr<lab::Lab> bench_of(const std::string &path) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(path), why);
	REQUIRE_MESSAGE(l != nullptr, path << ": " << why);
	return l;
}

void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}

nlohmann::json pour(const char *from, const char *to, double ml = 0.0) {
	nlohmann::json c{ { "do", "pour" }, { "from", from }, { "to", to } };
	if (ml > 0.0) {
		c["ml"] = ml;
	} else {
		c["all"] = true;
	}
	return c;
}

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

} // namespace

// (Stage 1209, GAME_SPEC §13.5 "A spoilt bench"; puzzle system 7) a declared mistake met spoils the bench for good, said
// once, kept by a save; a bench without one, or a right move, spoils nothing
TEST_CASE("puzzles: 2's mistake, the acid onto the water, spoils the bench, said once and kept; the right moves spoil nothing (Stage 1209)") {
	auto l = bench_of("data/puzzles/one_cup_short.json");
	REQUIRE(l->view().spoils.size() == 3);
	for (const lab::Goal &s : l->view().spoils) {
		CHECK_FALSE(s.spoilt);
		CHECK_FALSE(s.hint.empty());
	}
	must(*l, pour("cup_b", "cup_a")); // the oil onto the water: a right move
	must(*l, nlohmann::json{ { "do", "wait" }, { "seconds", 30 } });
	for (const lab::Goal &s : l->view().spoils) {
		CHECK_FALSE(s.spoilt);
	}
	auto bad = bench_of("data/puzzles/one_cup_short.json");
	must(*bad, pour("cup_c", "cup_a")); // the acid onto the water
	must(*bad, nlohmann::json{ { "do", "wait" }, { "seconds", 30 } });
	const auto spoilt = [](const lab::Lab &x, const std::string &id) {
		for (const lab::Goal &s : x.view().spoils) {
			if (s.id == id) {
				return s.spoilt;
			}
		}
		return false;
	};
	CHECK(spoilt(*bad, "mixed_cup_a"));
	CHECK_FALSE(spoilt(*bad, "mixed_cup_b"));
	int said = 0;
	for (const lab::Notice &n : bad->view().notices) {
		said += n.says == "the bench is spoilt: the acid met the water in cup A" ? 1 : 0;
	}
	CHECK(said == 1);
	// for good: poured back out, still spoilt; kept by a save
	must(*bad, pour("cup_a", "cup_c", 40));
	must(*bad, nlohmann::json{ { "do", "wait" }, { "seconds", 30 } });
	CHECK(spoilt(*bad, "mixed_cup_a"));
	std::string why;
	auto again = lab::Lab::load(bad->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(spoilt(*again, "mixed_cup_a"));
	CHECK(again->view().spoils.size() == 3);
	// a spoil with no hint is refused
	nlohmann::json doc = nlohmann::json::parse(pupil::read("data/puzzles/one_cup_short.json"));
	doc["spoils"][0].erase("hint");
	CHECK(lab::Lab::open(doc.dump(), why) == nullptr);
}

// (the inbox's rule since 779: what a person does, played at a person's pace, frame by frame through Ui::locate) the
// mistake made by hand, the card with its hint, "start again" (the bench fresh), the mistake again and "go on"
TEST_CASE("puzzles: a spoilt bench at a person's pace: the acid poured onto the water by hand, the card with its hint, start again gives the bench fresh, go on keeps it (Stage 1209)") {
	std::string why;
	lab::Pupil p;
	p.ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(p.ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	p.frames(2);
	const auto click = [&](const std::string &what) {
		lab::TutorialGesture g;
		g.what = what;
		REQUIRE_MESSAGE(p.person(g, why), what << ": " << why);
		p.frames(10);
	};
	click("menu:experiments");
	click("menu:puzzles");
	click("experiment:one_cup_short");
	const auto held = [&](const std::string &from, const std::string &to, const std::function<bool()> &until) {
		const lab::ItemView v = *p.item(from);
		const std::string home = "square:" + std::to_string(v.col) + "," + std::to_string(v.row);
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		REQUIRE(p.ui->locate("item:" + from, x0, y0));
		p.move(x0 - 200, y0 - 100, x0, y0, false);
		p.ui->pointer(x0, y0, true);
		p.frame(1.0 / 60.0);
		p.ui->pointer(x0, y0, false);
		p.frames(10);
		REQUIRE_MESSAGE(p.target("item:" + to, x1, y1, why), why);
		p.move(x0, y0, x1, y1, false);
		p.ui->pointer(x1, y1, true);
		int f = 0;
		for (; f < 60 * 60 && !until(); ++f) {
			p.frame(1.0 / 60.0);
		}
		p.ui->pointer(x1, y1, false);
		CHECK_MESSAGE(f < 60 * 60, from << " into " << to << ": never what it asks");
		p.frames(120);
		float hx = 0, hy = 0;
		if (p.ui->locate(home, hx, hy) && p.ui->hand_busy()) {
			click(home);
		}
	};
	const auto acid_in_a = [&] { return lab::grams(*p.item("cup_a"), "chloride_ion") > 0.2; };
	float x = 0, y = 0;
	CHECK_FALSE(p.ui->locate("spoilt:again", x, y));
	held("cup_c", "cup_a", acid_in_a); // the mistake: the acid onto A's water
	p.frames(60);
	CHECK(p.drawn("The bench is spoilt"));
	CHECK(p.drawn("the acid met the water in cup A"));
	CHECK(p.drawn("Hint: Water and acid never part"));
	REQUIRE(p.ui->locate("spoilt:again", x, y));
	CHECK(p.ui->locate("spoilt:on", x, y));
	std::set<std::string> told; // (Stage 1438) told, to who plays by the keyboard, a reader or by hand: the card takes every press
	for (const lab::a11y::Element &e : p.ui->elements()) {
		told.insert(e.name);
		if (e.name == "spoilt:card") {
			CHECK(e.label == "The bench is spoilt");
			CHECK(e.value.find("Hint: Water and acid never part") != std::string::npos);
		}
	}
	CHECK(told == std::set<std::string>{ "spoilt:card", "spoilt:again", "spoilt:on" });
	click("spoilt:again"); // a fresh start
	p.frames(30);
	CHECK_FALSE(p.drawn("The bench is spoilt"));
	CHECK(lab::grams(*p.item("cup_a"), "chloride_ion") < 1e-9);
	CHECK(p.item("cup_c")->liquid_ml > 35.0);
	for (const lab::Goal &s : p.ui->lab().view().spoils) {
		CHECK_FALSE(s.spoilt);
	}
	held("cup_c", "cup_a", acid_in_a); // the mistake again, and gone on from
	p.frames(60);
	REQUIRE(p.ui->locate("spoilt:on", x, y));
	click("spoilt:on");
	p.frames(30);
	CHECK_FALSE(p.drawn("The bench is spoilt"));
	CHECK(lab::grams(*p.item("cup_a"), "chloride_ion") > 0.2); // the bench as it was
	CHECK_FALSE(p.ui->locate("spoilt:again", x, y));
}
