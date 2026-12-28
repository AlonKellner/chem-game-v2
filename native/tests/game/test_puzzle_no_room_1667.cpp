// (Stage 1667, the user's play of 2026-12-27, note 11: "The 'chalk gone' check doesn't work. I dissolve the chalk in the acid but
// nothing happens.") Run on the runner on the OLD goal: acid poured onto the full cup A dissolves all the chalk (0 g left) but pushes
// 10 g of the solution over the rim, with 11 % of the calcium, so the goal's "calcium at least 0.0098 mol" failed and "the chalk gone"
// said no. The goal asks the chalk gone from A by dissolving (calcium at least 0.0085 mol, 85 % of the chalk's 0.00999: just under the worst real spill, the acid poured onto the full
// cup, which keeps 89 %), not that none was spilled: the water kept in B is the other goal's. The walk (water off, acid on) meets both; the chalk left in A (the acid poured
// into the water's cup after the chalk stayed) does not.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/no_room.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void run(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
nlohmann::json pour(const char *a, const char *b) {
	return nlohmann::json{ { "do", "pour" }, { "from", a }, { "to", b }, { "all", true } };
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
}
double grams_in(const lab::Lab &l, const char *id, const char *species) {
	for (const auto &i : l.view().items) {
		if (i.id == id) {
			return lab::grams(i, species);
		}
	}
	return -1;
}
bool met(const lab::Lab &l, const char *id) {
	for (const auto &g : l.view().goals) {
		if (g.id == id) {
			return g.met;
		}
	}
	FAIL("no goal " << id);
	return false;
}

} // namespace

TEST_CASE("puzzle 4: the chalk is gone when it is dissolved in the cup, whether or not some solution went over the rim (Stage 1667, note 11)") {
	{ // acid onto the full cup: the chalk dissolves, 10 g spill: the chalk is gone, the water is not kept
		auto l = bench();
		run(*l, pour("acid", "cup_a"));
		run(*l, wait_s(600));
		CHECK(met(*l, "chalk_gone"));
		CHECK_FALSE(met(*l, "water_kept"));
	}
	{ // the walk: the water off to B, the acid on the chalk: both
		auto l = bench();
		run(*l, pour("cup_a", "cup_b"));
		run(*l, pour("acid", "cup_a"));
		run(*l, wait_s(600));
		CHECK(met(*l, "chalk_gone"));
		CHECK(met(*l, "water_kept"));
	}
	// (Stage 1689, note 14 step 1) the chalk lies under A's water: a slurry, a tip from it is refused (the way is to pour the water
	// off first: the two roads that carried chalk to B follow, with the pour first; the chalk is then only damp)
	{
		auto l = bench();
		const double chalk = grams_in(*l, "cup_a", "calcium_carbonate");
		std::string why;
		CHECK_FALSE(l->command(nlohmann::json{ { "do", "tip" }, { "from", "cup_a" }, { "to", "cup_b" }, { "species", "calcium_carbonate" }, { "g", 0.5 } }.dump(), why));
		CHECK(why.find("pour it through a filter") != std::string::npos);
		CHECK(grams_in(*l, "cup_a", "calcium_carbonate") == doctest::Approx(chalk));
	}
	{ // half of the chalk tipped out undissolved (the water off first), the rest dissolved by the acid: not a win
		auto l = bench();
		run(*l, pour("cup_a", "cup_b"));
		run(*l, nlohmann::json{ { "do", "tip" }, { "from", "cup_a" }, { "to", "cup_b" }, { "species", "calcium_carbonate" }, { "g", 0.5 } });
		run(*l, pour("acid", "cup_a"));
		run(*l, wait_s(600));
		CHECK_FALSE(met(*l, "chalk_gone"));
	}
	{ // a little chalk (0.1 g) carried to B with the water (poured off first), the rest dissolved: only B's chalk term refuses the win
		auto l = bench();
		run(*l, pour("cup_a", "cup_b"));
		run(*l, nlohmann::json{ { "do", "tip" }, { "from", "cup_a" }, { "to", "cup_b" }, { "species", "calcium_carbonate" }, { "g", 0.1 } });
		run(*l, pour("acid", "cup_a"));
		run(*l, wait_s(600));
		CHECK(met(*l, "chalk_gone"));
		CHECK(grams_in(*l, "cup_b", "water") >= 69.0);
		CHECK_FALSE(met(*l, "water_kept"));
	}
	{ // the water off, and no acid: the chalk lies in A: not gone
		auto l = bench();
		run(*l, pour("cup_a", "cup_b"));
		run(*l, wait_s(600));
		CHECK_FALSE(met(*l, "chalk_gone"));
		CHECK(met(*l, "water_kept"));
	}
}
