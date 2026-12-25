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

void heat(lab::Lab &l, const char *vessel, double valve) {
	must(l, nlohmann::json{ { "do", "heat" }, { "burner", "burner" }, { "vessel", vessel } });
	must(l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", valve } });
}

void off(lab::Lab &l) {
	must(l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must(l, nlohmann::json{ { "do", "unheat" }, { "burner", "burner" } });
}

nlohmann::json pour_ml(const char *from, const char *to, double ml) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}
// heated until less than `left` g of water is left, then the burner off
void boil_down(lab::Lab &l, const char *vessel, double left, double valve) {
	heat(l, vessel, valve);
	must(l, nlohmann::json{ { "do", "wait_until" }, { "item", vessel }, { "species", "water" }, { "below_g", left }, { "timeout", 3000 } });
	off(l);
}

nlohmann::json tip_g(const char *from, const char *to, const char *species, double g) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "g", g } };
}
// a crumb of chalk into a tube: whether it fizzes (goes) within two minutes
bool fizzes(lab::Lab &l, const char *tube) {
	must(l, tip_g("chalk", tube, "calcium_carbonate", 0.02));
	must(l, wait_s(120));
	return grams_in(l, tube, "calcium_carbonate") < 0.015;
}
// a few drops boiled dry on the dish: whether they leave a crust
bool crust(lab::Lab &l, const char *cup) {
	const double before = grams_in(l, "dish", "sodium_chloride");
	must(l, pour_ml(cup, "dish", 2));
	boil_down(l, "dish", 0.01, 0.1);
	must(l, wait_s(60));
	return grams_in(l, "dish", "sodium_chloride") > before + 0.01;
}

// bromothymol blue's blue share
double blue_share(const lab::Lab &l, const std::string &id) {
	const double blue = grams_in(l, id, "bromothymol_blue_dianion"), yellow = grams_in(l, id, "bromothymol_blue_ion") + grams_in(l, id, "sodium_bromothymol_blue_aq");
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

TEST_CASE("puzzles: 41, four clear cups: chalk finds the acid; the acid and a crumb find the caustic soda; a few drops boiled dry tell salt water from water (Stage 1335)") {
	const char *cups[] = { "cup_a", "cup_b", "cup_c", "cup_d" };
	auto guess = bench_of("data/puzzles/four_clear_cups.json"); // by height: the tallest the caustic soda, and so on
	must(*guess, pour("cup_b", "jug_soda"));
	must(*guess, pour("cup_c", "jug_acid"));
	must(*guess, pour("cup_a", "jug_salt"));
	must(*guess, pour("cup_d", "jug_water"));
	must(*guess, wait_s(10));
	CHECK_FALSE(all_met(*guess));

	auto l = bench_of("data/puzzles/four_clear_cups.json");
	// 1. a crumb in a little of each: the acid fizzes
	const char *acid = nullptr;
	const char *tubes[] = { "t1", "t2", "t3", "t4", "t5", "t6", "t7", "t8" };
	for (int i = 0; i < 4; ++i) {
		must(*l, pour_ml(cups[i], tubes[i], 3));
		const bool f = fizzes(*l, tubes[i]);
		MESSAGE(std::string(cups[i]) << ": " << std::string(f ? "fizzes" : "lies still"));
		if (f) {
			acid = cups[i];
		}
	}
	REQUIRE(acid != nullptr);
	// 2. a little of the acid found into a tube of each of the others, and a crumb: lies still in the caustic soda
	const char *soda = nullptr;
	std::vector<const char *> rest;
	int t = 4;
	for (const char *c : cups) {
		if (c == acid) {
			continue;
		}
		must(*l, pour_ml(c, tubes[t], 3));
		must(*l, pour_ml(acid, tubes[t], 2));
		const bool f = fizzes(*l, tubes[t]);
		MESSAGE(std::string(c) << " with the acid: " << std::string(f ? "fizzes" : "lies still"));
		if (!f) {
			soda = c;
		} else {
			rest.push_back(c);
		}
		++t;
	}
	REQUIRE(soda != nullptr);
	REQUIRE(rest.size() == 2);
	// 3. a few drops of each of the two left boiled dry: a crust, salt water
	const bool first_salt = crust(*l, rest[0]);
	MESSAGE(std::string(rest[0]) << ": " << std::string(first_salt ? "a crust" : "nothing"));
	must(*l, pour(acid, "jug_acid"));
	must(*l, pour(soda, "jug_soda"));
	must(*l, pour(rest[0], first_salt ? "jug_salt" : "jug_water"));
	must(*l, pour(rest[1], first_salt ? "jug_water" : "jug_salt"));
	must(*l, wait_s(10));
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

TEST_CASE("puzzles: 48, green: the smallest pour of the strong soda turns it blue; thinned ten thousand times in two steps, poured slowly, it stops at green (Stage 1335)") {
	auto strong = bench_of("data/puzzles/green.json");
	must(*strong, pour_ml("soda", "cup", 0.05));
	must(*strong, stir("cup", true));
	must(*strong, wait_s(30));
	MESSAGE("a drop of the strong soda: pH " << item(*strong, "cup").ph.value_or(-1) << ", " << blue_share(*strong, "cup") << " blue");
	CHECK_FALSE(all_met(*strong));

	auto l = bench_of("data/puzzles/green.json");
	must(*l, pour_ml("jug", "cup_1", 99));
	must(*l, pour_ml("soda", "cup_1", 1));
	must(*l, stir("cup_1", true));
	must(*l, wait_s(30));
	must(*l, pour_ml("jug", "cup_2", 99));
	must(*l, pour_ml("cup_1", "cup_2", 1));
	must(*l, stir("cup_2", true));
	must(*l, stir("cup", true));
	must(*l, wait_s(30));
	double poured = 0;
	while (poured < 90 && item(*l, "cup").ph.value_or(0) < 6.3) {
		const double step = poured < 40 ? 10 : 1;
		must(*l, pour_ml("cup_2", "cup", step));
		poured += step;
		must(*l, wait_s(20));
	}
	MESSAGE("thinned soda poured: " << poured << " mL, pH " << item(*l, "cup").ph.value_or(-1) << ", " << blue_share(*l, "cup") << " blue");
	CHECK(all_met(*l));
	double more = 0;
	while (more < 30 && all_met(*l)) { // what is left of the thinned soda
		must(*l, pour_ml("cup_2", "cup", 1));
		more += 1;
		must(*l, wait_s(20));
	}
	MESSAGE("room left before blue: " << more << " mL, pH " << item(*l, "cup").ph.value_or(-1) << ", " << blue_share(*l, "cup") << " blue");
	CHECK(more > 1);
}
