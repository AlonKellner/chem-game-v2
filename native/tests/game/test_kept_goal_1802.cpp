// (Stage 1802, GAME_SPEC §13.5 "A kept goal"; the user, 2026-12-25, of "Copper, there and back": "The goals could be intermediate, things
// like "1g of copper oxide", then "1g of blue flakes", then "1g of red copper", each at a distinct stage") a goal declared "kept" stays
// met once it has been, though what met it goes on and is changed; the puzzle that asks it, and the ways round it.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <optional>
#include <string>

namespace {

using nlohmann::json;

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void run(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
json wait_s(double s) {
	return { { "do", "wait" }, { "seconds", s } };
}
json tip(const std::string &from, const std::string &to, const char *species, double g = 0.0) {
	json c{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species } };
	if (g > 0.0) {
		c["g"] = g;
	} else {
		c["all"] = true;
	}
	return c;
}
lab::Goal goal(const lab::Lab &l, const std::string &id) {
	for (const lab::Goal &g : l.view().goals) {
		if (g.id == id) {
			return g;
		}
	}
	FAIL("no goal " << id);
	return {};
}
double grams_in(const lab::Lab &l, const std::string &id, const char *species) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return lab::grams(i, species);
		}
	}
	return -1.0;
}

// 6 g of sand in a cup beside an empty one; two goals of the same words on the empty one, the first kept
std::string sands(const std::string &kept = R"("kept": true, )") {
	return R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "a", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "contents": {"quartz": {"g": 6, "particles": 600}}},
		{"id": "b", "at": [8, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80}],
	"goals": [{"id": "once", "name": "sand there once", "slot": 1, "item": "b", )" +
			kept + R"("terms": [{"quantity": {"what": "quartz", "measure": "g"}, "compare": "at_least", "value": 5}]},
		{"id": "now", "name": "sand there now", "slot": 2, "item": "b", "terms": [{"quantity": {"what": "quartz", "measure": "g"}, "compare": "at_least", "value": 5}]}]})";
}

std::optional<lab::a11y::Element> element(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e;
		}
	}
	return std::nullopt;
}

} // namespace

TEST_CASE("kept goal: once met it stays met when what met it is gone, where the same goal not kept is not; the bench begun again has neither (Stage 1802)") {
	auto l = open(sands());
	run(*l, wait_s(1));
	CHECK_FALSE(goal(*l, "once").met);
	run(*l, tip("a", "b", "quartz"));
	run(*l, wait_s(2));
	CHECK(goal(*l, "once").met);
	CHECK(goal(*l, "now").met);
	run(*l, tip("b", "a", "quartz"));
	run(*l, wait_s(2));
	REQUIRE(grams_in(*l, "b", "quartz") < 0.1);
	CHECK(goal(*l, "once").met);
	CHECK(goal(*l, "once").progress == 1.0);
	CHECK_FALSE(goal(*l, "now").met);
	auto fresh = open(sands());
	run(*fresh, wait_s(1));
	CHECK_FALSE(goal(*fresh, "once").met);
}

TEST_CASE("kept goal: a save holds what was reached, one made before it was met goes back to not met, a save without the field loads with its goals live, and a bench without a kept goal saves no word of it (Stage 1802)") {
	auto l = open(sands());
	run(*l, wait_s(1));
	const std::string before = l->save();
	run(*l, tip("a", "b", "quartz"));
	run(*l, wait_s(2));
	run(*l, tip("b", "a", "quartz"));
	run(*l, wait_s(2));
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(goal(*again, "once").met);
	CHECK(again->save() == l->save());
	run(*again, wait_s(2));
	CHECK(goal(*again, "once").met);
	auto back = lab::Lab::load(before, why); // (gone back to before it was met: not met)
	REQUIRE_MESSAGE(back != nullptr, why);
	run(*back, wait_s(2));
	CHECK_FALSE(goal(*back, "once").met);
	auto plain = open(sands(""));
	run(*plain, tip("a", "b", "quartz"));
	run(*plain, wait_s(2));
	auto old = lab::Lab::load(plain->save(), why); // (as a save made before this stage: without the field its goals are live)
	REQUIRE_MESSAGE(old != nullptr, why);
	CHECK(goal(*old, "once").met);
	run(*old, tip("b", "a", "quartz"));
	run(*old, wait_s(2));
	CHECK_FALSE(goal(*old, "once").met);
	for (const char *key : { "\"kept\"", "\"reached\"" }) {
		CHECK(l->save().find(key) != std::string::npos);
		CHECK(plain->save().find(key) == std::string::npos);
	}
}

TEST_CASE("kept goal: a safety goal once reached is not lost by a later burn; not kept, it is (Stage 1802)") {
	for (const bool kept : { true, false }) {
		CAPTURE(kept);
		auto l = open(std::string(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
			{"id": "hot", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "celsius": 90, "contents": {"water": {"g": 200}}}],
			"goals": [{"id": "whole", "name": "no burn", "slot": 1, "item": "hot", )") +
				(kept ? R"("kept": true, )" : "") + R"("terms": [{"quantity": {"what": "hands"}, "compare": "at_least", "value": 0.99}]}]})");
		run(*l, wait_s(1));
		REQUIRE(goal(*l, "whole").met);
		run(*l, { { "do", "lift" }, { "item", "hot" } });
		run(*l, wait_s(120));
		CHECK(goal(*l, "whole").met == kept);
		CHECK(goal(*l, "whole").lost == !kept);
	}
}

TEST_CASE("kept goal: \"kept\" is true or false; anything else is refused as the bench opens (Stage 1802)") {
	std::string why;
	CHECK(lab::Lab::open(sands(R"("kept": "yes", )"), why) == nullptr);
	CHECK_MESSAGE(why.find("kept") != std::string::npos, why);
}

TEST_CASE("solid share: a goal by a species' share of the solids counts every other solid and not the water (Stage 1802)") {
	for (const char *other : { "iron", "iron_iii_hydroxide", "copper_oxide", "quartz", "" }) {
		CAPTURE(other);
		const std::string add = *other != '\0' ? std::string(R"(, ")") + other + R"(": {"g": 0.02, "particles": 1000})" : std::string();
		auto l = open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
			{"id": "a", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "contents": {"water": {"g": 5}, "copper": {"g": 1.2, "particles": 100000})" +
				add + R"(}}], "goals": [{"id": "clean", "name": "clean", "slot": 1, "item": "a", "terms": [{"quantity": {"what": "copper", "measure": "solid_share"}, "compare": "at_least", "value": 99}]}]})");
		run(*l, wait_s(0.1));
		CHECK(goal(*l, "clean").met == (*other == '\0'));
	}
}

namespace {

void heated(lab::Lab &l, const char *vessel, double valve) {
	run(l, { { "do", "heat" }, { "burner", "burner" }, { "vessel", vessel } });
	run(l, { { "do", "valve" }, { "burner", "burner" }, { "to", valve } });
}
void unheated(lab::Lab &l) {
	run(l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	run(l, { { "do", "unheat" }, { "burner", "burner" } });
}
json solution() {
	return json::parse(pupil::read("native/tests/data/puzzle_solutions.json")).at("solutions").at("copper_round");
}

} // namespace

TEST_CASE("puzzle Copper, there and back: its goals are met one after the other on one chain of copper, each with a sixth to spare, and the first two say done when their copper has gone on (Stage 1802)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/copper_round.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	double most[3] = { 0.0, 0.0, 0.0 };
	int met_at[3] = { -1, -1, -1 };
	const char *ids[3] = { "black", "flakes", "red" };
	int step = 0;
	for (const json &c : solution()) {
		run(ui->lab(), c);
		const lab::LabView v = ui->lab().view();
		double black = 0.0, flakes = 0.0;
		for (const lab::ItemView &i : v.items) {
			black += lab::grams(i, "copper_oxide");
			flakes += lab::grams(i, "copper_hydroxide");
		}
		most[0] = std::max(most[0], black);
		most[1] = std::max(most[1], flakes);
		for (int k = 0; k < 3; ++k) {
			if (met_at[k] < 0 && goal(ui->lab(), ids[k]).met) {
				met_at[k] = step;
			}
		}
		++step;
	}
	most[2] = grams_in(ui->lab(), "funnel_2", "copper");
	MESSAGE("the most of each: black " << most[0] << " g, flakes " << most[1] << " g, red " << most[2] << " g");
	for (const double g : most) {
		CHECK(g > 1.15);
	}
	CHECK(met_at[0] >= 0);
	CHECK(met_at[1] > met_at[0]);
	CHECK(met_at[2] > met_at[1]);
	for (int f = 0; f < 60; ++f) {
		ui->frame(1.0 / 60.0);
	}
	for (const char *id : ids) {
		CAPTURE(id);
		const auto e = element(*ui, std::string("goals:") + id);
		REQUIRE(e);
		CHECK(e->value == "met");
	}
}

TEST_CASE("puzzle Copper, there and back: red dust never burnt and put on the second funnel meets the last goal alone and solves nothing (Stage 1802)") {
	auto l = open(pupil::read("data/puzzles/copper_round.json"));
	run(*l, tip("dish", "funnel_2", "copper"));
	run(*l, wait_s(5));
	CHECK(goal(*l, "red").met);
	CHECK_FALSE(goal(*l, "black").met);
	CHECK_FALSE(goal(*l, "flakes").met);
	CHECK(goal(*l, "black").progress < 0.05);
}

TEST_CASE("puzzle Copper, there and back: half the dust burnt makes too little black; the rest kept red can't stand in for what must come home (Stage 1802)") {
	auto l = open(pupil::read("data/puzzles/copper_round.json"));
	run(*l, tip("dish", "funnel_2", "copper", 0.6));
	heated(*l, "dish", 1.0);
	run(*l, wait_s(1200));
	unheated(*l);
	CHECK(grams_in(*l, "dish", "copper_oxide") < 0.8);
	CHECK_FALSE(goal(*l, "black").met);
	CHECK_FALSE(goal(*l, "red").met); // (0.6 g of the 1)
	// and black is no blue flakes, nor what is dissolved either: 1 g of each form must have been
	CHECK_FALSE(goal(*l, "flakes").met);
	CHECK(goal(*l, "flakes").progress == doctest::Approx(0.0));
}
