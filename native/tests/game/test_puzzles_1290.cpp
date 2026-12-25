// (Stage 1290) Puzzles 32, 37 and 38 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): a base
// undoes acid, and a little of a cup tells about all of it. Each puzzle stage's tests in a file of their own.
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

nlohmann::json pour_ml(const std::string &from, const std::string &to, double ml) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}
nlohmann::json crumb(const std::string &to) {
	return nlohmann::json{ { "do", "tip" }, { "from", "chalk" }, { "to", to }, { "species", "calcium_carbonate" }, { "g", 0.05 } };
}
nlohmann::json stir(const char *vessel, bool on) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", on } };
}
double mol_in(const lab::Lab &l, const std::string &id, const std::string &species) { // (the ions' molar masses)
	const double g_per_mol = species == "chloride_ion" ? 35.453 : species == "sodium_ion" ? 22.990 : 40.078;
	return grams_in(l, id, species) / g_per_mol;
}

} // namespace

TEST_CASE("puzzles: 32, the chalk out of the salt with only acid: the acid on the pile eats the chalk; the caustic soda into the acid first, then onto the pile, takes the salt and leaves the chalk (Stage 1290)") {
	auto eaten = bench_of("data/puzzles/chalk_with_acid.json");
	must(*eaten, pour("acid", "pile"));
	must(*eaten, stir("pile", true));
	must(*eaten, wait_s(600));
	must(*eaten, stir("pile", false));
	must(*eaten, pour("pile", "cup"));
	MESSAGE("the acid on the pile: " << grams_in(*eaten, "pile", "calcium_carbonate") << " g of chalk, " << grams_in(*eaten, "pile", "sodium_chloride") << " g of salt");
	CHECK(grams_in(*eaten, "pile", "calcium_carbonate") < 0.1);
	CHECK_FALSE(all_met(*eaten));
	auto l = bench_of("data/puzzles/chalk_with_acid.json");
	must(*l, pour("soda", "acid"));
	must(*l, wait_s(60));
	MESSAGE("the soda into the acid: " << item(*l, "acid").celsius << " C");
	CHECK(item(*l, "acid").celsius > 25);
	must(*l, pour("acid", "pile"));
	must(*l, stir("pile", true));
	must(*l, wait_s(600));
	must(*l, stir("pile", false));
	must(*l, pour("pile", "cup"));
	MESSAGE("then onto the pile: " << grams_in(*l, "pile", "calcium_carbonate") << " g of chalk, " << grams_in(*l, "pile", "sodium_chloride") << " g of salt");
	CHECK(all_met(*l));
}

namespace {
// (Stage 1290) a little of each cup in a tube of its own, a crumb in it: whether the crumb is eaten
bool eats(lab::Lab &l, const std::string &cup, const std::string &tube, const char *jar = nullptr) {
	must(l, pour_ml(cup, tube, 2));
	if (jar != nullptr) {
		must(l, pour_ml(jar, tube, 2));
	}
	must(l, crumb(tube));
	must(l, wait_s(300));
	MESSAGE(cup << std::string(jar != nullptr ? " with the jar's acid" : "") << ": the crumb " << grams_in(l, tube, "calcium_carbonate") << " g");
	return grams_in(l, tube, "calcium_carbonate") < 0.01;
}
} // namespace

TEST_CASE("puzzles: 37, acid or water: a crumb in each cup spoils the acid; a crumb in 2 mL of each tells, and the cups go to their jugs clean (Stage 1290)") {
	const std::string cups[] = { "c1", "c2", "c3", "c4", "c5", "c6" };
	const bool acid[] = { false, true, false, true, true, false };
	auto spoilt = bench_of("data/puzzles/acid_or_water.json");
	for (int i = 0; i < 6; ++i) {
		must(*spoilt, crumb(cups[i]));
	}
	must(*spoilt, wait_s(300));
	for (int i = 0; i < 6; ++i) {
		CHECK((grams_in(*spoilt, cups[i], "calcium_carbonate") < 0.01) == acid[i]);
		must(*spoilt, pour(cups[i].c_str(), acid[i] ? "jug_acid" : "jug_water"));
	}
	MESSAGE("a crumb in each cup: the acid jug " << mol_in(*spoilt, "jug_acid", "calcium_ion") << " mol of calcium");
	CHECK_FALSE(all_met(*spoilt));
	auto l = bench_of("data/puzzles/acid_or_water.json");
	for (int i = 0; i < 6; ++i) {
		const bool fizzed = eats(*l, cups[i], "t" + std::to_string(i + 1));
		CHECK(fizzed == acid[i]);
		must(*l, pour(cups[i].c_str(), fizzed ? "jug_acid" : "jug_water"));
	}
	MESSAGE("the acid jug " << mol_in(*l, "jug_acid", "chloride_ion") << " mol of chloride; the water jug " << grams_in(*l, "jug_water", "water") << " g");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 38, acid, water or base: chalk finds the acid but not which still cup is the base; 2 mL of a still cup and 2 mL of the jar's acid with a crumb find it (Stage 1290)") {
	const std::string cups[] = { "c1", "c2", "c3", "c4", "c5", "c6" };
	const char *kind[] = { "base", "water", "acid", "water", "base", "acid" };
	const auto jug = [](const std::string &k) { return "jug_" + k; };
	auto guessed = bench_of("data/puzzles/acid_water_base.json");
	for (int i = 0; i < 6; ++i) {
		const bool fizzed = eats(*guessed, cups[i], "t" + std::to_string(i + 1));
		CHECK(fizzed == (std::string(kind[i]) == "acid"));
		const std::string k = kind[i];
		must(*guessed, pour(cups[i].c_str(), jug(fizzed ? "acid" : k == "base" ? "water" : "base").c_str())); // the still ones, guessed wrong
	}
	CHECK_FALSE(all_met(*guessed));
	auto l = bench_of("data/puzzles/acid_water_base.json");
	int next = 7;
	for (int i = 0; i < 6; ++i) {
		const bool fizzed = eats(*l, cups[i], "t" + std::to_string(i + 1));
		std::string k = "acid";
		if (!fizzed) {
			k = eats(*l, cups[i], "t" + std::to_string(next++), "jar") ? "water" : "base";
		}
		CHECK(k == kind[i]);
		must(*l, pour(cups[i].c_str(), jug(k).c_str()));
	}
	MESSAGE("jugs: acid " << mol_in(*l, "jug_acid", "chloride_ion") << " mol of chloride; water " << grams_in(*l, "jug_water", "water") << " g; base " << mol_in(*l, "jug_base", "sodium_ion") << " mol of sodium");
	CHECK(all_met(*l));
}
