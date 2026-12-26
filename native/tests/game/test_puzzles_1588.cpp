// (Stage 1588) Puzzle 65a, blue into brown (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 4, the user's
// round 3 on 66): blue flakes stirred into a brownish water with iron in it go into the water, and the iron comes down as rust in
// their place; the paper keeps the rust. The water through the paper alone keeps its iron.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/blue_into_brown.json"), why);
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
double mol_in(const lab::Lab &l, const std::string &id, const std::string &species) {
	double mol = 0;
	for (const auto &x : item(l, id).contents) {
		if (x.species == species && !x.wall) {
			mol += x.mol;
		}
	}
	return mol;
}
double iron_umol(const lab::Lab &l, const std::string &id) {
	return (mol_in(l, id, "iron_iii_ion") + mol_in(l, id, "iron_hydroxo_ion")) * 1e6;
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}
// poured through the funnel on the flask, what stayed behind tipped after it, drained
void filtered(lab::Lab &l) {
	must(l, nlohmann::json{ { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	must(l, pour("water", "funnel"));
	for (const char *s : { "iron_iii_hydroxide", "copper_hydroxide", "copper_oxide" }) {
		if (grams_in(l, "water", s) > 0.0) {
			must(l, tip("water", "funnel", s));
		}
	}
	must(l, wait_s(300));
	MESSAGE("filtered: on the paper " << grams_in(l, "funnel", "iron_iii_hydroxide") << " g of rust and " << grams_in(l, "funnel", "copper_hydroxide") << " g of blue flakes; in the flask " << grams_in(l, "flask", "water") << " g of water, " << mol_in(l, "flask", "copper_ion") * 1000 << " mmol of copper, " << iron_umol(l, "flask") << " umol of iron, pH " << item(l, "flask").ph.value_or(-1));
}

} // namespace

TEST_CASE("puzzles: 65a, blue into brown: the flakes stirred into the brown water go in, rust comes down in their place, and the paper keeps it (Stage 1588)") {
	auto l = bench();
	MESSAGE("the brown water: pH " << item(*l, "water").ph.value_or(-1) << ", " << iron_umol(*l, "water") << " umol of iron");
	must(*l, tip("flakes", "water", "copper_hydroxide"));
	must(*l, stir("water", true));
	for (int k = 0; k < 2; ++k) {
		must(*l, wait_s(300));
		MESSAGE(5 * (k + 1) << " min: pH " << item(*l, "water").ph.value_or(-1) << ", iron dissolved " << iron_umol(*l, "water") << " umol, copper dissolved " << mol_in(*l, "water", "copper_ion") * 1000 << " mmol, flakes " << grams_in(*l, "water", "copper_hydroxide") << " g, rust " << grams_in(*l, "water", "iron_iii_hydroxide") << " g");
	}
	must(*l, stir("water", false));
	filtered(*l);
	CHECK(grams_in(*l, "funnel", "iron_iii_hydroxide") > 0.15); // (2 mmol: 0.214 g)
	CHECK(mol_in(*l, "flask", "copper_ion") > 0.002); // (the copper went in: 3 mmol for the iron's 2)
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 65a, blue into brown: the brown water through the paper alone keeps its iron (Stage 1588)") {
	auto l = bench();
	filtered(*l);
	CHECK(iron_umol(*l, "flask") > 1000.0);
	CHECK_FALSE(all_met(*l));
}

TEST_CASE("puzzles: 65a, blue into brown: the flakes left to lie unstirred, or the water poured through them on the paper, as it is (Stage 1588)") {
	// (told, not tuned: whether the flakes do their work unstirred, and on the paper in the time a pour takes)
	{
		auto l = bench();
		must(*l, tip("flakes", "water", "copper_hydroxide"));
		must(*l, wait_s(600));
		MESSAGE("unstirred, 10 min: iron dissolved " << iron_umol(*l, "water") << " umol, rust " << grams_in(*l, "water", "iron_iii_hydroxide") << " g");
		filtered(*l);
		MESSAGE("  " << (all_met(*l) ? "met" : "not met"));
	}
	{
		auto l = bench();
		must(*l, nlohmann::json{ { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
		must(*l, tip("flakes", "funnel", "copper_hydroxide"));
		must(*l, pour("water", "funnel"));
		must(*l, wait_s(300));
		MESSAGE("through the flakes on the paper: " << iron_umol(*l, "flask") << " umol of iron in the flask: " << (all_met(*l) ? "met" : "not met"));
	}
}
