// (Stage 1320) Puzzles 71, 72, 73 and 75 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): a
// strong base pushes ammonia out of its salt, ammonia keeps copper in the water, too much of what you want uses up the
// acid, and a base eats a metal acid leaves. Each puzzle stage's tests in a file of their own.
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

nlohmann::json tip(const char *from, const char *to, const char *species) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "all", true } };
}
nlohmann::json stir(const char *vessel, bool on) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", on } };
}

void heat(lab::Lab &l, const char *vessel, double valve) {
	must(l, nlohmann::json{ { "do", "heat" }, { "burner", "burner" }, { "vessel", vessel } });
	must(l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", valve } });
}

nlohmann::json tip_g(const char *from, const char *to, const char *species, double g) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "g", g } };
}
void off(lab::Lab &l) {
	must(l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must(l, nlohmann::json{ { "do", "unheat" }, { "burner", "burner" } });
}
// heated until it is above c, then the burner off
void heat_to(lab::Lab &l, const char *vessel, double c, double valve) {
	heat(l, vessel, valve);
	must(l, nlohmann::json{ { "do", "wait_until" }, { "item", vessel }, { "above_c", c }, { "timeout", 3000 } });
	off(l);
}
// boiled until less than a gram of water is left, then left to cool
void boil_dry(lab::Lab &l, const char *vessel) {
	heat(l, vessel, 0.12);
	must(l, nlohmann::json{ { "do", "wait_until" }, { "item", vessel }, { "species", "water" }, { "below_g", 1 }, { "timeout", 2500 } });
	off(l);
	must(l, wait_s(1200));
}
// the liquid poured off through the paper, then the solids scraped after it
void filter(lab::Lab &l, const char *from, std::initializer_list<const char *> solids) {
	must(l, nlohmann::json{ { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	must(l, pour(from, "funnel"));
	for (const char *s : solids) {
		if (grams_in(l, from, s) > 0.0) {
			must(l, tip(from, "funnel", s));
		}
	}
	must(l, wait_s(300));
}

} // namespace

TEST_CASE("puzzles: 71, the base that leaves: boiled dry as it is, the sal ammoniac stays with the salt; with the caustic soda first it goes off as ammonia (Stage 1320)") {
	const auto play = [](bool soda) {
		auto l = bench_of("data/puzzles/base_leaves.json");
		must(*l, tip("powder", "cup", "sodium_chloride"));
		must(*l, tip("powder", "cup", "ammonium_chloride"));
		if (soda) {
			must(*l, pour("soda", "cup"));
		}
		must(*l, stir("cup", true));
		must(*l, wait_s(120));
		boil_dry(*l, "cup");
		MESSAGE(std::string(soda ? "the caustic soda first" : "as it is") << ": " << grams_in(*l, "cup", "sodium_chloride") << " g of salt, " << grams_in(*l, "cup", "ammonium_chloride") << " g of sal ammoniac, " << grams_in(*l, "cup", "water") << " g of water");
		return l;
	};
	auto as_it_is = play(false);
	CHECK(grams_in(*as_it_is, "cup", "ammonium_chloride") > 0.5);
	CHECK_FALSE(all_met(*as_it_is));
	CHECK(all_met(*play(true)));
}

TEST_CASE("puzzles: 72, ammonia keeps the copper: all of the caustic soda brings the copper down with the rust; ammonia brings down only the rust (Stage 1320)") {
	const auto play = [](const char *base) {
		auto l = bench_of("data/puzzles/ammonia_keeps_copper.json");
		must(*l, stir("water", true));
		must(*l, pour(base, "water"));
		must(*l, wait_s(900));
		filter(*l, "water", { "iron_iii_hydroxide", "copper_hydroxide", "copper_oxide" });
		MESSAGE("all of the " << std::string(base) << ": the paper " << grams_in(*l, "funnel", "iron_iii_hydroxide") << " g of rust, " << grams_in(*l, "funnel", "copper_hydroxide") << " g of the blue, " << grams_in(*l, "funnel", "copper_oxide") << " g of black; the flask " << grams_in(*l, "flask", "copper_ammine_4") << " g of deep blue");
		return l;
	};
	auto soda = play("soda");
	CHECK(grams_in(*soda, "funnel", "copper_hydroxide") + grams_in(*soda, "funnel", "copper_oxide") > 0.1);
	CHECK_FALSE(all_met(*soda));
	CHECK(all_met(*play("ammonia")));
}

TEST_CASE("puzzles: 73, blue water with no acid in it: just enough black leaves acid; far too much uses it all up (Stage 1320)") {
	const auto play = [](double g) {
		auto l = bench_of("data/puzzles/blue_no_acid.json");
		must(*l, stir("acid", true));
		must(*l, tip_g("black", "acid", "copper_oxide", g));
		for (int k = 0; k < 4; ++k) { // kept hot a while
			heat_to(*l, "acid", 92, 0.15);
			must(*l, wait_s(120));
		}
		filter(*l, "acid", { "copper_oxide" });
		MESSAGE(g << " g of black: " << grams_in(*l, "funnel", "copper_oxide") << " g on the paper; the flask " << grams_in(*l, "flask", "copper_ion") / 63.546 << " mol of copper, pH " << item(*l, "flask").ph.value_or(-1));
		return l;
	};
	auto enough = play(0.8);
	CHECK(item(*enough, "flask").ph.value_or(7) < 3.0);
	CHECK_FALSE(all_met(*enough));
	CHECK(all_met(*play(2.0)));
}

TEST_CASE("puzzles: 75, not that one: acid takes the magnesium and leaves the aluminium; hot caustic soda takes the aluminium (Stage 1320)") {
	const auto play = [](bool base) {
		auto l = bench_of("data/puzzles/not_that_one.json");
		const char *cup = base ? "soda" : "acid";
		const char *mix = base ? "mix_2" : "mix_1";
		must(*l, stir(cup, true));
		must(*l, tip(mix, cup, "magnesium"));
		must(*l, tip(mix, cup, "aluminium"));
		if (base) {
			heat_to(*l, cup, 80, 0.2);
		}
		must(*l, wait_s(900));
		filter(*l, cup, { "magnesium", "aluminium" });
		MESSAGE("the " << std::string(cup) << ": the paper " << grams_in(*l, "funnel", "magnesium") << " g of magnesium, " << grams_in(*l, "funnel", "aluminium") << " g of aluminium");
		return l;
	};
	auto acid = play(false);
	CHECK(grams_in(*acid, "funnel", "magnesium") < 0.01);
	CHECK_FALSE(all_met(*acid));
	CHECK(all_met(*play(true)));
}
