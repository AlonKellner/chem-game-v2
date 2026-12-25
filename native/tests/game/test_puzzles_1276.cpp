// (Stage 1276) Puzzles 21, 29 and 30 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): heat
// makes room, and cold from salt. Each puzzle stage's tests in a file of their own (the inbox, 2026-12-24 22:24).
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
nlohmann::json tip(const char *from, const char *to, const char *species) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "all", true } };
}
nlohmann::json stir(const char *vessel, bool on = true) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", on } };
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

} // namespace

TEST_CASE("puzzles: 21, too little water: stirred, a rest of saltpetre stays; the burner under the cup, all of it goes (Stage 1276)") {
	auto l = bench_of("data/puzzles/too_little_water.json");
	must(*l, tip("saltpetre", "cup", "potassium_nitrate"));
	must(*l, stir("cup"));
	must(*l, wait_s(900));
	MESSAGE("stirred 15 minutes: " << grams_in(*l, "cup", "potassium_nitrate") << " g left at " << item(*l, "cup").celsius << " C");
	CHECK(grams_in(*l, "cup", "potassium_nitrate") > 5.0);
	CHECK_FALSE(all_met(*l));
	must(*l, nlohmann::json{ { "do", "heat" }, { "burner", "burner" }, { "vessel", "cup" } });
	must(*l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", 0.2 } });
	must(*l, nlohmann::json{ { "do", "wait_until" }, { "item", "cup" }, { "above_c", 55 }, { "timeout", 2000 } });
	must(*l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must(*l, wait_s(60));
	MESSAGE("heated: " << grams_in(*l, "cup", "potassium_nitrate") << " g left at " << item(*l, "cup").celsius << " C");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 29, freeze it without the cold bath: in the ice alone the tube stays above 0 C; salt stirred into the ice, it freezes (Stage 1276)") {
	const auto play = [](bool salted) {
		auto l = bench_of("data/puzzles/no_cold_bath.json");
		if (salted) {
			must(*l, tip("salt", "bowl", "sodium_chloride"));
			must(*l, stir("bowl"));
			must(*l, wait_s(60));
			must(*l, stir("bowl", false));
		}
		must(*l, nlohmann::json{ { "do", "stand" }, { "item", "tube" }, { "in", "bowl" } });
		must(*l, wait_s(1800));
		MESSAGE(std::string(salted ? "salted" : "ice alone") << ": the tube " << grams_in(*l, "tube", "ice") << " g of ice at " << item(*l, "tube").celsius << " C, the bowl at " << item(*l, "bowl").celsius << " C");
		return l;
	};
	auto bad = play(false);
	CHECK(grams_in(*bad, "tube", "ice") < 1.0);
	CHECK(item(*bad, "tube").celsius > 0.0);
	auto good = play(true);
	CHECK(all_met(*good));
}

TEST_CASE("puzzles: 30, cold without ice: salt cools the water hardly at all; saltpetre takes it below 12 C (Stage 1276)") {
	const auto play = [](const char *jar, const char *species) {
		auto l = bench_of("data/puzzles/cold_without_ice.json");
		must(*l, stir("cup"));
		must(*l, tip(jar, "cup", species));
		must(*l, wait_s(120));
		MESSAGE(std::string(species) << ": the water at " << item(*l, "cup").celsius << " C");
		return l;
	};
	auto bad = play("salt", "sodium_chloride");
	CHECK(item(*bad, "cup").celsius > 16.0);
	CHECK_FALSE(all_met(*bad));
	auto good = play("saltpetre", "potassium_nitrate");
	CHECK(all_met(*good));
}
