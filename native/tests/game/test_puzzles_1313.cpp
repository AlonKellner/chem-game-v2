// (Stage 1313) Puzzles 62 and 64 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): acid takes
// iron and not copper, faster hot; a metal that goes into water more willingly puts a less willing one back out. Each
// puzzle stage's tests in a file of their own.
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
void attach(lab::Lab &l) {
	must(l, nlohmann::json{ { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
}


} // namespace

TEST_CASE("puzzles: 62, the copper out of a grey dust: water leaves the iron with it, cold acid takes the iron slowly; hot acid takes it in minutes and leaves the copper (Stage 1313)") {
	const auto filter = [](lab::Lab &l) {
		attach(l);
		must(l, stir("dust", true));
		must(l, wait_s(10));
		by_hand(l, "dust", "funnel", 8); // stirred, so the dust goes over with the liquid
		must(l, wait_s(300));
		MESSAGE("on the paper: " << grams_in(l, "funnel", "copper") << " g of copper, " << grams_in(l, "funnel", "iron") << " g of iron");
	};
	auto water = bench_of("data/puzzles/copper_from_dust.json");
	must(*water, pour("water", "dust"));
	filter(*water);
	CHECK(grams_in(*water, "funnel", "iron") > 0.4);
	CHECK_FALSE(all_met(*water));
	auto cold = bench_of("data/puzzles/copper_from_dust.json");
	must(*cold, pour("acid", "dust"));
	must(*cold, wait_s(3600));
	MESSAGE("cold acid, an hour: " << grams_in(*cold, "dust", "iron") << " g of iron left");
	CHECK(grams_in(*cold, "dust", "iron") > 0.4);
	filter(*cold);
	CHECK_FALSE(all_met(*cold));
	auto l = bench_of("data/puzzles/copper_from_dust.json");
	must(*l, pour("acid", "dust"));
	heat(*l, "dust", 1.0);
	must(*l, wait_s(120));
	must(*l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	MESSAGE("hot acid, two minutes: " << grams_in(*l, "dust", "iron") << " g of iron at " << item(*l, "dust").celsius << " C");
	must(*l, wait_s(600));
	filter(*l);
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 64, red copper out of blue crystals: the blue water boiled down gives blue crystals back; iron dust in it puts red copper out (Stage 1313)") {
	const auto dissolve = [](lab::Lab &l) {
		must(l, pour("water", "mix"));
		must(l, stir("mix", true));
		must(l, wait_s(600));
		must(l, stir("mix", false));
		must(l, wait_s(60));
		attach(l);
		must(l, pour("mix", "funnel")); // the blue water through, the sand stays
		must(l, wait_s(300));
		must(l, nlohmann::json{ { "do", "detach" }, { "item", "funnel" } });
	};
	auto boiled = bench_of("data/puzzles/copper_from_blue.json");
	dissolve(*boiled);
	heat(*boiled, "flask", 0.3);
	must(*boiled, wait_s(1800));
	MESSAGE("boiled down: " << grams_in(*boiled, "flask", "water") << " g of water, " << grams_in(*boiled, "flask", "copper") << " g of copper");
	CHECK(grams_in(*boiled, "flask", "copper") == 0);
	must(*boiled, nlohmann::json{ { "do", "submit" }, { "item", "flask" }, { "slot", 1 } });
	CHECK_FALSE(all_met(*boiled));
	auto l = bench_of("data/puzzles/copper_from_blue.json");
	dissolve(*l);
	MESSAGE("the blue water: " << grams_in(*l, "flask", "copper_ion") << " g of copper; no sand in it, " << grams_in(*l, "flask", "quartz") << " g");
	must(*l, tip("iron", "flask", "iron"));
	must(*l, stir("flask", true));
	must(*l, wait_s(1800));
	MESSAGE("the iron in: " << grams_in(*l, "flask", "copper") << " g of copper, " << grams_in(*l, "flask", "iron") << " g of iron");
	must(*l, nlohmann::json{ { "do", "submit" }, { "item", "flask" }, { "slot", 1 } });
	CHECK(all_met(*l));
}
