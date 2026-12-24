// A wet solid (Stage 1167, GAME_SPEC §11): poured off, a bed keeps the liquid its pores hold, and what is dissolved in it.
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>

namespace {

using nlohmann::json;

void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
json vessel(const char *id, double ml, int x, json contents) {
	return { { "id", id }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", ml }, { "wall", "glass" }, { "wall_g", ml > 100 ? 100 : 30 }, { "at", { x, 7 } }, { "contents", contents } };
}
std::unique_ptr<lab::Lab> open(double sand_um, double water_g, double salt_mol) {
	const json sand{ { "g", 20 }, { "sizes", json::array({ { { "um", sand_um }, { "share", 1 } } }) } };
	json contents{ { "quartz", sand }, { "water", { { "g", water_g } } } };
	if (salt_mol > 0.0) {
		contents["sodium_chloride_aq"] = { { "mol", salt_mol } };
	}
	const json bench{ { "format", "chem-bench/2" }, { "grid", { 40, 15 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
		{ "items", { vessel("dish", 50, 4, contents), vessel("tap", 1000, 12, { { "water", { { "g", 600 } } } }), vessel("waste", 1000, 24, json::object()) } } };
	std::string why;
	auto l = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
lab::ItemView dish(const lab::Lab &l) { return l.view().items.at(0); }
double grams(const lab::ItemView &v, const std::string &species) {
	double g = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		g += s.species == species ? s.g : 0.0;
	}
	return g;
}

} // namespace

TEST_CASE("wet solid: fine sand poured off keeps its pores full of its brine, pebbles a part, by a script's pour and a hand's alike (Stage 1167)") {
	// 20 g of sand, 7.55 mL of grains in a heap of twice that: 7.55 mL of pores, some 2 cm high
	auto fine = open(200, 25, 0.0);
	ok(*fine, { { "do", "pour" }, { "from", "dish" }, { "to", "waste" }, { "all", true } });
	const double kept = dish(*fine).liquid_ml;
	auto coarse = open(10000, 25, 0.0); // (pebbles: their gaps hold some 4 mm of water, the bed is 12)
	ok(*coarse, { { "do", "pour" }, { "from", "dish" }, { "to", "waste" }, { "all", true } });
	const double gravel = dish(*coarse).liquid_ml;
	MESSAGE("200 um keeps " << kept << " mL, 10 mm " << gravel);
	CHECK(kept == doctest::Approx(20.0 / 2.65).epsilon(0.02));
	CHECK(gravel < 0.5 * kept);
	CHECK(gravel > 0.02 * kept);
	CHECK(grams(dish(*fine), "quartz") == doctest::Approx(20.0).epsilon(1e-6)); // (its sand stays)
	// again: nothing more runs
	ok(*fine, { { "do", "pour" }, { "from", "dish" }, { "to", "waste" }, { "all", true } });
	CHECK(dish(*fine).liquid_ml == doctest::Approx(kept).epsilon(0.01));
	// by hand, at a tilt that leaves the sand: no more than a script's leaves
	auto hand = open(200, 25, 0.0);
	double least = 25.0;
	for (int k = 0; k < 9; ++k) { // (tilted further and further)
		ok(*hand, { { "do", "pour" }, { "from", "dish" }, { "to", "waste" }, { "rate", 0.55 + 0.05 * k } });
		ok(*hand, { { "do", "wait" }, { "seconds", 20 } });
		const lab::ItemView v = dish(*hand);
		MESSAGE("by hand at " << 0.55 + 0.05 * k << ": " << v.liquid_ml << " mL, sand " << grams(v, "quartz"));
		CHECK(v.liquid_ml > 0.97 * kept * grams(v, "quartz") / 20.0);
		least = std::min(least, v.liquid_ml);
	}
	CHECK(least < 15.0); // (it did pour)
	// one lump of a metal has no pores: its water runs off whole
	std::string why;
	auto lump = lab::Lab::open(json{ { "format", "chem-bench/2" }, { "grid", { 40, 15 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
		{ "items", { vessel("dish", 50, 4, { { "iron", { { "g", 20 }, { "particles", 1 } } }, { "water", { { "g", 25 } } } }), vessel("waste", 1000, 24, json::object()) } } }.dump(), why);
	REQUIRE_MESSAGE(lump != nullptr, why);
	ok(*lump, { { "do", "pour" }, { "from", "dish" }, { "to", "waste" }, { "all", true } });
	CHECK(dish(*lump).liquid_ml < 0.01);
}

TEST_CASE("wet solid: sand is rinsed of its salt by many small waters, each leaving its pores' share (Stage 1167)") {
	auto l = open(200, 10, 0.05);
	ok(*l, { { "do", "pour" }, { "from", "dish" }, { "to", "waste" }, { "all", true } });
	double was = grams(dish(*l), "sodium_chloride_aq");
	for (int k = 0; k < 4; ++k) {
		const double kept = dish(*l).liquid_ml;
		ok(*l, { { "do", "pour" }, { "from", "tap" }, { "to", "dish" }, { "ml", 15 } });
		ok(*l, { { "do", "stir" }, { "vessel", "dish" }, { "on", true } });
		ok(*l, { { "do", "wait" }, { "seconds", 30 } });
		ok(*l, { { "do", "stir" }, { "vessel", "dish" }, { "on", false } });
		ok(*l, { { "do", "wait" }, { "seconds", 60 } });
		ok(*l, { { "do", "pour" }, { "from", "dish" }, { "to", "waste" }, { "all", true } });
		const double salt = grams(dish(*l), "sodium_chloride_aq") + grams(dish(*l), "sodium_ion") * 58.44 / 22.99;
		MESSAGE("rinse " << k + 1 << ": " << salt << " g of salt");
		if (was > 0.0) {
			CHECK(salt / was == doctest::Approx(kept / (kept + 15.0)).epsilon(0.05));
		}
		was = salt;
	}
}

TEST_CASE("wet solid: tipped out after its liquid is poured off, a bed takes its pores' brine with it, a part of it its part; a dry one nothing (Stage 1167)") {
	auto l = open(200, 25, 0.0171);
	ok(*l, { { "do", "pour" }, { "from", "dish" }, { "to", "waste" }, { "all", true } });
	const double kept = dish(*l).liquid_ml, salt = grams(dish(*l), "sodium_ion");
	REQUIRE(kept > 5.0);
	ok(*l, { { "do", "tip" }, { "species", "quartz" }, { "from", "dish" }, { "to", "waste" }, { "g", 10 } });
	MESSAGE("half tipped: " << kept << " to " << dish(*l).liquid_ml << " mL");
	CHECK(dish(*l).liquid_ml == doctest::Approx(0.5 * kept).epsilon(0.02));
	CHECK(grams(dish(*l), "sodium_ion") == doctest::Approx(0.5 * salt).epsilon(0.02));
	ok(*l, { { "do", "tip" }, { "species", "quartz" }, { "from", "dish" }, { "to", "waste" }, { "all", true } });
	MESSAGE("all tipped: " << dish(*l).liquid_ml << " mL");
	CHECK(dish(*l).liquid_ml < 0.02 * kept);
}

TEST_CASE("wet solid: a bed that dissolves under its water is poured off as fast as one that does not: a hand is done at the last drop (Stage 1167)") {
	// (ammine's crystals, records 2026-12-24: each step gave up a trace more, and the pour ran its whole minute past its time)
	const auto steps = [](const char *solid, double grams_of) {
		const json grains{ { "g", grams_of }, { "sizes", json::array({ { { "um", 300 }, { "share", 1 } } }) } };
		const json bench{ { "format", "chem-bench/2" }, { "grid", { 40, 15 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
			{ "items", { vessel("dish", 50, 4, json{ { solid, grains }, { "water", { { "g", 25 } } } }), vessel("waste", 1000, 24, json::object()) } } };
		std::string why;
		auto l = lab::Lab::open(bench.dump(), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		const int64_t before = l->step();
		ok(*l, { { "do", "pour" }, { "from", "dish" }, { "to", "waste" }, { "all", true } });
		CHECK(grams(dish(*l), solid) > 1.0); // (a bed still lies there)
		CHECK(dish(*l).liquid_ml > 0.5); // (and keeps its liquid)
		return l->step() - before;
	};
	const int64_t sand = steps("quartz", 20.0), salt = steps("sodium_chloride", 20.0);
	MESSAGE("steps: sand " << sand << ", salt " << salt);
	CHECK(salt < 2 * sand + 60);
}
