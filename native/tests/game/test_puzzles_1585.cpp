// (Stage 1585) Puzzle 55a, make these solids (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 4, the
// user's round 3 on 56): five pairs of clear waters, each pair poured together makes one solid; each filtered and handed in under
// its own name. Handed in under another's name, or two pairs in one cup, it is not met.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <initializer_list>
#include <memory>
#include <utility>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/make_solids.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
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
nlohmann::json stir(const char *vessel, bool on) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", on } };
}
nlohmann::json tip(const char *from, const char *to, const char *species) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "all", true } };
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
bool met(const lab::Lab &l, const std::string &goal) {
	const auto &g = l.view().goals;
	const auto it = std::find_if(g.begin(), g.end(), [&](const lab::Goal &x) { return x.id == goal; });
	REQUIRE(it != g.end());
	return it->met;
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}

constexpr const char *SOLIDS[] = { "calcium_carbonate", "barium_sulfate", "copper_hydroxide", "iron_iii_hydroxide", "zinc_hydroxide" };

// one cup of a pair into the other, stirred a while
void mixed(lab::Lab &l, const char *from, const char *to) {
	must(l, pour(from, to));
	must(l, stir(to, true));
	must(l, wait_s(120));
	must(l, stir(to, false));
	must(l, wait_s(30));
}
// poured through the funnel on the flask, what stayed behind tipped after it, drained; the funnel lifted off, handed in
void filtered_and_handed_in(lab::Lab &l, const char *cup, const char *funnel, const char *flask, int slot) {
	must(l, nlohmann::json{ { "do", "attach" }, { "item", funnel }, { "to", flask } });
	must(l, pour(cup, funnel));
	for (const char *s : SOLIDS) {
		if (grams_in(l, cup, s) > 0.0) {
			must(l, tip(cup, funnel, s));
		}
	}
	must(l, wait_s(300));
	MESSAGE(cup << " on " << funnel << ": " << grams_in(l, funnel, "calcium_carbonate") << " g chalk, " << grams_in(l, funnel, "barium_sulfate") << " g barium white, " << grams_in(l, funnel, "copper_hydroxide") << " g blue flakes, " << grams_in(l, funnel, "iron_iii_hydroxide") << " g rust, " << grams_in(l, funnel, "zinc_hydroxide") << " g zinc white; " << grams_in(l, cup, "water") << " g of water left in the cup" << "; water on the paper " << grams_in(l, funnel, "water") << " g");
	must(l, nlohmann::json{ { "do", "detach" }, { "item", funnel } });
	must(l, wait_s(30)); // (Stage 1319 mends a pour straight after a detach)
	must(l, nlohmann::json{ { "do", "submit" }, { "item", funnel }, { "slot", slot } });
}

} // namespace

TEST_CASE("puzzles: 55a, make these solids: each pair poured together, filtered and handed in under its own name: chalk, barium white, blue flakes, rust and zinc white (Stage 1585)") {
	auto l = bench();
	struct Pair {
		const char *from, *to, *funnel, *flask, *goal;
		int slot;
	};
	for (const Pair &p : { Pair{ "soda_water", "calcium", "funnel_1", "flask_1", "chalk", 1 }, Pair{ "baryta", "sulfuric", "funnel_2", "flask_1", "barium_white", 2 },
			 Pair{ "soda_1", "blue", "funnel_3", "flask_1", "blue_flakes", 3 }, Pair{ "soda_2", "brown", "funnel_4", "flask_2", "rust", 4 },
			 Pair{ "soda_3", "zinc", "funnel_5", "flask_2", "zinc_white", 5 } }) {
		CAPTURE(p.goal);
		mixed(*l, p.from, p.to);
		MESSAGE(p.from << " into " << p.to << ": pH " << item(*l, p.to).ph.value_or(-1));
		filtered_and_handed_in(*l, p.to, p.funnel, p.flask, p.slot);
		CHECK(met(*l, p.goal));
	}
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 55a, make these solids: the other way round, each partner poured into the first, is as good (Stage 1585)") {
	auto l = bench();
	mixed(*l, "zinc", "soda_3"); // (the zinc into the base: its white, as 67 with the soda's 2.1 hydroxides to a zinc)
	mixed(*l, "sulfuric", "baryta");
	filtered_and_handed_in(*l, "soda_3", "funnel_1", "flask_1", 5);
	filtered_and_handed_in(*l, "baryta", "funnel_2", "flask_1", 2);
	CHECK(met(*l, "zinc_white"));
	CHECK(met(*l, "barium_white"));
}

TEST_CASE("puzzles: 55a, make these solids: a white solid handed in under another white's name is not met (Stage 1585)") {
	auto l = bench();
	mixed(*l, "baryta", "sulfuric");
	filtered_and_handed_in(*l, "sulfuric", "funnel_1", "flask_1", 1); // barium white, handed in as chalk
	CHECK_FALSE(met(*l, "chalk"));
	mixed(*l, "soda_water", "calcium");
	filtered_and_handed_in(*l, "calcium", "funnel_2", "flask_1", 5); // chalk, handed in as zinc white
	CHECK_FALSE(met(*l, "zinc_white"));
}

TEST_CASE("puzzles: 55a, make these solids: two pairs in one cup (a flask, with the room for them) make two solids on one paper, and neither blue flakes nor zinc white is met (Stage 1585)") {
	for (const auto &[goal, slot] : { std::pair<const char *, int>{ "blue_flakes", 3 }, std::pair<const char *, int>{ "zinc_white", 5 } }) {
		CAPTURE(goal);
		auto l = bench();
		mixed(*l, "soda_1", "blue");
		mixed(*l, "soda_3", "zinc");
		must(*l, pour("blue", "flask_2")); // (the two pairs' 80 g of water: a 250 mL flask has room, a 50 mL beaker has not)
		must(*l, pour("zinc", "flask_2"));
		for (const char *s : SOLIDS) { // (what stayed on the cups' floors goes with them)
			for (const char *cup : { "blue", "zinc" }) {
				if (grams_in(*l, cup, s) > 0.0) {
					must(*l, tip(cup, "flask_2", s));
				}
			}
		}
		filtered_and_handed_in(*l, "flask_2", "funnel_1", "flask_1", slot);
		CHECK(grams_in(*l, "funnel_1", "copper_hydroxide") > 0.01);
		CHECK(grams_in(*l, "funnel_1", "zinc_hydroxide") > 0.01);
		CHECK_FALSE(met(*l, goal));
	}
}

TEST_CASE("puzzles: 55a, make these solids: a mixed cup handed in whole, with its water, meets no goal, whichever pair it is (Stage 1585)") {
	// (the goals hold the solid apart from its water, at most a gram of it, as puzzle 71's `base_leaves` salt goal holds a dried cup's)
	struct Pair {
		const char *from, *to, *goal, *solid;
		int slot;
		double least_g; // (the goal's own minimum of its solid, data/puzzles/make_solids.json)
	};
	for (const Pair &p : { Pair{ "soda_water", "calcium", "chalk", "calcium_carbonate", 1, 0.32 }, Pair{ "baryta", "sulfuric", "barium_white", "barium_sulfate", 2, 0.37 },
			 Pair{ "soda_1", "blue", "blue_flakes", "copper_hydroxide", 3, 0.31 }, Pair{ "soda_2", "brown", "rust", "iron_iii_hydroxide", 4, 0.22 },
			 Pair{ "soda_3", "zinc", "zinc_white", "zinc_hydroxide", 5, 0.31 } }) {
		CAPTURE(p.goal);
		auto l = bench();
		mixed(*l, p.from, p.to);
		// (the cup holds its own solid at the goal's own minimum, so the water is why it is not met)
		CHECK(grams_in(*l, p.to, p.solid) >= std::max(p.least_g, 0.27)); // (never under the old floor of 0.27 g: the rust goal's own 0.22 g alone would loosen it)
		must(*l, nlohmann::json{ { "do", "submit" }, { "item", p.to }, { "slot", p.slot } });
		CHECK_FALSE(met(*l, p.goal));
	}
}

TEST_CASE("puzzles: 55a, make these solids: the solid settled and its water poured off into a flask is as good as the paper: separated from its water by pouring (Stage 1585)") {
	// (Stage 1606's review: the goals ask for the solid apart from its water, by paper or by pouring off; the bed keeps its pore water)
	auto l = bench();
	mixed(*l, "soda_1", "blue");
	must(*l, wait_s(300));
	must(*l, pour("blue", "flask_1"));
	MESSAGE("the blue cup poured off: " << grams_in(*l, "blue", "copper_hydroxide") << " g of blue flakes, " << grams_in(*l, "blue", "water") << " g of water left");
	must(*l, nlohmann::json{ { "do", "submit" }, { "item", "blue" }, { "slot", 3 } });
	CHECK(met(*l, "blue_flakes"));
}

TEST_CASE("puzzles: 55a, make these solids: a funnel handed in with its liquor still standing on the paper meets no goal; drained, the same funnel does, the paper's pores still wet (Stage 1345)") {
	// (Stage 1345, with Puzzle's word: the goals' water is the liquid over what the paper, its residue's pores or a settled bed
	// keep, `free_ml`, what `drained` reads: since Stage 773 a filter paper keeps its pores' liquor, some 1.3 g)
	auto l = bench();
	mixed(*l, "soda_3", "zinc");
	must(*l, nlohmann::json{ { "do", "attach" }, { "item", "funnel_5" }, { "to", "flask_2" } });
	must(*l, pour("zinc", "funnel_5"));
	must(*l, tip("zinc", "funnel_5", "zinc_hydroxide"));
	must(*l, nlohmann::json{ { "do", "detach" }, { "item", "funnel_5" } });
	const double flooded = grams_in(*l, "funnel_5", "water");
	MESSAGE("the funnel lifted off flooded: " << flooded << " g of water");
	CHECK(flooded > 3.0); // (its liquor still standing on the paper)
	must(*l, nlohmann::json{ { "do", "submit" }, { "item", "funnel_5" }, { "slot", 5 } });
	CHECK_FALSE(met(*l, "zinc_white"));

	auto drained = bench();
	mixed(*drained, "soda_3", "zinc");
	filtered_and_handed_in(*drained, "zinc", "funnel_5", "flask_2", 5);
	CHECK(grams_in(*drained, "funnel_5", "water") > 1.0); // (the paper's pores keep more than 1 g: the water alone would refuse it)
	CHECK(met(*drained, "zinc_white"));
}
