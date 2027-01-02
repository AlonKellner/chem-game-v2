// (Stage 1761) Puzzles 46, 47 and 50 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): ten times thinner,
// ten thousand times thinner, which acids eat rust. Each one's solution, its room, and its wrong ways.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <tuple>

namespace {

using nlohmann::json;

std::unique_ptr<lab::Lab> bench(const char *id) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(std::string("data/puzzles/") + id + ".json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != v.items.end());
	return *it;
}
double grams_in(const lab::Lab &l, const std::string &id, const std::string &species) {
	return lab::grams(item(l, id), species);
}
double ph(const lab::Lab &l, const std::string &id) {
	return item(l, id).ph.value_or(-9);
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}
void wait_s(lab::Lab &l, double s) {
	must(l, { { "do", "wait" }, { "seconds", s } });
}
void pour(lab::Lab &l, const char *from, const char *to, double ml) {
	must(l, { { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } });
}
// (Stage 1868: a tap in place of the jug) the vessel under it, and `ml` more of water from it
void water(lab::Lab &l, const char *to, int col, int row, double ml) {
	must(l, { { "do", "place" }, { "item", to }, { "at", { col, row } } });
	must(l, { { "do", "fill" }, { "tap", "tap" }, { "to_ml", item(l, to).liquid_ml + ml } });
	wait_s(l, 10);
}
void pour_all(lab::Lab &l, const char *from, const char *to) {
	must(l, { { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } });
}
void mixed(lab::Lab &l, const char *vessel) {
	must(l, { { "do", "stir" }, { "vessel", vessel }, { "on", true } });
	wait_s(l, 30);
	must(l, { { "do", "stir" }, { "vessel", vessel }, { "on", false } });
}
void pinch(lab::Lab &l, const char *from, const char *to, const char *species, double g) {
	must(l, { { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "g", g } });
}

} // namespace

TEST_CASE("puzzles: 46, ten times thinner: one part of acid in ten is pH 2, a rough measure too; half and half is not (Stage 1761)") {
	for (const auto &[acid, pure, won] : { std::tuple{ 10.0, 90.0, true }, std::tuple{ 8.0, 92.0, true }, std::tuple{ 13.0, 87.0, true }, std::tuple{ 50.0, 50.0, false } }) {
		CAPTURE(acid);
		auto l = bench("ten_times");
		CHECK_FALSE(all_met(*l));
		pour(*l, "acid", "cup", acid);
		CHECK_FALSE(all_met(*l));
		water(*l, "cup", 26, 22, pure);
		mixed(*l, "cup");
		MESSAGE(acid << " mL of acid and " << pure << " mL of water: pH " << ph(*l, "cup"));
		CHECK(all_met(*l) == won);
	}
}

TEST_CASE("puzzles: 47, ten thousand times thinner: a hundred times, and a hundred times again; it stays so for an hour (Stage 1761)") {
	auto l = bench("ten_thousand_times");
	pour(*l, "acid", "cup_1", 1);
	pour(*l, "jug", "cup_1", 99);
	mixed(*l, "cup_1");
	CHECK(ph(*l, "cup_1") == doctest::Approx(2.0).epsilon(0.05));
	CHECK_FALSE(all_met(*l));
	pour(*l, "cup_1", "cup", 1);
	pour(*l, "jug", "cup", 99);
	mixed(*l, "cup");
	MESSAGE("pH " << ph(*l, "cup"));
	CHECK(all_met(*l));
	wait_s(*l, 3600);
	CHECK(all_met(*l)); // (the air's carbon dioxide does not move it)
}

TEST_CASE("puzzles: 47, ten thousand times thinner: in one step the least pour is too much, in the fullest cup and in all the water there is (Stage 1761)") {
	{
		auto l = bench("ten_thousand_times");
		pour(*l, "acid", "cup", 0.01); // (less than a drop is asked: a drop comes)
		pour(*l, "jug", "cup", 250);
		mixed(*l, "cup");
		MESSAGE("a drop in the fullest cup: pH " << ph(*l, "cup"));
		CHECK_FALSE(all_met(*l));
	}
	{
		auto l = bench("ten_thousand_times");
		pour(*l, "acid", "jug", 0.01);
		mixed(*l, "jug");
		pour(*l, "jug", "cup", 200);
		wait_s(*l, 30);
		MESSAGE("a drop in all the water: pH " << ph(*l, "cup"));
		CHECK_FALSE(all_met(*l));
	}
}

TEST_CASE("puzzles: 50, which acids eat rust: chalk goes in all four, rust in two alone; each pair to its jug (Stage 1761)") {
	auto l = bench("rust_tells");
	const char *const CUPS[] = { "cup_1", "cup_2", "cup_3", "cup_4" };
	const char *const CHALK[] = { "t1", "t2", "t3", "t4" };
	const char *const RUST[] = { "t5", "t6", "t7", "t8" };
	const bool STRONG[] = { true, false, false, true };
	for (int k = 0; k < 4; ++k) {
		CAPTURE(k);
		pour(*l, CUPS[k], CHALK[k], 3);
		pinch(*l, "chalk", CHALK[k], "calcium_carbonate", 0.05);
		pour(*l, CUPS[k], RUST[k], 3);
		pinch(*l, "rust", RUST[k], "iron_iii_hydroxide", 0.01);
	}
	wait_s(*l, 600);
	for (int k = 0; k < 4; ++k) {
		CAPTURE(k);
		CHECK(grams_in(*l, CHALK[k], "calcium_carbonate") < 0.005); // (all are acid)
		if (STRONG[k]) {
			CHECK(grams_in(*l, RUST[k], "iron_iii_hydroxide") < 0.0005);
		} else {
			CHECK(grams_in(*l, RUST[k], "iron_iii_hydroxide") > 0.009);
		}
	}
	CHECK_FALSE(all_met(*l));
	for (int k = 0; k < 4; ++k) {
		pour_all(*l, CUPS[k], STRONG[k] ? "jug_strong" : "jug_vinegar");
	}
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 50, which acids eat rust: any other sharing out of the cups does not win (Stage 1761)") {
	for (int way = 0; way < 16; ++way) {
		if (way == 0b1001) { // (cups 1 and 4, the strong ones)
			continue;
		}
		CAPTURE(way);
		auto l = bench("rust_tells");
		const char *const CUPS[] = { "cup_1", "cup_2", "cup_3", "cup_4" };
		for (int k = 0; k < 4; ++k) {
			pour_all(*l, CUPS[k], (way >> k & 1) != 0 ? "jug_strong" : "jug_vinegar");
		}
		CHECK_FALSE(all_met(*l));
	}
}
