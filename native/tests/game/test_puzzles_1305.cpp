// (Stage 1305) Puzzles 43 and 44 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): a dye
// shows the pH by its colour, and two dyes box the answer in. Each puzzle stage's tests in a file of their own.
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

// (Stage 1305) the dyes' forms: bromothymol blue's blue share, methyl red's red share
double blue_share(const lab::Lab &l, const std::string &id) {
	const double blue = grams_in(l, id, "bromothymol_blue_dianion"), yellow = grams_in(l, id, "bromothymol_blue_ion");
	return blue / std::max(blue + yellow, 1e-30);
}
double red_share(const lab::Lab &l, const std::string &id) { // (Stage 1431: methyl orange's)
	const double red = grams_in(l, id, "methyl_orange_aq"), yellow = grams_in(l, id, "methyl_orange_ion");
	return red / std::max(red + yellow, 1e-30);
}
double ph(const lab::Lab &l, const std::string &id) {
	return item(l, id).ph.value_or(-1.0);
}

} // namespace


TEST_CASE("puzzles: 43, blue, yellow, blue: the caustic soda turns the cup blue, the acid yellow, the soda blue again; the colour follows the pH (Stage 1305)") {
	auto l = bench_of("data/puzzles/blue_yellow_blue.json");
	const auto said = [&](const char *how) {
		MESSAGE(std::string(how) << ": pH " << ph(*l, "cup") << ", the dye " << blue_share(*l, "cup") * 100 << " % blue");
	};
	said("the cup");
	CHECK(blue_share(*l, "cup") < 0.1);
	must(*l, pour_ml("acid", "cup", 2)); // acid first: yellow it was, yellow it stays
	must(*l, wait_s(30));
	said("acid first");
	CHECK(blue_share(*l, "cup") < 0.1);
	CHECK_FALSE(all_met(*l));
	must(*l, pour_ml("soda", "cup", 4));
	must(*l, wait_s(30));
	said("the soda");
	CHECK(blue_share(*l, "cup") > 0.9);
	must(*l, pour_ml("acid", "cup", 4));
	must(*l, wait_s(30));
	said("the acid");
	CHECK(blue_share(*l, "cup") < 0.1);
	CHECK_FALSE(all_met(*l));
	must(*l, pour_ml("soda", "cup", 4));
	must(*l, wait_s(30));
	said("the soda again");
	CHECK(blue_share(*l, "cup") > 0.9);
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 44, two dyes, six cups: the first dye finds the bases and leaves four alike; the second dye goes red in the acids (Stage 1305; Stage 1431: methyl orange)") {
	const std::string cups[] = { "c1", "c2", "c3", "c4", "c5", "c6" };
	const char *kind[] = { "water", "base", "acid", "water", "acid", "base" };
	const auto jug = [](const std::string &k) { return "jug_" + k; };
	const auto first = [&](lab::Lab &l, int i) {
		const std::string t = "t" + std::to_string(i + 1);
		must(l, pour_ml(cups[i], t, 2));
		must(l, pour_ml("dye_1", t, 0.5));
		must(l, wait_s(30));
		MESSAGE(cups[i] << " with the first dye: pH " << ph(l, t) << ", " << blue_share(l, t) * 100 << " % blue");
		return blue_share(l, t) > 0.9;
	};
	auto guessed = bench_of("data/puzzles/two_dyes.json");
	for (int i = 0; i < 6; ++i) {
		const bool blue = first(*guessed, i);
		CHECK(blue == (std::string(kind[i]) == "base"));
		must(*guessed, pour(cups[i].c_str(), jug(blue ? "base" : i % 2 == 0 ? "acid" : "water").c_str())); // the four yellow, guessed
	}
	CHECK_FALSE(all_met(*guessed));
	auto l = bench_of("data/puzzles/two_dyes.json");
	int next = 7;
	for (int i = 0; i < 6; ++i) {
		std::string k = "base";
		if (!first(*l, i)) {
			const std::string t = "t" + std::to_string(next++);
			must(*l, pour_ml(cups[i], t, 2));
			must(*l, pour_ml("dye_2", t, 0.5));
			must(*l, wait_s(30));
			MESSAGE(cups[i] << " with the second dye: pH " << ph(*l, t) << ", " << red_share(*l, t) * 100 << " % red");
			k = red_share(*l, t) > 0.5 ? "acid" : "water";
		}
		CHECK(k == kind[i]);
		must(*l, pour(cups[i].c_str(), jug(k).c_str()));
	}
	CHECK(all_met(*l));
}
