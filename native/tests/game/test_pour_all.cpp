// A scripted pour of "all" (GAME_SPEC §13; Stage 693, docs/TDD_693_HEAP_BY_ITS_HEIGHT.md): it takes all there is at
// each step, so a liquor that gains while it runs out goes with the rest.
#include <doctest/doctest.h>

#include <cmath>
#include <string>

#include <nlohmann/json.hpp>

#include "lab/contents.hpp"
#include "lab/lab.hpp"

namespace {

using nlohmann::json;

void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
double grams(const lab::Lab &l, const std::string &id, const std::string &species) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			double g = 0.0;
			for (const lab::SubstanceView &s : v.contents) {
				g += s.species == species ? s.g : 0.0;
			}
			return g;
		}
	}
	FAIL("no item " << id);
	return 0.0;
}
// all of an item's liquid, its solvent's and its solutes', not what wets its wall
double liquid_g(const lab::Lab &l, const std::string &id) {
	double g = 0.0;
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			for (const lab::SubstanceView &s : v.contents) {
				g += (s.phase == 'l' || s.phase == 'a') && !s.wall ? s.g : 0.0;
			}
		}
	}
	return g;
}

double liquid_ml(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v.liquid_ml;
		}
	}
	FAIL("no item " << id);
	return 0.0;
}

} // namespace

TEST_CASE("a pour of all takes all there is, though its liquor gains on the way (Stage 693)") {
	// water over a bed of blue crystals, which dissolve into it as it runs out in a trickle
	const json from = { { "id", "from" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 80 }, { "at", { 26, 22 } },
		{ "contents", { { "water", { { "g", 40 } } }, { "copper_sulfate_pentahydrate", { { "g", 30 }, { "particles", 100000 } } } } } };
	const json to = { { "id", "to" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 80 }, { "at", { 31, 22 } } };
	const json bench = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", { from, to } } };
	std::string why;
	auto l = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const double before = grams(*l, "from", "copper_sulfate_pentahydrate");
	ok(*l, json{ { "do", "pour" }, { "from", "from" }, { "to", "to" }, { "all", true }, { "gentle", true } });
	const double after = grams(*l, "from", "copper_sulfate_pentahydrate");
	MESSAGE("crystals " << before << " g, then " << after << " g; water left " << grams(*l, "from", "water") << " g");
	CHECK(before - after > 0.1); // (the liquor did gain)
	// what the liquor gained on its way went with it (the old pour left 0.58 g too much), and what is left is what the
	// crystals' bed holds in its pores (Stage 1167, GAME_SPEC §11 A wet solid): the crystals left, of
	// 2.286 g/cm^3 (data/species.json), are half of their bulk (contents::PACKING) and their liquor fills the other half. Within a drop,
	// 0.05 mL: a hand is done at the last one (the user's choice, 2026-12-24, question 1249; 0.005 g and none before it)
	const double pores = after / 2.286 * (1.0 - lab::contents::PACKING) / lab::contents::PACKING, left = liquid_ml(*l, "from");
	MESSAGE("liquid left " << left << " mL, " << liquid_g(*l, "from") << " g; its bed's pores " << pores << " mL");
	CHECK(std::fabs(left - pores) <= 0.05);
}

TEST_CASE("a pour of all leaves no liquid at all where it came from: none, not a trace (Stage 693)") {
	// the separating funnel's blue solution, poured all into an empty beaker: the first form of the mend left 9.5e-9 g of
	// it, a cell whose equilibria were then solved every step (the funnel's run at twice its cost); a tolerance passes that
	const json from = { { "id", "from" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 100 }, { "at", { 26, 22 } },
		{ "contents", { { "water", { { "g", 50 } } }, { "copper_sulfate_aq", { { "mol", 0.01 } } } } } };
	const json to = { { "id", "to" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 80 }, { "at", { 31, 22 } } };
	const json bench = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", { from, to } } };
	std::string why;
	auto l = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	ok(*l, json{ { "do", "pour" }, { "from", "from" }, { "to", "to" }, { "all", true } });
	MESSAGE("liquid left " << liquid_g(*l, "from") << " g");
	CHECK(liquid_g(*l, "from") == 0.0);
}
