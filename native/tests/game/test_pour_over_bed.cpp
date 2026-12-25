// A pour of all over a bed leaves what the bed keeps, whatever the step's length (Stage 1468,
// docs/TDD_1468_SOLUTION_VOLUME.md; the rule agreed with Chem, its limits set before the first run)
#include <doctest/doctest.h>

#include "lab/conditions.hpp"
#include "lab/lab.hpp"

#include <cmath>
#include <memory>
#include <string>

namespace {

// the yield experiment's own beaker (data/benches/yield.json, its tutorial's steps 6 to 10): 1.54 g of copper sulfate
// crystals' copper in 50 mL of water, 15 mL of 1 M sodium hydroxide poured in, stirred: 0.0062 mol of copper hydroxide,
// a fine precipitate its liquid holds up
const char *const PRECIPITATE = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 21, "air_mol": 1000}, "items": [
	{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [23, 23],
		"contents": {"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.00617}}},
	{"id": "base", "kind": "vessel", "glassware": "bottle", "volume_ml": 500, "wall": "glass", "wall_g": 300, "at": [39, 22],
		"contents": {"water": {"g": 190}, "sodium_hydroxide_aq": {"mol": 0.2}}},
	{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [16, 21]}]})";

// sand under water: 30 g of quartz in grains that lie at once, 60 g of water over them
const char *const SAND = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 21, "air_mol": 1000}, "items": [
	{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [23, 23],
		"contents": {"water": {"g": 60}, "quartz": {"g": 30, "particles": 200000}}},
	{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [16, 21]}]})";

const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	for (const lab::ItemView &i : v.items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no item " << id);
	return v.items.front();
}

void say(lab::Lab &l, const char *command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

// the water left in the beaker, g, once all its liquid is poured off into the flask with a step `times` the clock's;
// `settled`: left to itself a quarter of an hour first, unstirred (its grains lying), else poured as it is stirred
double left_g(const char *bench, bool precipitate, int times, bool settled) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	if (precipitate) {
		if (!settled) {
			say(*l, R"({"do": "stir", "vessel": "beaker", "on": true})");
		}
		say(*l, R"({"do": "pour", "from": "base", "to": "beaker", "ml": 15})");
		say(*l, R"({"do": "wait", "seconds": 20})");
	}
	if (settled) {
		say(*l, R"({"do": "wait", "seconds": 900})");
	}
	l->set_step_ticks(static_cast<int64_t>(times) * lab::STEP_TICKS);
	say(*l, R"({"do": "pour", "from": "beaker", "to": "flask", "all": true})");
	return lab::grams(item(l->view(), "beaker"), "water");
}

} // namespace

TEST_CASE("a pour of all over a bed leaves what the bed keeps, the same at the 1x, 10x and 100x steps: a fine precipitate still held up, and sand (Stage 1468)") {
	// What a bed keeps (Stage 1167) was read of its grains that lie. A fine precipitate poured as it is stirred lies only
	// once its liquid is nearly gone, so the pour's end hung on the step: the yield experiment's beaker at the 10x step
	// went from 0.56 mL to 0.14 mL in one step, its grains still counted held up, and the next step took all of it, pores
	// and all; a shorter step found the grains lying with more left, and kept the pores full (0.161 mL). A script's pour
	// decants, so every grain stays: what the heap keeps is read of them all.
	// The limits, set before the first run: the water left is the same at the three steps within 0.001 g (the analytical
	// balance's reading), and within 2 % of what is left of the same bed poured off once it has settled
	for (const bool precipitate : { true, false }) {
		const char *const bench = precipitate ? PRECIPITATE : SAND;
		const double settled = left_g(bench, precipitate, 1, true);
		const double x1 = left_g(bench, precipitate, 1, false), x10 = left_g(bench, precipitate, 10, false), x100 = left_g(bench, precipitate, 100, false);
		MESSAGE(std::string(precipitate ? "copper hydroxide, stirred" : "sand") << ": water left " << x1 << " g at 1x, " << x10 << " at 10x, " << x100
				<< " at 100x; settled first, " << settled);
		CHECK(settled > 0.0);
		CHECK(std::fabs(x10 - x1) <= 0.001);
		CHECK(std::fabs(x100 - x1) <= 0.001);
		for (const double x : { x1, x10, x100 }) {
			CHECK(x == doctest::Approx(settled).epsilon(0.02));
		}
	}
}
