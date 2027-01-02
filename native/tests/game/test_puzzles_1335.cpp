// (Stage 1335) Puzzles 33, 41, 45 and 48 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): acid is
// used up by what it eats, so spent on purpose it is harmless; a cup once named becomes a tool;
// what a test cannot see, you can make it see; when the step is too coarse, thin what you pour. Each puzzle stage's
// tests in a file of their own.
#include "lab/lab.hpp"
#include "lab/conditions.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>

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
nlohmann::json pour(const char *from, const char *to) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } };
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
}
lab::ItemView item(const lab::Lab &l, const std::string &id) { // (a copy: view() is made anew each call)
	const lab::LabView v = l.view();
	const auto &items = v.items;
	const auto it = std::find_if(items.begin(), items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != items.end());
	return *it;
}
double grams_in(const lab::Lab &l, const std::string &id, const std::string &species) {
	return lab::grams(item(l, id), species);
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}

nlohmann::json stir(const char *vessel, bool on) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", on } };
}

nlohmann::json pour_ml(const char *from, const char *to, double ml) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}
// bromothymol blue's blue share
double blue_share(const lab::Lab &l, const std::string &id) {
	const double blue = grams_in(l, id, "bromothymol_blue_dianion"), yellow = grams_in(l, id, "bromothymol_blue_ion"); // (Stage 1336) the sodium salt's name not counted again
	return blue / std::max(blue + yellow, 1e-30);
}

} // namespace

TEST_CASE("puzzles: 33, spend the acid on the first pile: the acid on the second pile eats its chalk; spent on the first, it takes the second's salt and leaves its chalk (Stage 1335)") {
	auto straight = bench_of("data/puzzles/spend_the_acid.json");
	must(*straight, pour("acid", "pile_2"));
	must(*straight, stir("pile_2", true));
	must(*straight, wait_s(900));
	MESSAGE("the acid on the second pile: " << grams_in(*straight, "pile_2", "calcium_carbonate") << " g of chalk left");
	CHECK_FALSE(all_met(*straight));
	auto l = bench_of("data/puzzles/spend_the_acid.json");
	must(*l, pour("acid", "pile_1"));
	must(*l, stir("pile_1", true));
	must(*l, wait_s(900));
	MESSAGE("the acid spent on the first pile: " << grams_in(*l, "pile_1", "calcium_carbonate") << " g of chalk left, pH " << item(*l, "pile_1").ph.value_or(-1));
	must(*l, stir("pile_1", false));
	must(*l, wait_s(120));
	must(*l, pour("pile_1", "pile_2"));
	must(*l, stir("pile_2", true));
	must(*l, wait_s(600));
	must(*l, stir("pile_2", false));
	must(*l, wait_s(120));
	must(*l, pour("pile_2", "cup_1"));
	must(*l, wait_s(10));
	MESSAGE("the second pile: " << grams_in(*l, "pile_2", "calcium_carbonate") << " g of chalk, " << grams_in(*l, "pile_2", "sodium_chloride") << " g of salt solid, " << grams_in(*l, "pile_2", "water") << " g of water left with it");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 45, one dye and a little base: the dye alone leaves all four yellow; a drop of caustic soda turns the water blue and is used up in the acid (Stage 1335)") {
	const char *cups[] = { "cup_1", "cup_2", "cup_3", "cup_4" };
	const char *tubes[] = { "t1", "t2", "t3", "t4", "t5", "t6", "t7", "t8" };
	auto guess = bench_of("data/puzzles/one_dye_a_little_base.json");
	for (int i = 0; i < 4; ++i) {
		must(*guess, pour_ml(cups[i], tubes[i], 3));
		must(*guess, pour_ml("dye", tubes[i], 0.5));
	}
	must(*guess, wait_s(30));
	for (int i = 0; i < 4; ++i) {
		MESSAGE("the dye alone, " << std::string(cups[i]) << ": " << blue_share(*guess, tubes[i]) << " blue");
		CHECK(blue_share(*guess, tubes[i]) < 0.1);
	}
	must(*guess, pour("cup_1", "jug_acid")); // all alike: the first two called acid
	must(*guess, pour("cup_2", "jug_acid"));
	must(*guess, pour("cup_3", "jug_water"));
	must(*guess, pour("cup_4", "jug_water"));
	must(*guess, wait_s(10));
	CHECK_FALSE(all_met(*guess));

	auto l = bench_of("data/puzzles/one_dye_a_little_base.json");
	bool water[4] = {};
	for (int i = 0; i < 4; ++i) {
		must(*l, pour_ml(cups[i], tubes[i], 3));
		must(*l, pour_ml("dye", tubes[i], 0.5));
		must(*l, pour_ml("dropper", tubes[i], 0.05));
		must(*l, wait_s(30));
		water[i] = blue_share(*l, tubes[i]) > 0.5;
		MESSAGE(std::string(cups[i]) << " with a drop: " << blue_share(*l, tubes[i]) << " blue, pH " << item(*l, tubes[i]).ph.value_or(-1));
	}
	for (int i = 0; i < 4; ++i) {
		must(*l, pour(cups[i], water[i] ? "jug_water" : "jug_acid"));
	}
	must(*l, wait_s(10));
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 48, green: the smallest pour of the strong soda turns it blue; thinned a hundred times, poured a drop at a time, it stops at green (Stage 1335; Stage 1336 the green middle)") {
	auto strong = bench_of("data/puzzles/green.json");
	must(*strong, pour_ml("soda", "cup", 0.05));
	must(*strong, stir("cup", true));
	must(*strong, wait_s(30));
	MESSAGE("a drop of the strong soda: pH " << item(*strong, "cup").ph.value_or(-1) << ", " << blue_share(*strong, "cup") << " blue");
	CHECK_FALSE(all_met(*strong));

	auto l = bench_of("data/puzzles/green.json");
	must(*l, { { "do", "place" }, { "item", "cup_1" }, { "at", { 28, 22 } } }); // (Stage 1868: the tap in place of the jug)
	must(*l, { { "do", "fill" }, { "tap", "tap" }, { "to_ml", 99 } });
	must(*l, wait_s(10));
	must(*l, pour_ml("soda", "cup_1", 1));
	must(*l, stir("cup_1", true));
	must(*l, stir("cup", true));
	must(*l, wait_s(30));
	double poured = 0;
	while (poured < 3 && item(*l, "cup").ph.value_or(0) < 6.8) {
		must(*l, pour_ml("cup_1", "cup", 0.05));
		poured += 0.05;
		must(*l, wait_s(30));
	}
	MESSAGE("thinned soda poured: " << poured << " mL, pH " << item(*l, "cup").ph.value_or(-1) << ", " << blue_share(*l, "cup") << " blue");
	CHECK(all_met(*l));
	double more = 0;
	while (more < 3 && all_met(*l)) {
		must(*l, pour_ml("cup_1", "cup", 0.05));
		more += 0.05;
		must(*l, wait_s(30));
	}
	MESSAGE("past green after " << more << " mL more: pH " << item(*l, "cup").ph.value_or(-1) << ", " << blue_share(*l, "cup") << " blue");
	CHECK(more > 0.1);
}
