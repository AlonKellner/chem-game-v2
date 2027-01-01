// (Stage 1327) Puzzles 35 and 74 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): the fizz
// is a gas that stays one at room temperature; a helper that can be got rid of afterwards, and got rid of. Each puzzle
// stage's tests in a file of their own.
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
// the liquid poured off through the paper, then the solids scraped after it
void filter(lab::Lab &l, const char *from, const char *into, std::initializer_list<const char *> solids) {
	must(l, nlohmann::json{ { "do", "attach" }, { "item", "funnel" }, { "to", into } });
	must(l, pour(from, "funnel"));
	for (const char *s : solids) {
		if (grams_in(l, from, s) > 0.0) {
			must(l, tip(from, "funnel", s));
		}
	}
	must(l, wait_s(300));
}

double balloon_ml(const lab::Lab &l) {
	return item(l, "balloon").gas_ml;
}

} // namespace

TEST_CASE("puzzles: 35, fill the balloon, keep it full: hot air swells it and leaves it hanging when cool; the fizz of acid on chalk, the balloon on at once, keeps it up (Stage 1327)") {
	auto air = bench_of("data/puzzles/balloon_full.json");
	must(*air, nlohmann::json{ { "do", "attach" }, { "item", "balloon" }, { "to", "flask" } });
	heat_to(*air, "flask", 90, 0.3);
	const double hot = balloon_ml(*air);
	must(*air, wait_s(2400));
	MESSAGE("hot air: " << hot << " mL in the balloon at 90 C; cooled to " << item(*air, "flask").celsius << " C, "  << balloon_ml(*air) << " mL");
	CHECK(hot > 30.0);
	CHECK_FALSE(all_met(*air));
	auto late = bench_of("data/puzzles/balloon_full.json"); // the chalk in first: its gas is gone before the balloon is on
	must(*late, pour("acid", "flask"));
	must(*late, tip("chalk", "flask", "calcium_carbonate"));
	must(*late, nlohmann::json{ { "do", "attach" }, { "item", "balloon" }, { "to", "flask" } });
	must(*late, wait_s(600));
	MESSAGE("the chalk first, the balloon after: " << balloon_ml(*late) << " mL");
	CHECK_FALSE(all_met(*late));
	auto l = bench_of("data/puzzles/balloon_full.json");
	must(*l, pour("acid", "flask"));
	must(*l, nlohmann::json{ { "do", "attach" }, { "item", "balloon" }, { "to", "flask" } }); // on at once, as the chalk goes in
	must(*l, tip("chalk", "flask", "calcium_carbonate"));
	must(*l, wait_s(1800));
	MESSAGE("the fizz: " << balloon_ml(*l) << " mL in the balloon at " << item(*l, "flask").celsius << " C; " << grams_in(*l, "flask", "calcium_carbonate") << " g of chalk left");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 74, red out of black: plenty of iron leaves grey iron among the copper; warm acid eats the spare iron and leaves the copper (Stage 1327)") {
	const auto blue = [](lab::Lab &l) {
		// (Stage 1823: one acid of 1 M, as written: half of it on the black, the rest kept for the spare iron)
		must(l, nlohmann::json{ { "do", "pour" }, { "from", "acid" }, { "to", "black" }, { "ml", 30 } });
		must(l, stir("black", true));
		for (int k = 0; k < 8; ++k) { // kept hot a while
			heat_to(l, "black", 92, 0.15);
			must(l, wait_s(100));
		}
		filter(l, "black", "flask", { "copper_oxide" });
		must(l, nlohmann::json{ { "do", "detach" }, { "item", "funnel" } });
		must(l, wait_s(30)); // a pour just after a detach: see 1316's puzzle 68 (Stage 1319 mends it)
		MESSAGE("blue: " << grams_in(l, "funnel", "copper_oxide") << " g of black on the paper, " << grams_in(l, "flask", "copper_ion") / 63.546 << " mol of copper in the flask");
		must(l, stir("flask", true));
		must(l, tip("iron", "flask", "iron"));
		must(l, wait_s(3600));
		MESSAGE("the iron in: " << grams_in(l, "flask", "copper") << " g of copper, " << grams_in(l, "flask", "iron") << " g of iron left");
	};
	auto grey = bench_of("data/puzzles/red_out_of_black.json");
	blue(*grey);
	filter(*grey, "flask", "flask_2", { "copper", "iron" });
	must(*grey, nlohmann::json{ { "do", "detach" }, { "item", "funnel" } });
	must(*grey, nlohmann::json{ { "do", "submit" }, { "item", "funnel" }, { "slot", 1 } });
	CHECK_FALSE(all_met(*grey));
	auto l = bench_of("data/puzzles/red_out_of_black.json");
	blue(*l);
	must(*l, pour("acid", "flask"));
	heat_to(*l, "flask", 85, 0.15);
	must(*l, wait_s(1200));
	MESSAGE("warm acid: " << grams_in(*l, "flask", "copper") << " g of copper, " << grams_in(*l, "flask", "iron") << " g of iron left");
	filter(*l, "flask", "flask_2", { "copper", "iron" });
	must(*l, nlohmann::json{ { "do", "detach" }, { "item", "funnel" } });
	MESSAGE("the paper: " << grams_in(*l, "funnel", "copper") << " g of copper, " << grams_in(*l, "funnel", "iron") << " g of iron, " << grams_in(*l, "funnel", "copper_oxide") << " g of black");
	must(*l, nlohmann::json{ { "do", "submit" }, { "item", "funnel" }, { "slot", 1 } });
	CHECK(all_met(*l));
}

