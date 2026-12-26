// (Stage 1301) Puzzles 39 and 40 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): the heat,
// and the salt, of an acid and a base undoing each other. Each puzzle stage's tests in a file of their own.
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

void heat(lab::Lab &l, const char *vessel, double valve) {
	must(l, nlohmann::json{ { "do", "heat" }, { "burner", "burner" }, { "vessel", vessel } });
	must(l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", valve } });
}

} // namespace

nlohmann::json tip_all(const char *from, const char *to, const char *species) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "all", true } };
}

TEST_CASE("puzzles: 39, hot without a fire: the water leaves saltpetre lying, and so would the soda's water cold; the caustic soda into the acid heats it and the last grain goes (Stage 1301)") {
	const auto start = [](lab::Lab &l) {
		must(l, tip_all("saltpetre", "acid", "potassium_nitrate"));
		must(l, stir("acid", true));
		must(l, wait_s(600));
		MESSAGE("into the acid: " << grams_in(l, "acid", "potassium_nitrate") << " g left");
		must(l, pour("water", "acid"));
		must(l, wait_s(600));
		MESSAGE("the water in: " << grams_in(l, "acid", "potassium_nitrate") << " g left at " << item(l, "acid").celsius << " C");
	};
	auto l = bench_of("data/puzzles/hot_without_fire.json");
	start(*l);
	CHECK(grams_in(*l, "acid", "potassium_nitrate") > 5);
	CHECK_FALSE(all_met(*l));
	// the soda's water alone, with no soda in it: the room is not the water's
	nlohmann::json doc = nlohmann::json::parse(pupil::read("data/puzzles/hot_without_fire.json"));
	for (auto &i : doc["items"]) {
		if (i["id"] == "soda") {
			i["contents"].erase("sodium_hydroxide_aq");
		}
	}
	std::string why;
	auto cold = lab::Lab::open(doc.dump(), why);
	REQUIRE_MESSAGE(cold != nullptr, why);
	start(*cold);
	must(*cold, pour("soda", "acid"));
	must(*cold, wait_s(600));
	MESSAGE("the soda's water alone: " << grams_in(*cold, "acid", "potassium_nitrate") << " g left at " << item(*cold, "acid").celsius << " C");
	CHECK(grams_in(*cold, "acid", "potassium_nitrate") > 1);
	must(*l, pour("soda", "acid"));
	must(*l, wait_s(60));
	MESSAGE("the soda in: " << grams_in(*l, "acid", "potassium_nitrate") << " g left at " << item(*l, "acid").celsius << " C");
	CHECK(item(*l, "acid").celsius > 40);
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 40, salt from two that bite: the acid boiled alone goes whole and the soda boiled alone stays a syrup, neither with any salt; both into the dish boil dry to 2.3 g of table salt (Stage 1301)") {
	for (const char *one : { "acid", "soda" }) {
		auto l = bench_of("data/puzzles/salt_from_two.json");
		heat(*l, one, 0.3);
		must(*l, wait_s(1800));
		MESSAGE(std::string(one) << " boiled alone: " << grams_in(*l, one, "water") << " g of water, " << grams_in(*l, one, "sodium_chloride") << " g of salt");
		if (std::string(one) == "acid") {
			CHECK(grams_in(*l, one, "water") < 1e-3); // (Stage 1364: its hydrogen chloride leaves with its water)
		} else {
			CHECK(grams_in(*l, one, "water") > 1);
		}
		CHECK(grams_in(*l, one, "sodium_chloride") == 0);
		CHECK_FALSE(all_met(*l));
	}
	auto l = bench_of("data/puzzles/salt_from_two.json");
	must(*l, pour("acid", "dish"));
	must(*l, pour("soda", "dish"));
	must(*l, wait_s(30));
	heat(*l, "dish", 0.3);
	must(*l, wait_s(1800));
	MESSAGE("both boiled: " << grams_in(*l, "dish", "water") << " g of water, " << grams_in(*l, "dish", "sodium_chloride") << " g of salt");
	CHECK(all_met(*l));
}
