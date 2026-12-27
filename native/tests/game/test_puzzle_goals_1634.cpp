// (Stage 1634) The goals review (PZ1): an exploit is claimed only after it is run. Puzzle 25's goal (at least 2 g of saltpetre,
// solid, on the funnel) against the roads that skip its seed: the cold alone, the cold stirred a long while, the stirred cup
// in the room, and the salt's pinch AND the cup poured whole. None meets it: the riddle holds ("a crystal needs one of its own
// kind to start on", docs/roadmap/PUZZLE_WALKTHROUGHS.md 25). A shared law that bred new crystals in a stirred cup (Stage 1294's
// open fault) would turn the stirred road into a way past the seed: this test fails then, and the goal is judged anew.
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
	auto l = lab::Lab::open(pupil::read("data/puzzles/first_crystal.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void run(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}
double grams_in(const lab::Lab &l, const char *id, const char *species) {
	for (const auto &i : l.view().items) {
		if (i.id == id) {
			return lab::grams(i, species);
		}
	}
	return -1;
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
}
nlohmann::json stir(bool on) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", "cup" }, { "on", on } };
}
// the cup poured on the paper, its solid tipped after: the road's end
void filter(lab::Lab &l) {
	run(l, nlohmann::json{ { "do", "place" }, { "item", "cup" }, { "at", { 6, 23 } } });
	run(l, nlohmann::json{ { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	run(l, nlohmann::json{ { "do", "pour" }, { "from", "cup" }, { "to", "funnel" }, { "all", true } });
	if (grams_in(l, "cup", "potassium_nitrate") > 0.0) {
		run(l, nlohmann::json{ { "do", "tip" }, { "from", "cup" }, { "to", "funnel" }, { "species", "potassium_nitrate" }, { "all", true } });
	}
	run(l, wait_s(300));
}

} // namespace

// the unseeded cold cup, stirred, and what it holds each ten minutes: when does a stirred cup start by itself?
TEST_CASE("puzzle 25's goal: the cold cup stirred with no seed, by the ten minutes (a probe, Stage 1634)") {
	auto l = bench();
	run(*l, nlohmann::json{ { "do", "stand" }, { "item", "cup" }, { "in", "bath" } });
	run(*l, wait_s(600));
	run(*l, stir(true));
	for (int k = 1; k <= 12; ++k) {
		run(*l, wait_s(300));
		MESSAGE("stirred " << k * 5 << " min, no seed: " << grams_in(*l, "cup", "potassium_nitrate") << " g solid");
	}
}
TEST_CASE("puzzle 25's goal: no road skips the seed: the cold alone, the cold stirred an hour, the cup in the room stirred, each poured whole on the paper leaves under 0.2 g of saltpetre (Stage 1634)") {
	{ // the cold alone, an hour
		auto l = bench();
		run(*l, nlohmann::json{ { "do", "stand" }, { "item", "cup" }, { "in", "bath" } });
		run(*l, wait_s(3600));
		MESSAGE("the cold alone, 1 h: " << grams_in(*l, "cup", "potassium_nitrate") << " g solid");
		CHECK(grams_in(*l, "cup", "potassium_nitrate") < 0.01);
		filter(*l);
		CHECK(grams_in(*l, "funnel", "potassium_nitrate") < 0.2);
		CHECK_FALSE(all_met(*l));
	}
	{ // the cold, stirred, no seed
		auto l = bench();
		run(*l, nlohmann::json{ { "do", "stand" }, { "item", "cup" }, { "in", "bath" } });
		run(*l, wait_s(600));
		run(*l, stir(true));
		run(*l, wait_s(3600));
		run(*l, stir(false));
		MESSAGE("the cold stirred, no seed, 1 h: " << grams_in(*l, "cup", "potassium_nitrate") << " g solid");
		CHECK(grams_in(*l, "cup", "potassium_nitrate") < 0.01);
		filter(*l);
		CHECK(grams_in(*l, "funnel", "potassium_nitrate") < 0.2);
		CHECK_FALSE(all_met(*l));
	}
	{ // in the room, stirred, no bath, no seed
		auto l = bench();
		run(*l, stir(true));
		run(*l, wait_s(3600));
		run(*l, stir(false));
		MESSAGE("the room stirred, 1 h: " << grams_in(*l, "cup", "potassium_nitrate") << " g solid");
		CHECK(grams_in(*l, "cup", "potassium_nitrate") < 0.01);
		filter(*l);
		CHECK_FALSE(all_met(*l));
	}
}
