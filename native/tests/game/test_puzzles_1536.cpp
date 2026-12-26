// (Stage 1536) Puzzle 73, more than it can eat (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 4, round
// 3's three measured goals): the copper dissolved, the pH, no solid and nothing added, each a goal on the flask. Each puzzle
// stage's tests in a file of their own. (Stage 1320's case for 73 stays: it still holds on the new goals.)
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
nlohmann::json pour_ml(const char *from, const char *to, double ml) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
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
bool met(const lab::Lab &l, const std::string &goal) {
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.goals.begin(), v.goals.end(), [&](const lab::Goal &g) { return g.id == goal; });
	REQUIRE(it != v.goals.end());
	return it->met;
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}
nlohmann::json tip(const char *from, const char *to, const char *species) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "all", true } };
}
nlohmann::json tip_g(const char *from, const char *to, const char *species, double g) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "g", g } };
}
nlohmann::json stir(const char *vessel, bool on) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", on } };
}
void heat_to(lab::Lab &l, const char *vessel, double c, double valve) {
	must(l, nlohmann::json{ { "do", "heat" }, { "burner", "burner" }, { "vessel", vessel } });
	must(l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", valve } });
	must(l, nlohmann::json{ { "do", "wait_until" }, { "item", vessel }, { "above_c", c }, { "timeout", 3000 } });
	must(l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must(l, nlohmann::json{ { "do", "unheat" }, { "burner", "burner" } });
}
// the black into the stirred acid, kept hot a while (Stage 1320's way)
void dissolve(lab::Lab &l, double g) {
	must(l, stir("acid", true));
	must(l, tip_g("black", "acid", "copper_oxide", g));
	for (int k = 0; k < 4; ++k) {
		heat_to(l, "acid", 92, 0.15);
		must(l, wait_s(120));
	}
}
// the liquid poured off through the paper, then the black scraped after it
void filter(lab::Lab &l) {
	must(l, nlohmann::json{ { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	must(l, pour("acid", "funnel"));
	if (grams_in(l, "acid", "copper_oxide") > 0.0) {
		must(l, tip("acid", "funnel", "copper_oxide"));
	}
	must(l, wait_s(300));
}
void say(const lab::Lab &l, const char *way) {
	const lab::ItemView f = item(l, "flask");
	MESSAGE(way << ": the flask " << mol_in(l, "flask", "copper_ion") * 1000 << " mmol of copper, pH " << f.ph.value_or(-1) << ", " << f.liquid_ml << " mL, solid "
				<< f.solid_ml << " mL, sodium " << mol_in(l, "flask", "sodium_ion") * 1000 << " mmol; goals " << met(l, "copper") << met(l, "no_acid") << met(l, "clear"));
}

} // namespace

TEST_CASE("puzzles: 73, more than it can eat: far too much black, filtered, meets all three goals; just enough leaves acid; caustic soda throws the copper down, or with care brings in sodium; unfiltered, the black is in the flask (Stage 1536)") {
	{ // the walk-through's way: all 2 g, hot, filtered
		auto l = bench_of("data/puzzles/blue_no_acid.json");
		CHECK_FALSE(met(*l, "clear")); // an empty flask is not "no solid in it": it holds no water yet
		dissolve(*l, 2.0);
		filter(*l);
		say(*l, "all 2 g");
		CHECK(grams_in(*l, "funnel", "copper_oxide") > 1.0);
		CHECK(all_met(*l));
	}
	{ // just enough (0.8 g, 10.06 mmol): it slows before the last acid is used; pH about 2
		auto l = bench_of("data/puzzles/blue_no_acid.json");
		dissolve(*l, 0.8);
		filter(*l);
		say(*l, "0.8 g");
		CHECK_FALSE(met(*l, "no_acid"));
		CHECK_FALSE(all_met(*l));
	}
	{ // just enough, then all of the caustic soda to use up the acid: blue flakes, the copper lost to the paper
		auto l = bench_of("data/puzzles/blue_no_acid.json");
		dissolve(*l, 0.8);
		must(*l, pour("soda", "acid"));
		must(*l, wait_s(300));
		must(*l, nlohmann::json{ { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
		must(*l, pour("acid", "funnel"));
		must(*l, wait_s(300));
		say(*l, "0.8 g and all the soda");
		CHECK_FALSE(met(*l, "copper"));
		CHECK_FALSE(all_met(*l));
	}
	{ // just enough, then the soda half a millilitre at a time until the pH is 3.5: the copper may stay, but sodium came in
		auto l = bench_of("data/puzzles/blue_no_acid.json");
		dissolve(*l, 0.8);
		for (int k = 0; k < 40 && item(*l, "acid").ph.value_or(7) < 3.5 && grams_in(*l, "soda", "water") > 0.5; ++k) {
			must(*l, pour_ml("soda", "acid", 0.5));
			must(*l, wait_s(30));
		}
		filter(*l);
		say(*l, "0.8 g and the soda with care");
		CHECK(mol_in(*l, "flask", "sodium_ion") > 0.0001);
		CHECK_FALSE(met(*l, "clear"));
		CHECK_FALSE(all_met(*l));
	}
	{ // all 2 g, then everything poured and tipped into the flask with no paper: the black is in it
		auto l = bench_of("data/puzzles/blue_no_acid.json");
		dissolve(*l, 2.0);
		must(*l, pour("acid", "flask"));
		must(*l, tip("acid", "flask", "copper_oxide"));
		must(*l, wait_s(60));
		say(*l, "unfiltered");
		CHECK_FALSE(met(*l, "clear"));
		CHECK_FALSE(all_met(*l));
	}
}
