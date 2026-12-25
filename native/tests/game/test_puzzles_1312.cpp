// (Stage 1312) Puzzles 57, 58, 60 and 61 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3):
// each solid by a different door; a salt is two halves; what is poured into what matters; a salt takes the side of its
// stronger parent. Each puzzle stage's tests in a file of their own.
#include "lab/lab.hpp"
#include "lab/conditions.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <utility>
#include <vector>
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
// poured by hand, what is stirred up going with it: held over, tipped for a while, set upright
void by_hand(lab::Lab &l, const char *from, const char *over, double s) {
	must(l, nlohmann::json{ { "do", "hold" }, { "item", from }, { "over", over } });
	must(l, nlohmann::json{ { "do", "pour" }, { "from", from }, { "rate", 1 } });
	must(l, wait_s(s));
	must(l, nlohmann::json{ { "do", "pour" }, { "from", from }, { "rate", 0 } });
	must(l, nlohmann::json{ { "do", "unpour" }, { "item", from } });
	must(l, wait_s(2));
}

void heat(lab::Lab &l, const char *vessel, double valve) {
	must(l, nlohmann::json{ { "do", "heat" }, { "burner", "burner" }, { "vessel", vessel } });
	must(l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", valve } });
}

nlohmann::json pour_ml(const std::string &from, const std::string &to, double ml) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}
void attach(lab::Lab &l, const char *funnel, const char *flask) {
	must(l, nlohmann::json{ { "do", "attach" }, { "item", funnel }, { "to", flask } });
}
double mass(const lab::Lab &l, const std::string &id) { // what it holds, its walls not (the "mass_g" quantity)
	double all = 0.0;
	for (const lab::SubstanceView &s : item(l, id).contents) {
		all += s.wall ? 0.0 : s.g;
	}
	return all;
}
double blue_share(const lab::Lab &l, const std::string &id) {
	const double blue = grams_in(l, id, "bromothymol_blue_dianion"), yellow = grams_in(l, id, "bromothymol_blue_ion");
	return blue / std::max(blue + yellow, 1e-30);
}

} // namespace

TEST_CASE("puzzles: 57, everything back: the strong acid early brings chalk and rust down as one mud; water, then vinegar, then washing soda, then the burner hands each in alone (Stage 1312)") {
	const auto start = [](lab::Lab &l) {
		for (const char *f : { "1", "2", "3" }) {
			attach(l, (std::string("funnel_") + f).c_str(), (std::string("flask_") + f).c_str());
		}
		must(l, pour("water", "powder"));
		must(l, stir("powder", true));
		must(l, wait_s(300));
		must(l, stir("powder", false));
		must(l, wait_s(120));
		must(l, pour("powder", "funnel_1")); // poured off: the salt water through, the chalk and rust stay behind
		must(l, wait_s(300));
	};
	auto mud = bench_of("data/puzzles/everything_back.json");
	start(*mud);
	must(*mud, pour("acid", "powder"));
	must(*mud, stir("powder", true));
	must(*mud, wait_s(900));
	must(*mud, pour("powder", "funnel_2"));
	must(*mud, wait_s(300));
	must(*mud, pour("soda", "flask_2"));
	must(*mud, nlohmann::json{ { "do", "detach" }, { "item", "funnel_2" } });
	must(*mud, stir("flask_2", true));
	must(*mud, wait_s(600));
	by_hand(*mud, "flask_2", "funnel_3", 5);
	must(*mud, wait_s(300));
	MESSAGE("the acid early: on the third paper " << grams_in(*mud, "funnel_3", "calcium_carbonate") << " g of chalk, " << grams_in(*mud, "funnel_3", "iron_iii_hydroxide") << " g of rust");
	CHECK((grams_in(*mud, "funnel_3", "calcium_carbonate") < 0.9 || grams_in(*mud, "funnel_3", "iron_iii_hydroxide") > 0.01));
	auto l = bench_of("data/puzzles/everything_back.json");
	start(*l);
	must(*l, pour("vinegar", "powder"));
	must(*l, stir("powder", true));
	must(*l, wait_s(900));
	must(*l, stir("powder", false));
	must(*l, wait_s(120));
	must(*l, pour("powder", "funnel_2")); // the chalk's vinegar water through; the rust stays
	must(*l, wait_s(300));
	MESSAGE("the rust: " << grams_in(*l, "powder", "iron_iii_hydroxide") << " g, with " << grams_in(*l, "powder", "calcium_carbonate") << " g of chalk and " << grams_in(*l, "powder", "sodium_chloride") << " g of salt");
	must(*l, pour("soda", "flask_2"));
	must(*l, nlohmann::json{ { "do", "detach" }, { "item", "funnel_2" } });
	must(*l, stir("flask_2", true));
	must(*l, wait_s(600));
	by_hand(*l, "flask_2", "funnel_3", 5);
	must(*l, wait_s(300));
	MESSAGE("the chalk: " << grams_in(*l, "funnel_3", "calcium_carbonate") << " g on the third paper, " << grams_in(*l, "funnel_3", "iron_iii_hydroxide") << " g of rust");
	must(*l, nlohmann::json{ { "do", "detach" }, { "item", "funnel_1" } });
	heat(*l, "flask_1", 0.3);
	must(*l, wait_s(1800));
	MESSAGE("the salt: " << grams_in(*l, "flask_1", "sodium_chloride") << " g, " << grams_in(*l, "flask_1", "water") << " g of water");
	must(*l, nlohmann::json{ { "do", "detach" }, { "item", "funnel_3" } });
	std::string why;
	for (const auto &[it, slot] : std::vector<std::pair<std::string, int>>{ { "flask_1", 1 }, { "funnel_3", 2 }, { "powder", 3 } }) {
		const bool ok = l->command(nlohmann::json{ { "do", "submit" }, { "item", it }, { "slot", slot } }.dump(), why);
		MESSAGE("handed in " << it << ": " << ok << " " << why);
	}
	for (const lab::Goal &g : l->view().goals) {
		MESSAGE(g.id << " met " << g.met);
	}
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 58, four salts, four bottles: any acid with any base makes a salt, not that cup's; each cup its metal's base and its other half's acid meets all four (Stage 1312)") {
	auto wrong = bench_of("data/puzzles/four_salts.json");
	must(*wrong, pour_ml("hno3", "cup_nacl", 20));
	must(*wrong, pour_ml("koh", "cup_nacl", 20));
	must(*wrong, wait_s(60));
	CHECK_FALSE(wrong->view().goals[0].met);
	auto l = bench_of("data/puzzles/four_salts.json");
	const std::vector<std::array<const char *, 3>> pairs = { { "cup_nacl", "naoh", "hcl" }, { "cup_kcl", "koh", "hcl" }, { "cup_nano3", "naoh", "hno3" }, { "cup_kno3", "koh", "hno3" } };
	for (const auto &p : pairs) {
		must(*l, pour_ml(p[1], p[0], 20));
		must(*l, pour_ml(p[2], p[0], 20));
	}
	must(*l, wait_s(60));
	for (const auto &p : pairs) {
		MESSAGE(p[0] << ": pH " << item(*l, p[0]).ph.value_or(-1));
	}
	MESSAGE("left in the bottles: " << grams_in(*l, "hcl", "water") << " " << grams_in(*l, "naoh", "water") << " g of water");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 60, without a bubble: the soda poured into the acid fizzes weight away; the acid out to C, the soda into A, the acid back slowly, nothing lost (Stage 1312)") {
	auto fizz = bench_of("data/puzzles/without_a_bubble.json");
	const double before = mass(*fizz, "a") + mass(*fizz, "b");
	must(*fizz, pour("b", "a"));
	must(*fizz, wait_s(300));
	MESSAGE("both " << before << " g; the soda into the acid: A " << mass(*fizz, "a") << " g, B " << mass(*fizz, "b") << " g; bicarbonate " << grams_in(*fizz, "a", "bicarbonate_ion") / 61.017 << " mol");
	CHECK(mass(*fizz, "a") < before - 0.3);
	CHECK_FALSE(all_met(*fizz));
	auto l = bench_of("data/puzzles/without_a_bubble.json");
	must(*l, pour("a", "c"));
	must(*l, pour("b", "a"));
	must(*l, nlohmann::json{ { "do", "hold" }, { "item", "c" }, { "over", "a" } });
	for (int k = 0; k < 6; ++k) { // a little at a time
		must(*l, nlohmann::json{ { "do", "pour" }, { "from", "c" }, { "rate", 1 } });
		must(*l, wait_s(0.5));
		must(*l, nlohmann::json{ { "do", "pour" }, { "from", "c" }, { "rate", 0 } });
		must(*l, wait_s(5));
	}
	must(*l, nlohmann::json{ { "do", "unpour" }, { "item", "c" } });
	must(*l, pour("c", "a"));
	must(*l, wait_s(300));
	MESSAGE("the acid back slowly: A " << mass(*l, "a") << " g, C " << mass(*l, "c") << " g, B " << mass(*l, "b") << " g; bicarbonate " << grams_in(*l, "a", "bicarbonate_ion") / 61.017 << " mol");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 61, blue with no base: chalk stops at greenish yellow, table salt and saltpetre change nothing; washing soda turns it blue (Stage 1312)") {
	auto l = bench_of("data/puzzles/blue_no_base.json");
	const auto said = [&](const char *how) {
		MESSAGE(std::string(how) << ": pH " << item(*l, "cup").ph.value_or(-1) << ", " << blue_share(*l, "cup") * 100 << " % blue");
	};
	said("vinegar");
	for (const auto &[from, species] : std::vector<std::pair<const char *, const char *>>{ { "salt", "sodium_chloride" }, { "saltpetre", "potassium_nitrate" } }) {
		must(*l, tip(from, "cup", species));
	}
	must(*l, stir("cup", true));
	must(*l, wait_s(300));
	said("table salt and saltpetre");
	CHECK(blue_share(*l, "cup") < 0.1);
	auto chalk = bench_of("data/puzzles/blue_no_base.json");
	must(*chalk, tip("chalk", "cup", "calcium_carbonate"));
	must(*chalk, stir("cup", true));
	must(*chalk, wait_s(1800));
	MESSAGE("chalk: pH " << item(*chalk, "cup").ph.value_or(-1) << ", " << blue_share(*chalk, "cup") * 100 << " % blue, " << grams_in(*chalk, "cup", "calcium_carbonate") << " g of chalk left");
	CHECK_FALSE(all_met(*chalk));
	must(*l, tip("soda", "cup", "sodium_carbonate"));
	must(*l, wait_s(600));
	said("washing soda");
	CHECK(all_met(*l));
}
