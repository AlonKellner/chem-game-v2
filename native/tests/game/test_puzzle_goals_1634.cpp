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

TEST_CASE("puzzle 25's goal: the unseeded cup: cold alone stays clear an hour; stirred, it is clear at 15 min and starts by itself by 25 (physics, said true), and the room's stirred cup does nothing (Stage 1634)") {
	{ // the cold alone, an hour
		auto l = bench();
		run(*l, nlohmann::json{ { "do", "stand" }, { "item", "cup" }, { "in", "bath" } });
		run(*l, wait_s(3600));
		CHECK(grams_in(*l, "cup", "potassium_nitrate") < 0.01);
		filter(*l);
		CHECK_FALSE(all_met(*l));
	}
	const auto stirred_for = [](double minutes) {
		auto l = bench();
		run(*l, nlohmann::json{ { "do", "stand" }, { "item", "cup" }, { "in", "bath" } });
		run(*l, wait_s(600));
		run(*l, stir(true));
		run(*l, wait_s(minutes * 60.0));
		run(*l, stir(false));
		return l;
	};
	{ // 15 minutes stirred, no seed: still clear, nothing on the paper
		auto l = stirred_for(15.0);
		MESSAGE("stirred 15 min, no seed: " << grams_in(*l, "cup", "potassium_nitrate") << " g solid");
		CHECK(grams_in(*l, "cup", "potassium_nitrate") < 0.01);
		filter(*l);
		CHECK_FALSE(all_met(*l));
	}
	{ // 30 minutes stirred, no seed: a stirred cold cup that is full of what it cannot hold starts by itself, measured 2.5 g at 30 min
		// (and 0.006 g at 20 min, 2.2 g at 25): physics, not an exploit (the same ruling as puzzle 7's two hours); the seed gives the same grams
		// in about 20 minutes. The words (hint 1, the explanation) say it.
		auto l = stirred_for(30.0);
		MESSAGE("stirred 30 min, no seed: " << grams_in(*l, "cup", "potassium_nitrate") << " g solid");
		CHECK(grams_in(*l, "cup", "potassium_nitrate") > 2.0);
		filter(*l);
		CHECK(all_met(*l));
	}
	{ // in the room, stirred, no bath, no seed
		auto l = bench();
		run(*l, stir(true));
		run(*l, wait_s(3600));
		run(*l, stir(false));
		CHECK(grams_in(*l, "cup", "potassium_nitrate") < 0.01);
		filter(*l);
		CHECK_FALSE(all_met(*l));
	}
}
