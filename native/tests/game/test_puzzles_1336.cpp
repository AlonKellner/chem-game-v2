// (Stage 1336) Puzzles 36 and 66 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): a gas has
// weight; to bring in nothing new, make the helper from what you already have. Each puzzle stage's tests in a file of their own.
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
nlohmann::json tip(const char *from, const char *to, const char *species) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "all", true } };
}
nlohmann::json pour_ml(const char *from, const char *to, double ml) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}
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
double mol_in(const lab::Lab &l, const std::string &id, const std::string &species) {
	double mol = 0;
	for (const auto &x : item(l, id).contents) {
		if (x.species == species && !x.wall) {
			mol += x.mol;
		}
	}
	return mol;
}
double scale_g(const lab::Lab &l) {
	return item(l, "scale").display_g.value_or(-1.0);
}

} // namespace

TEST_CASE("puzzles: 36, lighter with nothing poured away: from cup to cup the weight stays; the chalk in the acid fizzes and the scales read 2.2 g less (Stage 1336)") {
	auto same = bench_of("data/puzzles/lighter.json");
	must(*same, nlohmann::json{ { "do", "weigh" }, { "balance", "scale" }, { "vessel", "acid" } });
	const double before = scale_g(*same);
	must(*same, pour("acid", "cup"));
	must(*same, pour("cup", "acid"));
	must(*same, wait_s(60));
	MESSAGE("poured cup to cup and back: " << before << " g, then " << scale_g(*same) << " g");
	CHECK_FALSE(all_met(*same));

	auto l = bench_of("data/puzzles/lighter.json");
	must(*l, nlohmann::json{ { "do", "weigh" }, { "balance", "scale" }, { "vessel", "acid" } });
	const double start = scale_g(*l);
	must(*l, tip("chalk", "acid", "calcium_carbonate"));
	must(*l, stir("acid", true));
	for (int k = 0; k < 6; ++k) {
		must(*l, wait_s(300));
		MESSAGE((k + 1) * 5 << " min: the scales " << scale_g(*l) << " g (" << start - scale_g(*l) << " g of the cup's acid and chalk gone, the cup holding " << item(*l, "acid").contents.size() << " things), chalk left " << grams_in(*l, "acid", "calcium_carbonate") << " g");
	}
	CHECK(all_met(*l));
}


TEST_CASE("puzzles: 66, make your own helper: caustic soda takes the iron out but leaves its salt; flakes made from a sample of the same water, rinsed, take it out and bring in only copper (Stage 1336)") {
	auto soda = bench_of("data/puzzles/own_helper.json");
	must(*soda, stir("water", true));
	double poured = 0;
	while (poured < 12 && item(*soda, "water").ph.value_or(0) < 3.5) {
		must(*soda, pour_ml("soda", "water", 0.5));
		poured += 0.5;
		must(*soda, wait_s(60));
	}
	MESSAGE("soda straight in, " << poured << " mL: pH " << item(*soda, "water").ph.value_or(-1) << ", rust " << grams_in(*soda, "water", "iron_iii_hydroxide") << " g, blue flakes " << grams_in(*soda, "water", "copper_hydroxide") << " g");
	filter(*soda, "water", "funnel_2", "flask_2", { "iron_iii_hydroxide", "copper_hydroxide" });
	MESSAGE("  its water: " << mol_in(*soda, "flask_2", "copper_ion") * 1000 << " mmol copper, " << mol_in(*soda, "flask_2", "iron_iii_ion") * 1e6 << " umol iron, " << mol_in(*soda, "flask_2", "sodium_ion") * 1000 << " mmol sodium");
	CHECK_FALSE(all_met(*soda));

	auto l = bench_of("data/puzzles/own_helper.json");
	must(*l, pour_ml("water", "cup", 10));
	must(*l, pour_ml("soda", "cup", 12));
	must(*l, stir("cup", true));
	must(*l, wait_s(300));
	MESSAGE("the sample with the soda: pH " << item(*l, "cup").ph.value_or(-1) << ", " << grams_in(*l, "cup", "copper_hydroxide") << " g of blue flakes, " << grams_in(*l, "cup", "iron_iii_hydroxide") << " g of rust");
	filter(*l, "cup", "funnel", "flask", { "copper_hydroxide", "iron_iii_hydroxide", "copper_oxide" });
	for (int k = 0; k < 2; ++k) { // rinsed
		must(*l, { { "do", "place" }, { "item", "cup_2" }, { "at", { 31, 23 } } }); // (Stage 1877: from the tap, in the spare cup)
		must(*l, { { "do", "fill" }, { "tap", "tap" }, { "to_ml", 20.5 } });
		must(*l, wait_s(10));
		must(*l, { { "do", "place" }, { "item", "cup_2" }, { "at", { 15, 23 } } });
		must(*l, pour_ml("cup_2", "funnel", 20));
		must(*l, wait_s(300));
	}
	must(*l, nlohmann::json{ { "do", "detach" }, { "item", "funnel" } });
	must(*l, wait_s(30)); // (Stage 1319 mends a pour straight after a detach)
	MESSAGE("the flakes rinsed: " << mol_in(*l, "funnel", "sodium_ion") * 1e6 << " umol of sodium left with them");
	for (const char *s : { "copper_hydroxide", "iron_iii_hydroxide", "copper_oxide" }) {
		if (grams_in(*l, "funnel", s) > 0.0) {
			must(*l, tip("funnel", "water", s));
		}
	}
	must(*l, stir("water", true));
	for (int k = 0; k < 2; ++k) {
		must(*l, wait_s(600));
		MESSAGE(std::to_string(10 * (k + 1)) << " min: pH " << item(*l, "water").ph.value_or(-1) << ", iron dissolved " << (mol_in(*l, "water", "iron_iii_ion") + mol_in(*l, "water", "iron_hydroxo_ion")) * 1e6 << " umol, flakes " << grams_in(*l, "water", "copper_hydroxide") << " g");
	}
	filter(*l, "water", "funnel_2", "flask_2", { "iron_iii_hydroxide", "copper_hydroxide", "copper_oxide" });
	MESSAGE("filtered: " << mol_in(*l, "flask_2", "copper_ion") * 1000 << " mmol copper, " << (mol_in(*l, "flask_2", "iron_iii_ion") + mol_in(*l, "flask_2", "iron_hydroxo_ion")) * 1e6 << " umol iron, " << mol_in(*l, "flask_2", "sodium_ion") * 1e6 << " umol sodium");
	CHECK(all_met(*l));
}
