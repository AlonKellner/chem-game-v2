// (Stage 1509) Puzzle 52 rebuilt (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 4, round 3):
// sharp, or deep? 1 M hydrochloric acid against 5 M vinegar, 4 g of chalk in each dish. Replaces Stage 1308's 52 case and
// Stage 1309's second-portion case (the bench they played changed). Each puzzle stage's tests in a file of their own.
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
nlohmann::json pour_ml(const std::string &from, const std::string &to, double ml) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
}
nlohmann::json tip(const char *from, const char *to, const char *species) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "all", true } };
}
nlohmann::json stir(const char *vessel, bool on) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", on } };
}
nlohmann::json submit(const char *cup) {
	return nlohmann::json{ { "do", "submit" }, { "item", cup }, { "slot", 1 } };
}
lab::ItemView item(const lab::Lab &l, const std::string &id) { // (a copy: view() is made anew each call)
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != v.items.end());
	return *it;
}
double grams_in(const lab::Lab &l, const std::string &id, const std::string &species) {
	return lab::grams(item(l, id), species);
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}

constexpr const char *BENCH = "data/puzzles/sharp_or_deep.json";

// a dish of chalk tipped into a cup and stirred for half an hour; nothing runs over (the cup's water kept)
void eat(lab::Lab &l, const char *dish, const char *cup) {
	const double water = grams_in(l, cup, "water");
	must(l, tip(dish, cup, "calcium_carbonate"));
	must(l, stir(cup, true));
	must(l, wait_s(300));
	MESSAGE("  " << std::string(dish) << " into " << std::string(cup) << ", 5 min: " << grams_in(l, cup, "calcium_carbonate") << " g of chalk left");
	must(l, wait_s(1500));
	MESSAGE("  30 min: " << grams_in(l, cup, "calcium_carbonate") << " g of chalk left, " << grams_in(l, cup, "calcium_ion") << " g of calcium in it, pH " << item(l, cup).ph.value_or(-1));
	CHECK(grams_in(l, cup, "water") > water - 0.5); // (the fizz did not foam over)
}

} // namespace

TEST_CASE("puzzles: 52, sharp or deep, rebuilt: rust dissolves in 1 M hydrochloric acid and lies in 5 M vinegar, yet the acid eats only some 2.25 g of the 4 g of chalk and the vinegar all of it (Stage 1509)") {
	const auto play = [](const char *cup) {
		auto l = bench_of(BENCH);
		must(*l, pour_ml(cup, "t1", 5));
		must(*l, tip("rust_1", "t1", "iron_iii_hydroxide"));
		must(*l, wait_s(300));
		MESSAGE(std::string(cup) << ": rust in 5 mL, " << grams_in(*l, "t1", "iron_iii_hydroxide") << " g of 0.02 left (pH " << item(*l, cup).ph.value_or(-1) << ")");
		eat(*l, "chalk", cup);
		must(*l, submit(cup));
		return l;
	};
	auto sharp = play("cup_a");
	CHECK(grams_in(*sharp, "t1", "iron_iii_hydroxide") < 0.001); // (it takes the rust)
	CHECK(grams_in(*sharp, "cup_a", "calcium_carbonate") > 1.0); // (1.75 g by the sums: 45 mL of 1 M take 2.25 g)
	CHECK_FALSE(all_met(*sharp));
	auto deep = play("cup_b");
	CHECK(grams_in(*deep, "t1", "iron_iii_hydroxide") > 0.017); // (it lies: 85 % or more left, set before the run)
	CHECK(all_met(*deep));
}

TEST_CASE("puzzles: 52's second portion, rebuilt: the acid tried first, the fresh dish into the vinegar meets it; or the vinegar poured onto the acid's leftover chalk (Stage 1509)") {
	const auto first = [](lab::Lab &l) {
		eat(l, "chalk", "cup_a");
		CHECK(grams_in(l, "cup_a", "calcium_carbonate") > 1.0);
		CHECK(grams_in(l, "cup_a", "calcium_ion") < 0.0396 * 40.078); // (A alone never holds the goal's calcium: 0.025 mol at most)
	};
	auto fresh = bench_of(BENCH);
	first(*fresh);
	eat(*fresh, "chalk_2", "cup_b");
	must(*fresh, submit("cup_b"));
	CHECK(all_met(*fresh));

	auto joined = bench_of(BENCH);
	first(*joined);
	must(*joined, pour("cup_b", "cup_a"));
	must(*joined, wait_s(1800));
	MESSAGE("the vinegar onto A's chalk: " << grams_in(*joined, "cup_a", "calcium_carbonate") << " g of chalk left");
	must(*joined, submit("cup_a"));
	CHECK(all_met(*joined));
}
