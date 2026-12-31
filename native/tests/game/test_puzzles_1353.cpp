// (Stage 1353) Puzzles 24, 25 and 28 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): cold
// gives saltpetre back, on a crystal of its own kind; boiling gives the salt. On Stage 1294's saltpetre growth and
// breeding. Each puzzle stage's tests in a file of their own.
#include "lab/lab.hpp"
#include "lab/conditions.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <utility>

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
// the liquid poured off through the paper, then the solids scraped after it
void filter(lab::Lab &l, const char *from, const char *funnel, const char *flask, std::initializer_list<const char *> solids) {
	must(l, nlohmann::json{ { "do", "attach" }, { "item", funnel }, { "to", flask } });
	must(l, pour(from, funnel));
	for (const char *s : solids) {
		if (grams_in(l, from, s) > 0.0) {
			must(l, tip(from, funnel, s));
		}
	}
	must(l, wait_s(300));
}
// heated until less than `left` g of water is left, then the burner off
void boil_down(lab::Lab &l, const char *vessel, double left, double valve) {
	heat(l, vessel, valve);
	must(l, nlohmann::json{ { "do", "wait_until" }, { "item", vessel }, { "species", "water" }, { "below_g", left }, { "timeout", 3000 } });
	off(l);
}
nlohmann::json stand_in(const char *item_id, const char *in) {
	return nlohmann::json{ { "do", "stand" }, { "item", item_id }, { "in", in } };
}
nlohmann::json place(const char *item_id, int x, int y) {
	return nlohmann::json{ { "do", "place" }, { "item", item_id }, { "at", { x, y } } };
}

} // namespace

TEST_CASE("puzzles: 24, saltpetre back by the cold: filtered at once, only its few grains; still in the cold, too slow; stood in the ice and stirred, some 7 g come back (Stage 1353)") {
	auto at_once = bench_of("data/puzzles/cold_back.json");
	filter(*at_once, "cup", "funnel", "flask", { "potassium_nitrate" });
	MESSAGE("filtered at once: " << grams_in(*at_once, "funnel", "potassium_nitrate") << " g on the paper");
	CHECK_FALSE(all_met(*at_once));
	auto still = bench_of("data/puzzles/cold_back.json");
	must(*still, stand_in("cup", "bath"));
	must(*still, wait_s(1200));
	MESSAGE("still in the ice 20 min: " << grams_in(*still, "cup", "potassium_nitrate") << " g at " << item(*still, "cup").celsius << " C");
	CHECK(grams_in(*still, "cup", "potassium_nitrate") < 5.0);
	auto l = bench_of("data/puzzles/cold_back.json");
	must(*l, stand_in("cup", "bath"));
	must(*l, stir("cup", true));
	must(*l, wait_s(1200));
	must(*l, stir("cup", false));
	MESSAGE("stirred in the ice 20 min: " << grams_in(*l, "cup", "potassium_nitrate") << " g at " << item(*l, "cup").celsius << " C");
	must(*l, place("cup", 6, 23));
	filter(*l, "cup", "funnel", "flask", { "potassium_nitrate" });
	MESSAGE("  on the paper: " << grams_in(*l, "funnel", "potassium_nitrate") << " g");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 25, the first crystal: cold and stirred with the salt's pinch the cup stays clear; with the saltpetre's pinch, grams come (Stage 1353)") {
	const auto play = [](const char *pinch, const char *species) {
		auto l = bench_of("data/puzzles/first_crystal.json");
		must(*l, stand_in("cup", "bath"));
		must(*l, wait_s(600));
		MESSAGE("cold 10 min: " << grams_in(*l, "cup", "potassium_nitrate") << " g at " << item(*l, "cup").celsius << " C");
		CHECK(grams_in(*l, "cup", "potassium_nitrate") < 0.01);
		must(*l, tip(pinch, "cup", species));
		must(*l, stir("cup", true));
		must(*l, wait_s(1200));
		must(*l, stir("cup", false));
		MESSAGE("  " << std::string(pinch) << ", stirred 20 min: " << grams_in(*l, "cup", "potassium_nitrate") << " g of saltpetre at " << item(*l, "cup").celsius << " C");
		must(*l, place("cup", 6, 23));
		filter(*l, "cup", "funnel", "flask", { "potassium_nitrate", "sodium_chloride" });
		MESSAGE("  on the paper: " << grams_in(*l, "funnel", "potassium_nitrate") << " g");
		return l;
	};
	auto salt = play("salt_grain", "sodium_chloride");
	CHECK(grams_in(*salt, "funnel", "potassium_nitrate") < 0.2);
	CHECK_FALSE(all_met(*salt));
	CHECK(all_met(*play("saltpetre_grain", "potassium_nitrate")));
}

TEST_CASE("puzzles: 28, both of them solid and alone: dissolved hot, the saltpetre leaves on a seed in the cold; the water boiled down gives the salt (Stage 1353)") {
	auto l = bench_of("data/puzzles/both_alone.json");
	must(*l, tip("powder", "cup", "potassium_nitrate"));
	must(*l, tip("powder", "cup", "sodium_chloride"));
	must(*l, stir("cup", true));
	heat_to(*l, "cup", 65, 0.2);
	must(*l, wait_s(60));
	MESSAGE("hot: " << grams_in(*l, "cup", "potassium_nitrate") << " g of saltpetre, " << grams_in(*l, "cup", "sodium_chloride") << " g of salt solid at " << item(*l, "cup").celsius << " C");
	CHECK(grams_in(*l, "cup", "potassium_nitrate") + grams_in(*l, "cup", "sodium_chloride") < 0.05);
	must(*l, stand_in("cup", "bath"));
	must(*l, wait_s(300));
	must(*l, tip("saltpetre_grain", "cup", "potassium_nitrate"));
	must(*l, wait_s(900));
	must(*l, stir("cup", false));
	MESSAGE("cold, seeded and stirred 15 min: " << grams_in(*l, "cup", "potassium_nitrate") << " g of saltpetre, " << grams_in(*l, "cup", "sodium_chloride") << " g of salt at " << item(*l, "cup").celsius << " C");
	must(*l, place("cup", 7, 22));
	filter(*l, "cup", "funnel", "flask", { "potassium_nitrate", "sodium_chloride" });
	MESSAGE("  the first paper: " << grams_in(*l, "funnel", "potassium_nitrate") << " g of saltpetre, " << grams_in(*l, "funnel", "sodium_chloride") << " g of salt; through: " << grams_in(*l, "flask", "water") << " g of water");
	must(*l, nlohmann::json{ { "do", "detach" }, { "item", "funnel" } });
	boil_down(*l, "flask", 7, 0.2);
	MESSAGE("boiled to " << grams_in(*l, "flask", "water") << " g of water: " << grams_in(*l, "flask", "sodium_chloride") << " g of salt, " << grams_in(*l, "flask", "potassium_nitrate") << " g of saltpetre solid at " << item(*l, "flask").celsius << " C");
	filter(*l, "flask", "funnel_2", "flask_2", { "sodium_chloride", "potassium_nitrate" });
	MESSAGE("  the second paper: " << grams_in(*l, "funnel_2", "sodium_chloride") << " g of salt, " << grams_in(*l, "funnel_2", "potassium_nitrate") << " g of saltpetre");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 28 as a player may do it, the bath stirred, the cup lifted out for a minute and put back: the saltpetre still comes, and no salt with it (Stage 1752)") {
	auto l = bench_of("data/puzzles/both_alone.json");
	must(*l, tip("powder", "cup", "potassium_nitrate"));
	must(*l, tip("powder", "cup", "sodium_chloride"));
	must(*l, stir("cup", true));
	heat_to(*l, "cup", 65, 0.2);
	must(*l, wait_s(60));
	must(*l, stand_in("cup", "bath"));
	must(*l, stir("bath", true));
	must(*l, wait_s(300));
	must(*l, place("cup", 7, 22));
	must(*l, wait_s(60));
	must(*l, stand_in("cup", "bath"));
	CHECK(item(*l, "cup").held_cm >= 0.5 - 1e-6);
	must(*l, tip("saltpetre_grain", "cup", "potassium_nitrate"));
	must(*l, wait_s(900));
	must(*l, stir("cup", false));
	CHECK(item(*l, "cup").stands_in == "bath");
	must(*l, place("cup", 7, 22));
	filter(*l, "cup", "funnel", "flask", { "potassium_nitrate", "sodium_chloride" });
	MESSAGE("the paper: " << grams_in(*l, "funnel", "potassium_nitrate") << " g of saltpetre, " << grams_in(*l, "funnel", "sodium_chloride") << " g of salt");
	CHECK(grams_in(*l, "funnel", "potassium_nitrate") >= 8.0);
	CHECK(grams_in(*l, "funnel", "sodium_chloride") < 0.05);
}

// (Stage 1785: the salt asked is 3.5 g, 5 before) neither way alone brings both back. Boiled down alone, the salt can come clean (at 5 g too), but
// what is left gives its saltpetre with salt in it or under 8 g; cooled alone, no salt comes.
TEST_CASE("puzzles: 28 needs both ways: boiled down alone, wherever the two filterings are made, or cooled alone, it is not solved (Stage 1785)") {
	const auto met = [](const lab::Lab &l, const std::string &id) {
		const auto goals = l.view().goals;
		return std::any_of(goals.begin(), goals.end(), [&](const lab::Goal &g) { return g.id == id && g.met; });
	};
	const auto dissolved_hot = [](lab::Lab &l) {
		must(l, tip("powder", "cup", "potassium_nitrate"));
		must(l, tip("powder", "cup", "sodium_chloride"));
		must(l, stir("cup", true));
	};
	const std::pair<double, double> CUTS[] = { { 17.5, 7.9 }, { 16.5, 7.4 }, { 15.5, 7.0 }, { 14.8, 8.9 }, { 11.0, 6.6 } }; // (g of water left at each filtering)
	for (const auto &[first, second] : CUTS) {
		auto l = bench_of("data/puzzles/both_alone.json");
		dissolved_hot(*l);
		boil_down(*l, "cup", first, 0.2);
		filter(*l, "cup", "funnel_2", "flask_2", { "sodium_chloride", "potassium_nitrate" });
		must(*l, nlohmann::json{ { "do", "detach" }, { "item", "funnel_2" } });
		boil_down(*l, "flask_2", second, 0.2);
		filter(*l, "flask_2", "funnel", "flask", { "sodium_chloride", "potassium_nitrate" });
		MESSAGE("boiled to " << first << " g: " << grams_in(*l, "funnel_2", "sodium_chloride") << " g of salt, " << grams_in(*l, "funnel_2", "potassium_nitrate") << " g of saltpetre; to " << second << " g: "
							 << grams_in(*l, "funnel", "sodium_chloride") << " and " << grams_in(*l, "funnel", "potassium_nitrate"));
		CHECK_FALSE_MESSAGE(met(*l, "saltpetre"), "boiled alone to " << first << " g, then " << second);
	}
	auto l = bench_of("data/puzzles/both_alone.json");
	dissolved_hot(*l);
	heat_to(*l, "cup", 65, 0.2);
	must(*l, wait_s(60)); // (the glass cools before the ice, as in the written solution)
	must(*l, stand_in("cup", "bath"));
	must(*l, wait_s(300));
	must(*l, tip("saltpetre_grain", "cup", "potassium_nitrate"));
	must(*l, wait_s(900));
	must(*l, stir("cup", false));
	must(*l, place("cup", 7, 22));
	filter(*l, "cup", "funnel", "flask", { "potassium_nitrate", "sodium_chloride" });
	must(*l, nlohmann::json{ { "do", "detach" }, { "item", "funnel" } });
	must(*l, wait_s(1800));
	filter(*l, "flask", "funnel_2", "flask_2", { "sodium_chloride", "potassium_nitrate" });
	CHECK(met(*l, "saltpetre")); // (the cold does its half)
	CHECK_FALSE(met(*l, "salt"));
	CHECK(grams_in(*l, "funnel_2", "sodium_chloride") < 0.1);
}
