// (Stage 1677, the user's play of 2026-12-27, note 12: "the salt does dissolve in the acid, even after dissolving the chalk. It kind of
// defeats the purpose of having both water and acid.") Puzzle 5's goals keep each liquid for its own solid: the water holds none of the
// chalk's calcium, the acid none of the salt's sodium beyond a pinch's worth. Run: all the salt and the chalk into the acid does not
// win; a pinch of salt tried in the acid and the rest in the water does; the walk (salt in the water, chalk in the acid) does.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/nothing_takes.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void run(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
nlohmann::json tip(const char *from, const char *to, const char *species, double g = -1.0) {
	nlohmann::json c{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species } };
	if (g < 0.0) {
		c["all"] = true;
	} else {
		c["g"] = g;
	}
	return c;
}
void settle(lab::Lab &l) {
	run(l, nlohmann::json{ { "do", "stir" }, { "vessel", "water" }, { "on", true } });
	run(l, nlohmann::json{ { "do", "stir" }, { "vessel", "acid" }, { "on", true } });
	run(l, nlohmann::json{ { "do", "wait" }, { "seconds", 300 } });
}
double mol_in(const lab::Lab &l, const char *id, const char *species) {
	for (const auto &i : l.view().items) {
		if (i.id == id) {
			return lab::mol_of(i.contents, species, i.table);
		}
	}
	return -1;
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

TEST_CASE("puzzle 5: the goals' own drawn words say each liquid is for its own solid, before the player errs (Stage 1677, Judge)") {
	auto l = bench();
	std::string salt, chalk;
	for (const auto &g : l->view().goals) {
		if (g.id == "salt_in") {
			salt = g.name;
		} else if (g.id == "chalk_in") {
			chalk = g.name;
		}
	}
	CHECK(salt == "the salt dissolved in the water, no chalk in it");
	CHECK(chalk == "the chalk dissolved in the acid, no salt in it");
}

TEST_CASE("puzzle 5: each liquid is kept for its own solid: the salt in the acid is no win, a pinch tried there is (Stage 1677, note 12)") {
	{ // all of the salt and the chalk into the acid: the water has no purpose, and the goals say so
		auto l = bench();
		run(*l, tip("salt", "acid", "sodium_chloride"));
		run(*l, tip("chalk", "acid", "calcium_carbonate"));
		settle(*l);
		CHECK_FALSE(met(*l, "chalk_in"));
		CHECK_FALSE(met(*l, "salt_in"));
	}
	{ // a pinch of salt tried in the acid (0.02 g), the rest of it in the water, the chalk in the acid: both win
		auto l = bench();
		run(*l, tip("salt", "acid", "sodium_chloride", 0.02));
		run(*l, tip("salt", "water", "sodium_chloride"));
		run(*l, tip("chalk", "acid", "calcium_carbonate"));
		settle(*l);
		CHECK(met(*l, "chalk_in"));
		CHECK(met(*l, "salt_in"));
	}
	{ // the calcium term on the water: the chalk dissolved in the water cup by the acid, the salt in it too: not the salt's win
		auto l = bench();
		run(*l, tip("salt", "water", "sodium_chloride"));
		run(*l, tip("chalk", "water", "calcium_carbonate"));
		run(*l, nlohmann::json{ { "do", "pour" }, { "from", "acid" }, { "to", "water" }, { "all", true } });
		settle(*l);
		CHECK(grams_in(*l, "water", "calcium_carbonate") < 0.025); // (the chalk is gone from the water cup: only the calcium term refuses)
		CHECK(grams_in(*l, "water", "sodium_chloride") <= 0.02);
		CHECK(mol_in(*l, "water", "sodium_ion") >= 0.016); // (the salt is dissolved: its own terms hold)
		CHECK(mol_in(*l, "water", "calcium_ion") > 0.0005); // (and the calcium is there: the term that refuses)
		CHECK_FALSE(met(*l, "salt_in"));
	}
	{ // the solid chalk term on the water: all the salt and all the chalk tipped into the water: the chalk lies there, the salt goes
		auto l = bench();
		run(*l, tip("salt", "water", "sodium_chloride"));
		run(*l, tip("chalk", "water", "calcium_carbonate"));
		settle(*l);
		CHECK(grams_in(*l, "water", "calcium_carbonate") > 0.9);
		CHECK_FALSE(met(*l, "salt_in"));
		CHECK_FALSE(met(*l, "chalk_in"));
	}
	{ // a pinch of chalk (0.02 g) tried in the water, the rest in the acid, the salt in the water: both
		auto l = bench();
		run(*l, tip("chalk", "water", "calcium_carbonate", 0.02));
		run(*l, tip("chalk", "acid", "calcium_carbonate"));
		run(*l, tip("salt", "water", "sodium_chloride"));
		settle(*l);
		CHECK(met(*l, "chalk_in"));
		CHECK(met(*l, "salt_in"));
	}
	{ // the sand's floor: a 0.02 g pinch of sand tried in each liquid, the rest handed in, with the salt and the chalk in their liquids
		auto l = bench();
		run(*l, tip("sand", "water", "quartz", 0.02));
		run(*l, tip("sand", "acid", "quartz", 0.02));
		run(*l, tip("salt", "water", "sodium_chloride"));
		run(*l, tip("chalk", "acid", "calcium_carbonate"));
		settle(*l);
		run(*l, nlohmann::json{ { "do", "submit" }, { "item", "sand" }, { "slot", 3 } });
		run(*l, nlohmann::json{ { "do", "wait" }, { "seconds", 1 } });
		CHECK(met(*l, "sand_out"));
	}
	{ // the walk
		auto l = bench();
		run(*l, tip("salt", "water", "sodium_chloride"));
		run(*l, tip("chalk", "acid", "calcium_carbonate"));
		settle(*l);
		CHECK(met(*l, "chalk_in"));
		CHECK(met(*l, "salt_in"));
	}
}
