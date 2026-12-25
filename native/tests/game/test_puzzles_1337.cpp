// (Stage 1337) Puzzle 77 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): copper all the way
// round, through five forms and home. Each puzzle stage's tests in a file of their own.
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
nlohmann::json pour_ml(const char *from, const char *to, double ml) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}
// the liquid poured through the paper 40 mL at a time, then the solids scraped after it
void filter(lab::Lab &l, const char *from, const char *funnel, const char *into, std::initializer_list<const char *> solids) {
	must(l, nlohmann::json{ { "do", "attach" }, { "item", funnel }, { "to", into } });
	while (grams_in(l, from, "water") > 40.0) {
		must(l, pour_ml(from, funnel, 40));
		must(l, wait_s(180));
	}
	must(l, pour(from, funnel));
	for (const char *s : solids) {
		if (grams_in(l, from, s) > 0.0) {
			must(l, tip(from, funnel, s));
		}
	}
	must(l, wait_s(300));
	must(l, nlohmann::json{ { "do", "detach" }, { "item", funnel } });
	must(l, wait_s(30)); // a pour just after a detach: see 1316's puzzle 68 (Stage 1319 mends it)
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

} // namespace

TEST_CASE("puzzles: 77, copper all the way round: burnt black, blue in acid, blue flakes, blue again, red with iron; handed in with the spare iron it is not clean, and acid for the spare iron leaves the copper alone (Stage 1337)") {
	const auto round = [](lab::Lab &l) {

		heat(l, "dish", 1);
		for (int k = 0; k < 6; ++k) {
			must(l, wait_s(300));
			MESSAGE("burning " << 5 * (k + 1) << " min: " << item(l, "dish").celsius << " C, copper " << grams_in(l, "dish", "copper") << " g, black " << grams_in(l, "dish", "copper_oxide") << " g");
			if (grams_in(l, "dish", "copper") < 0.005) {
				break;
			}
		}
		off(l);
		must(l, wait_s(300));
		must(l, stir("acid", true));
		must(l, tip("dish", "acid", "copper_oxide"));
		for (int k = 0; k < 12; ++k) {
			heat_to(l, "acid", 92, 0.15);
			must(l, wait_s(100));
			if (grams_in(l, "acid", "copper_oxide") < 0.002) {
				break;
			}
		}
		MESSAGE("blue: black left " << grams_in(l, "acid", "copper_oxide") << " g, copper ion " << mol_in(l, "acid", "copper_ion") * 1000 << " mmol, pH " << item(l, "acid").ph.value_or(-1) << ", water " << grams_in(l, "acid", "water") << " g");
		must(l, wait_s(600));
		must(l, pour("soda", "acid"));
		must(l, wait_s(300));
		MESSAGE("flakes: " << grams_in(l, "acid", "copper_hydroxide") << " g blue, " << grams_in(l, "acid", "copper_oxide") << " g black, copper ion left " << mol_in(l, "acid", "copper_ion") * 1e6 << " umol, pH " << item(l, "acid").ph.value_or(-1));
		filter(l, "acid", "funnel", "flask", { "copper_hydroxide", "copper_oxide" });
		MESSAGE("on the paper: " << grams_in(l, "funnel", "copper_hydroxide") << " g blue, " << grams_in(l, "funnel", "copper_oxide") << " g black; through: " << mol_in(l, "flask", "copper_ion") * 1e6 << " umol copper");
		must(l, stir("acid_2", true));
		for (const char *s : { "copper_hydroxide", "copper_oxide" }) {
			if (grams_in(l, "funnel", s) > 0.0) {
				must(l, tip("funnel", "acid_2", s));
			}
		}
		must(l, wait_s(600));
		MESSAGE("blue again: " << mol_in(l, "acid_2", "copper_ion") * 1000 << " mmol copper, flakes " << grams_in(l, "acid_2", "copper_hydroxide") << " g, black " << grams_in(l, "acid_2", "copper_oxide") << " g, pH " << item(l, "acid_2").ph.value_or(-1));
		must(l, tip("iron", "acid_2", "iron"));
		must(l, wait_s(3600));
		MESSAGE("iron in: " << grams_in(l, "acid_2", "copper") << " g copper, " << grams_in(l, "acid_2", "iron") << " g iron, copper ion " << mol_in(l, "acid_2", "copper_ion") * 1e6 << " umol");
	};
	auto grey = bench_of("data/puzzles/copper_round.json");
	round(*grey);
	filter(*grey, "acid_2", "funnel_2", "flask_2", { "copper", "iron" });
	must(*grey, nlohmann::json{ { "do", "submit" }, { "item", "funnel_2" }, { "slot", 1 } });
	MESSAGE("with the spare iron: " << grams_in(*grey, "funnel_2", "copper") << " g of copper, " << grams_in(*grey, "funnel_2", "iron") << " g of iron");
	CHECK_FALSE(all_met(*grey));

	auto l = bench_of("data/puzzles/copper_round.json");
	round(*l);
	must(*l, pour("acid_3", "acid_2"));
	heat_to(*l, "acid_2", 85, 0.15);
	must(*l, wait_s(1200));
	MESSAGE("warm acid: " << grams_in(*l, "acid_2", "copper") << " g copper, " << grams_in(*l, "acid_2", "iron") << " g iron");
	filter(*l, "acid_2", "funnel_2", "flask_2", { "copper", "iron" });
	MESSAGE("the paper: " << grams_in(*l, "funnel_2", "copper") << " g copper, " << grams_in(*l, "funnel_2", "iron") << " g iron, " << grams_in(*l, "funnel_2", "copper_oxide") << " g black");
	must(*l, nlohmann::json{ { "do", "submit" }, { "item", "funnel_2" }, { "slot", 1 } });
	CHECK(all_met(*l));
}
