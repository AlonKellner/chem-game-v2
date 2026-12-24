// The step's length chosen by what is happening (Stage 117, GAME_SPEC §3): Lab::run's guided steps, cut at events,
// grown at rest, taken back to 1/60 s by a command, saved and loaded.
#include "chem/sim.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Lab> bench(const char *file = "data/benches/demo.json") {
	std::string why;
	auto made = lab::Lab::open(read(file), why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

int64_t ticks(double seconds) {
	return static_cast<int64_t>(seconds * lab::TICKS_PER_SECOND + 0.5);
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.run(ticks(seconds), why), why);
}

} // namespace

TEST_CASE("guided: a bench at rest runs an hour in a few hundred steps, its clock to the tick (Stage 117)") {
	auto l = bench();
	const int64_t before = l->step();
	run(*l, 3600.0);
	CHECK(l->ticks() == ticks(3600.0));
	const int64_t steps = l->step() - before;
	MESSAGE("an hour at rest: " << steps << " steps (at 1/60 s, 216000); the guide " << static_cast<double>(l->guide()) / lab::TICKS_PER_SECOND << " s");
	CHECK(steps < 2000);
	CHECK(l->guide() > lab::STEP_TICKS * 60);
}

TEST_CASE("guided: a timer's zero ends a step, so it is noticed at its own tick however long the guide's steps (Stage 117)") {
	auto l = bench();
	run(*l, 600.0); // the guide long
	REQUIRE(l->guide() > ticks(10.0));
	must(*l, R"({"do": "part", "kind": "timer", "at": [0, 0]})");
	must(*l, R"({"do": "set", "part": "timer1", "seconds": 2.5})");
	const int64_t set_at = l->ticks();
	run(*l, 60.0);
	bool seen = false;
	for (const lab::Notice &n : l->view().notices) {
		if (n.says == "timer1 reached zero") {
			seen = true;
			CHECK(n.ticks - set_at == ticks(2.5));
		}
	}
	CHECK(seen);
}

TEST_CASE("guided: a command that changes the lab takes the guide back to 1/60 s; one that changes nothing leaves it (Stage 117)") {
	auto l = bench();
	run(*l, 600.0);
	const int64_t grown = l->guide();
	REQUIRE(grown > lab::STEP_TICKS);
	std::string why;
	CHECK_FALSE(l->command(R"({"do": "heat", "burner": "nowhere", "vessel": "flask"})", why)); // refused: nothing changed
	CHECK(l->guide() == grown);
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "flask"})");
	CHECK(l->guide() == lab::STEP_TICKS);
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	const int64_t before = l->step();
	run(*l, 60.0);
	MESSAGE("a minute over the burner: " << l->step() - before << " steps");
	CHECK(l->step() - before > 60); // a flask warming: steps of about a second at most
}

TEST_CASE("guided: saved with its guide long and loaded, a lab runs on as the one never saved (D2) (Stage 117)") {
	auto l = bench();
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "flask"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 0.4})");
	run(*l, 90.0);
	REQUIRE(l->guide() != lab::STEP_TICKS);
	std::string why;
	auto copy = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(copy != nullptr, why);
	CHECK(copy->guide() == l->guide());
	CHECK(copy->digest() == l->digest());
	run(*l, 120.0);
	run(*copy, 120.0);
	CHECK(copy->step() == l->step());
	CHECK(copy->digest() == l->digest());
}

TEST_CASE("guided: a flask under a burette takes its titrant in a share of the steps, and reads as it does held to a fiftieth a step (Stage 161)") {
	// vinegar under 0.1 mol/L base: the flask's sodium grows from none. Nothing reads it: what runs in comes at the
	// rate the burette's level sets, and the flask's equilibria are its balance as each step ends.
	const std::string text = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "burette", "kind": "vessel", "glassware": "burette", "volume_ml": 50, "wall": "glass", "wall_g": 60, "at": [1, 0],
			"contents": {"water": {"g": 40}, "sodium_hydroxide_aq": {"mol": 0.004}}},
		{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [8, 8],
			"contents": {"water": {"g": 50}, "acetic_acid_aq": {"mol": 0.002}}}]})";
	struct Read {
		int64_t steps = 0;
		double ph = 0.0, us_cm = 0.0, ml = 0.0, celsius = 0.0;
	};
	const auto play = [&](double apart) {
		std::string why;
		auto l = lab::Lab::open(text, why);
		REQUIRE_MESSAGE(l != nullptr, why);
		l->set_guide_limits(chem::GUIDE_KELVIN, chem::GUIDE_HIDDEN_KELVIN, chem::GUIDE_SHARE, chem::GUIDE_HIDDEN_SHARE, -1.0, apart);
		must(*l, R"({"do": "attach", "item": "burette", "to": "flask"})");
		must(*l, R"({"do": "wait", "seconds": 30})"); // (at rest, the flask's own air and water settled)
		must(*l, R"({"do": "cap", "item": "burette", "to": 0.3})");
		const int64_t before = l->step();
		lab::Lab::RunOptions o;
		o.longest = lab::STEP_TICKS * 100; // (a clock at 100x: a frame's span of 1.67 s)
		REQUIRE_MESSAGE(l->run(ticks(40.0), why, o), why); // (to the tick: the last step as long as what is left)
		Read out;
		out.steps = l->step() - before;
		for (const lab::ItemView &v : l->view().items) {
			if (v.id == "flask") {
				REQUIRE(v.ph);
				REQUIRE(v.us_cm);
				out.ph = *v.ph;
				out.us_cm = *v.us_cm;
				out.ml = v.liquid_ml;
				out.celsius = v.celsius;
			}
		}
		CHECK_FALSE(l->failed());
		return out;
	};
	const Read held = play(chem::GUIDE_SHARE), now = play(-1.0);
	MESSAGE("forty seconds of a slow stream: " << now.steps << " steps (" << held.steps << " held to a fiftieth); the flask's pH " << now.ph << " (" << held.ph << "), " << now.us_cm << " uS/cm ("
											   << held.us_cm << "), " << now.ml << " mL (" << held.ml << "), " << now.celsius << " C (" << held.celsius << ")");
	CHECK(now.steps * 2 < held.steps);
	// each within its instrument's resolution: the pH meter's 0.01, the conductivity meter's 0.5 %, a tenth of a mL, 0.1 K
	CHECK(std::fabs(now.ph - held.ph) < 0.01);
	CHECK(std::fabs(now.us_cm / held.us_cm - 1.0) < 0.005);
	CHECK(std::fabs(now.ml - held.ml) < 0.1);
	CHECK(std::fabs(now.celsius - held.celsius) < 0.1);
}

namespace {

// what an instrument would read of a vessel, and the steps a play took
struct Played {
	int64_t steps = 0;
	std::string digest;
	double ph = 0.0, ml = 0.0, celsius = 0.0, grams = 0.0;
};

// `bench` set up by `setup`, then `seconds` run at a clock of 100x (a frame's span of 1.67 s), a gas held to its
// share of its cell's gas (1) or of itself (0): what `item` reads at the end, `species` its grams
// (Stage 175) `rate`: the share of itself a rated reaction's driver may change by a step (0: none measured, a cell with
// a rate keeps the amount's share, as until then; below 0: as built); `scale`: every limit times it; `cap`: the
// longest step, in steps of 1/60 s (100: a clock at 100x)
// (Stage 178) `pinned`: how far a cell the heat solve foretells may be warmed of its driving difference a step (0: no
// share is foretold and no rated reaction asked again after the heat, as until then; below 0: as built)
// (Stage 195) `gas`: the share a gas may change by a step (GUIDE_SHARE: as until then; below 0: as built)
Played played(const std::string &bench_json, const std::vector<std::string> &setup, double seconds, int gas_of_whole, const std::string &item, const std::string &species = "", double rate = -1.0,
		double scale = 1.0, double cap = 100.0, double pinned = -1.0, double gas = -1.0) {
	std::string why;
	auto l = lab::Lab::open(bench_json, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_guide_limits(chem::GUIDE_KELVIN * scale, chem::GUIDE_HIDDEN_KELVIN * scale, chem::GUIDE_SHARE * scale, chem::GUIDE_HIDDEN_SHARE * scale, chem::GUIDE_HIDDEN_JOULES * scale,
			chem::GUIDE_APART * scale, gas_of_whole, (rate < 0.0 ? chem::GUIDE_RATE : rate) * scale, chem::GUIDE_MEASURED * scale, (pinned < 0.0 ? chem::GUIDE_PINNED : pinned) * scale,
			gas < 0.0 ? -1.0 : gas * scale);
	for (const std::string &c : setup) {
		must(*l, c);
	}
	const int64_t before = l->step();
	lab::Lab::RunOptions o;
	o.longest = std::max<int64_t>(1, static_cast<int64_t>(static_cast<double>(lab::STEP_TICKS) * cap));
	REQUIRE_MESSAGE(l->run(ticks(seconds), why, o), why);
	Played out;
	out.steps = l->step() - before;
	out.digest = l->digest();
	for (const lab::ItemView &v : l->view().items) {
		if (v.id == item) {
			out.ph = v.ph ? *v.ph : 0.0;
			out.ml = v.liquid_ml;
			out.celsius = v.celsius;
			for (const lab::SubstanceView &c : v.contents) {
				if (c.species == species && !c.wall) { // (Stage 441: not its walls' dew)
					out.grams = c.g;
				}
			}
		}
	}
	CHECK_FALSE(l->failed());
	return out;
}

} // namespace

TEST_CASE("guided: the air a draining burette takes in holds no step: it drains in a share of the steps, and it and the flask under it read as they do held to a fiftieth of that air a step (Stage 166)") {
	// a burette nearly full: its own gas is a few millilitres of air, and grows by more than a fiftieth of itself at
	// every step it drains. Nothing reads that air: it is made up to the burette's free volume as each step ends.
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "burette", "kind": "vessel", "glassware": "burette", "volume_ml": 50, "wall": "glass", "wall_g": 60, "at": [1, 0],
			"contents": {"water": {"g": 48}}},
		{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [8, 8],
			"contents": {"water": {"g": 50}}}]})";
	const std::vector<std::string> setup = { R"({"do": "attach", "item": "burette", "to": "flask"})", R"({"do": "wait", "seconds": 30})", R"({"do": "cap", "item": "burette", "to": 1.0})" };
	const Played held_b = played(bench_json, setup, 30.0, 0, "burette"), now_b = played(bench_json, setup, 30.0, 1, "burette");
	const Played held_f = played(bench_json, setup, 30.0, 0, "flask"), now_f = played(bench_json, setup, 30.0, 1, "flask");
	MESSAGE("thirty seconds of an open tap: " << now_b.steps << " steps (" << held_b.steps << " with each gas held to a fiftieth of itself); the burette " << now_b.ml << " mL (" << held_b.ml
											  << "), the flask " << now_f.ml << " mL (" << held_f.ml << "), " << now_f.celsius << " C (" << held_f.celsius << ")");
	CHECK(now_b.steps * 3 < held_b.steps * 2);
	// each within its instrument's resolution: a burette's 0.05 mL, a tenth of a mL, 0.1 K
	CHECK(std::fabs(now_b.ml - held_b.ml) < 0.05);
	CHECK(std::fabs(now_f.ml - held_f.ml) < 0.1);
	CHECK(std::fabs(now_f.celsius - held_f.celsius) < 0.1);
}

TEST_CASE("guided: water left open takes the room's carbon dioxide as it did: what changes a gas's fraction is held as before, and the water reads the same (Stage 166)") {
	// the beaker's own air loses its carbon dioxide to the water as its mouth brings more: the fraction the mouth's
	// exchange reads changes, and the share of itself still holds the step
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [8, 8],
			"contents": {"water": {"g": 40}}}]})";
	const Played held = played(bench_json, {}, 600.0, 0, "beaker", "water"), now = played(bench_json, {}, 600.0, 1, "beaker", "water");
	MESSAGE("ten minutes open to the room: " << now.steps << " steps (" << held.steps << " with each gas held to a fiftieth of itself); pH " << now.ph << " (" << held.ph << "), water " << now.grams << " g ("
											 << held.grams << "), " << now.celsius << " C (" << held.celsius << ")");
	CHECK(now.steps * 10 > held.steps * 8); // (no fewer steps to speak of: the gas that held them holds them)
	CHECK(std::fabs(now.ph - held.ph) < 0.01); // the pH meter's resolution
	CHECK(std::fabs(now.grams - held.grams) < 0.001); // a balance's milligram
	CHECK(std::fabs(now.celsius - held.celsius) < 0.1);
}

TEST_CASE("guided: where a rated reaction makes a gas and no rate is measured, that gas is held to its own share as before: magnesium in acid takes the same steps to the same lab (Stage 166)") {
	// Mg + 2 H+ -> Mg2+ + H2: the reaction's affinity reads the tube's hydrogen, so the tube's gas keeps the share of
	// itself while the reaction runs. (Stage 175: where its driver is not measured, `rate` 0; measured, the driver is
	// what reads the hydrogen: the next case)
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "tube", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [8, 8],
			"contents": {"water": {"g": 5}, "hydrochloric_acid_aq": {"mol": 0.005}, "magnesium": {"g": 0.05, "particles": 60}}}]})";
	const Played held = played(bench_json, {}, 5.0, 0, "tube", "magnesium", 0.0), now = played(bench_json, {}, 5.0, 1, "tube", "magnesium", 0.0);
	MESSAGE("five seconds of fizzing: " << now.steps << " steps (" << held.steps << "), magnesium left " << now.grams << " g (" << held.grams << ")");
	CHECK(now.grams < 0.05);
	CHECK(now.steps == held.steps);
	CHECK(now.digest == held.digest);
}

TEST_CASE("guided: a rated reaction's step is held by its driver, not by each amount about it: copper oxide in stirred acid takes a quarter of the steps and reads the same (Stage 175)") {
	// CuO + 2 H+ -> Cu2+ + H2O, stirred: the oxide's cube root is integrated over the step and its flux hardly moves
	// (the acid is in excess, far from saturated). Held to a fiftieth of its copper ion a step, growing from none, ten
	// seconds took over a hundred steps.
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [8, 8],
			"contents": {"water": {"g": 48.1}, "sulfuric_acid_aq": {"mol": 0.05}, "copper_oxide": {"g": 1.0, "particles": 700000}}}]})";
	const std::vector<std::string> setup = { R"({"do": "stir", "vessel": "beaker", "on": true})", R"({"do": "wait", "seconds": 5})" };
	const Played held = played(bench_json, setup, 10.0, -1, "beaker", "copper_oxide", 0.0), now = played(bench_json, setup, 10.0, -1, "beaker", "copper_oxide"),
				 fine = played(bench_json, setup, 10.0, -1, "beaker", "copper_oxide", -1.0, 0.1, 0.5);
	MESSAGE("ten seconds of the oxide dissolving: " << now.steps << " steps (" << held.steps << " with no rate measured, " << fine.steps << " at short steps); the oxide left " << now.grams << " g ("
													<< held.grams << ", " << fine.grams << "), " << now.celsius << " C (" << held.celsius << ", " << fine.celsius << ")");
	CHECK(now.steps * 4 < held.steps);
	// a balance's milligram, a tenth of a degree: of the run held as it was, and of short steps
	CHECK(std::fabs(now.grams - held.grams) < 0.001);
	CHECK(std::fabs(now.grams - fine.grams) < 0.001);
	CHECK(std::fabs(now.celsius - fine.celsius) < 0.1);
}

TEST_CASE("guided: a rate read at both ends of its step: the blue salt dissolving, stirred, cooling as it goes, reads at long steps as at short ones (Stage 175)") {
	// CuSO4.5H2O into water, stirred: its flux falls as the solution fills and cools (it takes heat). Read as the step
	// began alone, ten seconds at a clock of 100x left 0.02 g less of the salt than short steps do (two of a balance's
	// 0.01 g); with the mean of the two readings, under a tenth of that.
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "cool", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [8, 8], "contents": {"water": {"g": 50}}},
		{"id": "hydrate", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [16, 9],
			"contents": {"copper_sulfate_pentahydrate": {"g": 12.5, "particles": 2000000}}}]})";
	const std::vector<std::string> setup = { R"({"do": "tip", "species": "copper_sulfate_pentahydrate", "from": "hydrate", "to": "cool", "all": true})", R"({"do": "stir", "vessel": "cool", "on": true})" };
	const Played now = played(bench_json, setup, 10.0, -1, "cool", "copper_sulfate_pentahydrate"), fine = played(bench_json, setup, 10.0, -1, "cool", "copper_sulfate_pentahydrate", -1.0, 0.1, 0.5),
				 held = played(bench_json, setup, 10.0, -1, "cool", "copper_sulfate_pentahydrate", 0.0);
	MESSAGE("ten seconds of the blue salt dissolving: " << now.steps << " steps (" << held.steps << " with no rate measured, " << fine.steps << " at short steps); the salt left " << now.grams << " g ("
														<< held.grams << ", " << fine.grams << "), " << now.celsius << " C (" << held.celsius << ", " << fine.celsius << ")");
	CHECK(now.steps < held.steps);
	CHECK(std::fabs(now.grams - fine.grams) < 0.005); // half of a balance's 0.01 g
	CHECK(std::fabs(now.celsius - fine.celsius) < 0.1);
}

TEST_CASE("guided: a boil's heat is foretold: water boiling over a burner takes a share of the steps and boils off as at short steps (Stage 178)") {
	// the flask at its boil keeps its temperature as the flame's heat comes: the heat solve took it to warm, and the
	// guide held the step to a hundredth of the flask's time against its links for it
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [8, 8], "celsius": 95, "contents": {"water": {"g": 60}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";
	const std::vector<std::string> setup = { R"({"do": "heat", "burner": "burner", "vessel": "flask"})", R"({"do": "valve", "burner": "burner", "to": 1.0})", R"({"do": "wait", "seconds": 120})" };
	const Played now = played(bench_json, setup, 20.0, -1, "flask", "water"), held = played(bench_json, setup, 20.0, -1, "flask", "water", -1.0, 1.0, 100.0, 0.0),
				 fine = played(bench_json, setup, 20.0, -1, "flask", "water", -1.0, 0.1, 0.5);
	MESSAGE("twenty seconds of a boil: " << now.steps << " steps (" << held.steps << " with nothing foretold, " << fine.steps << " at short steps); water left " << now.grams << " g (" << held.grams << ", "
										 << fine.grams << "), " << now.celsius << " C (" << held.celsius << ", " << fine.celsius << ")");
	CHECK(fine.celsius > 99.0); // (it boils)
	CHECK(fine.grams < 59.5); // (and has boiled some off)
	CHECK(now.steps * 3 < held.steps * 2);
	CHECK(std::fabs(now.grams - fine.grams) < 0.01); // a balance's 0.01 g
	CHECK(std::fabs(now.celsius - fine.celsius) < 0.1);
}

TEST_CASE("guided: ice melts in the step its heat comes in: an ice bath in a warm room reads at long steps as at short ones (Stage 178)") {
	// the bath stands at its melting point as each step begins: its melting had nothing to do until the step's heat
	// was in, took it a step on, and what the bath held of water stood a step's melting behind
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "bath", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "celsius": 0, "at": [8, 8],
			"contents": {"ice": {"g": 110, "particles": 2000}, "water": {"g": 15}}}]})";
	const std::vector<std::string> setup = { R"({"do": "wait", "seconds": 120})" };
	const Played now = played(bench_json, setup, 60.0, -1, "bath", "water"), held = played(bench_json, setup, 60.0, -1, "bath", "water", -1.0, 1.0, 100.0, 0.0),
				 fine = played(bench_json, setup, 60.0, -1, "bath", "water", -1.0, 0.1, 0.5);
	MESSAGE("a minute of an ice bath in the room: " << now.steps << " steps (" << held.steps << " as until now, " << fine.steps << " at short steps); its water " << now.grams << " g (" << held.grams << ", "
													<< fine.grams << "), " << now.celsius << " C (" << held.celsius << ", " << fine.celsius << ")");
	CHECK(fine.grams > 15.0); // (it melts)
	CHECK(std::fabs(now.grams - fine.grams) < 0.01); // a balance's 0.01 g
	CHECK(std::fabs(now.grams - fine.grams) <= std::fabs(held.grams - fine.grams)); // (and no farther than it stood)
	CHECK(std::fabs(now.celsius - fine.celsius) < 0.1);
}

TEST_CASE("guided: a gas that leaves by its mouth holds a step to a share of it of 0.06: malachite fizzing in an open flask takes fewer steps and reads as at short steps (Stage 195)") {
	// Cu2CO3(OH)2 + 2 H2SO4 -> 2 CuSO4 + CO2 + 3 H2O: the flask's air takes the carbon dioxide and its mouth carries
	// it off. The mouth's exchange reads the gas's fraction exactly over the step; held to a fiftieth of it, its
	// steps were held by the gas the reaction made
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100, "at": [8, 8],
			"contents": {"water": {"g": 48.1}, "sulfuric_acid_aq": {"mol": 0.05}}},
		{"id": "jar", "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40, "at": [18, 9],
			"contents": {"malachite": {"g": 2, "particles": 1000000}}}]})";
	const std::vector<std::string> setup = { R"({"do": "tip", "species": "malachite", "from": "jar", "to": "flask", "all": true})", R"({"do": "wait", "seconds": 5})" };
	const Played now = played(bench_json, setup, 20.0, -1, "flask", "malachite"), held = played(bench_json, setup, 20.0, -1, "flask", "malachite", -1.0, 1.0, 100.0, -1.0, chem::GUIDE_SHARE),
				 fine = played(bench_json, setup, 20.0, -1, "flask", "malachite", -1.0, 0.1, 0.5);
	MESSAGE("twenty seconds of fizzing: " << now.steps << " steps (" << held.steps << " held to a fiftieth of a gas, " << fine.steps << " at short steps); malachite left " << now.grams << " g (" << held.grams
										  << ", " << fine.grams << "), " << now.celsius << " C (" << held.celsius << ", " << fine.celsius << ")");
	CHECK(chem::GUIDE_GAS == doctest::Approx(3.0 * chem::GUIDE_SHARE));
	CHECK(now.steps < held.steps);
	CHECK(std::fabs(now.grams - fine.grams) < 0.005); // half of a balance's 0.01 g
	CHECK(std::fabs(now.celsius - fine.celsius) < 0.1);
}

TEST_CASE("guided: steam over its own water keeps a fiftieth of itself a step: a cuvette warming in its holder reads the same whatever share other gases are given (Stage 195)") {
	// the water's evaporation carries the heat its temperature reads, at the pace the cuvette's mouth carries the steam
	// off: with the steam held to 0.06 of itself, the rates experiment's cuvette warming to 25 C read 0.03 K further
	// from short steps (a third of a thermometer's 0.1 K) in a quarter fewer steps
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "spec", "kind": "spectrophotometer", "nm": 750, "at": [4, 12]},
		{"id": "a25", "kind": "vessel", "glassware": "cuvette", "volume_ml": 5, "wall": "glass", "wall_g": 4, "at": [16, 9],
			"contents": {"water": {"g": 3.5}, "sulfuric_acid_aq": {"mol": 0.0035}}}]})";
	const std::vector<std::string> setup = { R"({"do": "holder", "spectrophotometer": "spec", "celsius": 25})", R"({"do": "insert", "spectrophotometer": "spec", "cuvette": "a25", "onto": true})" };
	const Played now = played(bench_json, setup, 10.0, -1, "a25", "water"), loose = played(bench_json, setup, 10.0, -1, "a25", "water", -1.0, 1.0, 100.0, -1.0, 1.0),
				 held = played(bench_json, setup, 10.0, -1, "a25", "water", -1.0, 1.0, 100.0, -1.0, chem::GUIDE_SHARE);
	MESSAGE("ten seconds warming in the holder: " << now.steps << " steps (" << loose.steps << " with every gas but steam free, " << held.steps << " held to a fiftieth); " << now.celsius << " C ("
												  << loose.celsius << ", " << held.celsius << "), water " << now.grams << " g (" << loose.grams << ", " << held.grams << ")");
	CHECK(std::fabs(now.celsius - held.celsius) < 0.01);
	CHECK(std::fabs(loose.celsius - held.celsius) < 0.01);
	CHECK(loose.steps * 10 > held.steps * 9); // (steam holds them, whatever the other gases' share)
}

TEST_CASE("guided: a jar a pump draws on keeps a fiftieth of its gas a step: an empty bell jar pumped down goes as it did (Stage 195)") {
	// the pump sweeps at the jar's pressure as the step began: its gas is held as before Stage 195, and so the run is
	// the same lab
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "jar", "kind": "vessel", "volume_ml": 3000, "wall": "glass", "glassware": "bell_jar", "wall_g": 900, "at": [8, 7]}]})";
	const std::vector<std::string> setup = { R"({"do": "cap", "item": "jar", "to": 0})", R"({"do": "pump", "item": "jar", "on": true})" };
	const Played now = played(bench_json, setup, 20.0, -1, "jar"), held = played(bench_json, setup, 20.0, -1, "jar", "", -1.0, 1.0, 100.0, -1.0, chem::GUIDE_SHARE);
	MESSAGE("twenty seconds pumped: " << now.steps << " steps (" << held.steps << " held to a fiftieth)");
	CHECK(now.steps == held.steps);
	CHECK(now.digest == held.digest);
}

TEST_CASE("guided: a cell's rated reactions go together over a step: salt on an ice bath melts it at long steps as at short ones (Stage 213)") {
	// NaCl dissolving into the meltwater and the ice melting into the brine, each read as the cell stood when the step
	// began. Read one after the other, the melting took its rate from a brine the salt had already made a whole step
	// saltier and led short steps' by half a step's dissolving: an error in proportion to the step
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "bath", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "celsius": 0, "at": [8, 8],
			"contents": {"ice": {"g": 110, "particles": 2000}, "water": {"g": 15}}},
		{"id": "salt", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [18, 9],
			"contents": {"sodium_chloride": {"g": 40, "particles": 1000000}}}]})";
	const std::vector<std::string> setup = { R"({"do": "tip", "species": "sodium_chloride", "from": "salt", "to": "bath", "all": true})" };
	const Played now = played(bench_json, setup, 10.0, -1, "bath", "water"), loose = played(bench_json, setup, 10.0, -1, "bath", "water", -1.0, 3.0),
				 fine = played(bench_json, setup, 10.0, -1, "bath", "water", -1.0, 0.1, 0.5);
	MESSAGE("ten seconds of salt on ice: " << now.steps << " steps (" << loose.steps << " with every limit three times, " << fine.steps << " at short steps); its water " << now.grams << " g (" << loose.grams
										   << ", " << fine.grams << "), " << now.celsius << " C (" << loose.celsius << ", " << fine.celsius << ")");
	CHECK(fine.grams > 20.0); // (the salt melts it)
	CHECK(std::fabs(now.grams - fine.grams) < 0.002); // a fifth of a balance's 0.01 g
	CHECK(std::fabs(loose.grams - fine.grams) < 0.005);
	CHECK(std::fabs(now.celsius - fine.celsius) < 0.05);
}

TEST_CASE("guided: a stirrer spinning up stirs a step by its mean over the step: ice melting in a stirred cup reads at long steps as at short ones (Stage 213)") {
	// the swirl grows toward what the stirrer holds it at over a second and a half: a step took its end's for the whole
	// of it, and the cubes melted at a long step's end pace from its start (heat to a sphere's surface goes as the
	// stirring's power to a quarter: a quarter faster over a first long step)
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "cup", "kind": "vessel", "glassware": "foam_cup", "volume_ml": 237, "wall": "polystyrene_foam", "wall_g": 2.6, "loss": 0.12, "celsius": 40, "at": [8, 8],
			"contents": {"water": {"g": 100}}},
		{"id": "cubes", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "celsius": 0, "at": [18, 9], "contents": {"ice": {"g": 20, "particles": 2}}}]})";
	const std::vector<std::string> setup = { R"({"do": "tip", "species": "ice", "from": "cubes", "to": "cup", "all": true})", R"({"do": "stir", "vessel": "cup", "on": true})" };
	const Played now = played(bench_json, setup, 10.0, -1, "cup", "water"), loose = played(bench_json, setup, 10.0, -1, "cup", "water", -1.0, 3.0),
				 fine = played(bench_json, setup, 10.0, -1, "cup", "water", -1.0, 0.1, 0.5);
	MESSAGE("ten seconds of a stirred cup: " << now.steps << " steps (" << loose.steps << " with every limit three times, " << fine.steps << " at short steps); its water " << now.grams << " g ("
											 << loose.grams << ", " << fine.grams << "), " << now.celsius << " C (" << loose.celsius << ", " << fine.celsius << ")");
	CHECK(fine.grams > 110.0); // (it melts)
	CHECK(std::fabs(now.grams - fine.grams) < 0.002);
	CHECK(std::fabs(loose.grams - fine.grams) < 0.005);
	CHECK(std::fabs(now.celsius - fine.celsius) < 0.05);
}

TEST_CASE("guided: a liquid's trace is held by its cell's measure: the room's dew on ice cubes, freezing as it forms, holds no step, and the cubes read as at short steps (Stage 256)") {
	// ice at its melting point in the room's damp air: the air's water condenses on it as a film of water and freezes
	// as it forms (a crystal is there: no nucleus is waited for). Its freezing asked more than the film held, step
	// after step, and held the bench to 1/240 s for as long as the cubes stood (the heating curve's 2,400 steps a
	// sample); the film, a thousandth of a milligram to a tenth, is no reading's
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "cubes", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "celsius": 0, "at": [18, 9], "contents": {"ice": {"g": 20, "particles": 2}}}]})";
	const Played now = played(bench_json, {}, 30.0, -1, "cubes", "ice"), fine = played(bench_json, {}, 30.0, -1, "cubes", "ice", -1.0, 0.1, 0.5);
	MESSAGE("thirty seconds of ice in the room: " << now.steps << " steps (" << fine.steps << " at short steps); its ice " << now.grams << " g (" << fine.grams << "), " << now.celsius << " C ("
												  << fine.celsius << ")");
	CHECK(now.steps < 300); // (at 1/240 s: 7,200)
	CHECK(std::fabs(now.grams - fine.grams) < 0.002); // a fifth of a balance's 0.01 g
	CHECK(std::fabs(now.celsius - fine.celsius) < 0.05);
}

TEST_CASE("guided: a gas's trace is held by its cell's gas: a dish cooling in a room an open beaker of ethanol scents takes less than half the steps, and reads as at short steps (Stage 342)") {
	// alum's dish cooling (its part 3): the room's ethanol, two parts per million, came in by the dish's mouth and went
	// out by it, a third of itself a step, and held the guide to its floor; no reading resolves it. A gas's trace is
	// held as GUIDE_GAS_TRACE of its cell's gas, as a liquid's is by its matter (Stage 256). (A small room: its ethanol
	// rises within the two minutes; until then 185 steps)
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 10}, "items": [
		{"id": "spirit", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "celsius": 20, "at": [4, 9], "contents": {"ethanol": {"g": 16}}},
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "celsius": 80, "at": [18, 9], "contents": {"water": {"g": 20}}}]})";
	const Played now = played(bench_json, {}, 120.0, -1, "dish", "water"), fine = played(bench_json, {}, 120.0, -1, "dish", "water", -1.0, 0.1, 0.5);
	MESSAGE("two minutes of the dish cooling: " << now.steps << " steps (" << fine.steps << " at short steps); " << now.celsius << " C (" << fine.celsius << "), its water " << now.grams << " g (" << fine.grams << ")");
	CHECK(now.steps < 120);
	CHECK(std::fabs(now.celsius - fine.celsius) < 0.05);
	CHECK(std::fabs(now.grams - fine.grams) < 0.002);
}

TEST_CASE("guided: a cell the heat solve foretells holds no step it could not meet at the least: water boiling under a bell jar pumped down takes fewer steps, and reads as at short steps (Stage 471)") {
	// the jar's few millimoles of gas, 0.23 J/K, take the steam's condensing on the jar's wall, 31 W: the pinned note
	// (Stage 178) grows with the step, and at 1/240 s it stood at 1.3. No step the lab allows met it, and it held the
	// guide at its least for fifteen seconds; it now holds nothing where it would pass 1 at the least
	const std::string bench_json = read("data/benches/bell_jar.json");
	const std::vector<std::string> setup = { R"({"do": "stand", "item": "beaker", "in": "jar"})", R"({"do": "cap", "item": "jar", "to": 0})", R"({"do": "pump", "item": "jar", "on": true})" };
	const Played now = played(bench_json, setup, 40.0, -1, "beaker", "water"), fine = played(bench_json, setup, 40.0, -1, "beaker", "water", -1.0, 0.1, 0.5);
	MESSAGE("forty seconds pumped down: " << now.steps << " steps (" << fine.steps << " at short steps); the beaker " << now.celsius << " C (" << fine.celsius << "), its water " << now.grams << " g (" << fine.grams << ")");
	CHECK(fine.celsius < 39.0); // (it boils, and cools)
	CHECK(now.steps < 3600); // (4,707 until then: 28.072 C, 29.4067 g)
	CHECK(std::fabs(now.celsius - fine.celsius) < 0.1);
	CHECK(std::fabs(now.grams - fine.grams) < 0.01); // a balance's 0.01 g
}

TEST_CASE("guided: a solid a rated reaction makes from nothing is weighed against a trace of its cell: alum heated in a crucible gives up its water in fewer steps, and reads as at short steps (Stage 479)") {
	// KAl(SO4)2.12H2O -> KAl(SO4)2.3H2O + 9 H2O, first order in the alum: as the crucible warms, its rate grows by a
	// share of itself a step, and its trihydrate, made from nothing, by the same share: the step's extent was in full
	// a share of a species, and the driver's change held the step at every warming until the trihydrate came to a
	// hundredth of the crucible's matter. Nothing grows on the trihydrate's grains (no surface law): a trace of the cell
	// is its measure, as a liquid's is (Stage 256)
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "dish", "kind": "vessel", "glassware": "crucible", "volume_ml": 30, "wall": "porcelain", "wall_g": 22, "at": [8, 8], "contents": {"potassium_alum": {"g": 1.0}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";
	const std::vector<std::string> setup = { R"({"do": "heat", "burner": "burner", "vessel": "dish"})", R"({"do": "valve", "burner": "burner", "to": 1.0})" };
	const Played now = played(bench_json, setup, 60.0, -1, "dish", "alum_trihydrate"), fine = played(bench_json, setup, 60.0, -1, "dish", "alum_trihydrate", -1.0, 0.1, 0.5);
	MESSAGE("a minute over the burner: " << now.steps << " steps (" << fine.steps << " at short steps); the crucible " << now.celsius << " C (" << fine.celsius << "), its trihydrate " << now.grams << " g (" << fine.grams << ")");
	CHECK(fine.grams > 0.1); // (it gives up its water)
	// (789 until then: 162.33 C, 0.43189 g.) (Stage 589) its alum's grains conduct now (a solid's with none measured, its
	// class's middle): in the minute it gives up all its water and comes to 384 C, where it stood at 138 C in 469 steps;
	// its latent heat's 584 steps among its 1338, against 9200 at short steps
	CHECK(now.steps < 1500);
	CHECK(std::fabs(now.celsius - fine.celsius) < 0.5);
	CHECK(std::fabs(now.grams - fine.grams) < 0.005); // half of a balance's 0.01 g
}

TEST_CASE("guided: a gas burned as a mouth brings it holds the step by how nearly it fills its cell: the room's scent of ethanol burning in a hot crucible takes few steps, and the crucible cools as at short steps (Stage 515)") {
	// alum's dish after its flame is out: the room's ethanol, some ten parts per million, comes in by its mouth and burns
	// on the hot dish, none of it left at a step's end and a step's worth at the next one's, held to a fiftieth of itself:
	// 465 steps of ten seconds. The two are solved over the step (Stage 507), which is right until the step brings more
	// than fills the cell to the room's fraction, the most an exchange may (E1): past that what burns is short
	const std::string bench_json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 0.5}, "items": [
		{"id": "spirit", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "celsius": 20, "at": [4, 9], "contents": {"ethanol": {"g": 16}}},
		{"id": "dish", "kind": "vessel", "glassware": "crucible", "volume_ml": 30, "wall": "porcelain", "wall_g": 22, "celsius": 600, "at": [18, 9], "contents": {"magnesium_oxide": {"g": 0.5}}}]})";
	const Played now = played(bench_json, {}, 60.0, -1, "dish", "magnesium_oxide"), fine = played(bench_json, {}, 60.0, -1, "dish", "magnesium_oxide", -1.0, 0.1, 0.5);
	MESSAGE("a minute of the crucible cooling: " << now.steps << " steps (" << fine.steps << " at short steps); " << now.celsius << " C (" << fine.celsius << ")");
	CHECK(fine.celsius > 300.0);
	CHECK(now.steps < 500); // (1,251 until then: 386.33 C)
	CHECK(std::fabs(now.celsius - fine.celsius) < 0.2);
}

TEST_CASE("guided: the last of a crystal dissolving is measured by its cell: it holds few steps, and dissolves as at short steps, a speck in a wet powder and a pinch in a beaker (Stage 1205)") {
	// `separate`'s powder, poured off: 0.15 mL of its solution in it (2 g in 40 mL; in pure water the first copper it gives
	// is followed as it grows from nothing, a dissolved species' own share) and 0.08 mg of blue crystals, 89 steps of ten seconds until
	// then: a share of themselves a step, and their rate, ever faster as they shrink, followed by the same share. And
	// 0.05 g of them in 40 mL, about the most the rule takes for a trace there
	const auto dish = [](const char *water, const char *crystals) {
		return std::string(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "celsius": 20, "at": [8, 8],
			"contents": {"water": {"g": )") + water + R"(}, "copper_oxide": {"g": 0.95, "particles": 700000})" + crystals + "}}]}";
	};
	const std::string speck = dish("0.15", R"(, "copper_sulfate_aq": {"mol": 0.00003}, "copper_sulfate_pentahydrate": {"g": 0.00008, "particles": 2000})"), pinch = dish("40", R"(, "copper_sulfate_pentahydrate": {"g": 0.05, "particles": 2000})"), none = dish("0.15", R"(, "copper_sulfate_aq": {"mol": 0.00003})");
	const auto left = [](const std::string &bench_json, double s, bool fine) {
		return fine ? played(bench_json, {}, s, -1, "dish", "copper_sulfate_pentahydrate", -1.0, 0.1, 0.5) : played(bench_json, {}, s, -1, "dish", "copper_sulfate_pentahydrate");
	};
	// when it is gone, to a twentieth of a second (each time played from the start, its steps as long as the guide lets them)
	const auto gone = [&](bool fine) {
		for (int k = 1; k <= 200; ++k) {
			if (!(left(speck, 0.05 * k, fine).grams > 0.0)) {
				return 0.05 * k;
			}
		}
		return 1e9;
	};
	const double now = gone(false), truth = gone(true);
	const Played ten = left(speck, 10.0, false), ten_fine = left(speck, 10.0, true), bare = left(none, 10.0, false);
	MESSAGE("the speck is gone at " << now << " s (" << truth << " at short steps); its ten seconds " << ten.steps << " steps (" << ten_fine.steps << "), " << bare.steps << " without it");
	REQUIRE(truth < 10.0);
	CHECK(std::fabs(now - truth) < 5.0 / 3.0); // one step of the 100x speed's (docs/TDD_1205_THE_LAST_OF_A_CRYSTAL.md, 3)
	CHECK(ten.steps - bare.steps < 45); // half of the 89 a speck alone held (the powder's water, taking up the room's gas, has its own)
	double most = 0.0;
	for (const double s : { 1.0, 3.0, 10.0, 30.0, 60.0, 120.0 }) {
		const Played a = left(pinch, s, false), b = left(pinch, s, true);
		MESSAGE("the pinch at " << s << " s: " << a.grams << " g (" << b.grams << "), " << a.steps << " steps (" << b.steps << ")");
		most = std::max(most, std::fabs(a.grams - b.grams));
	}
	CHECK(most < 0.002); // a fifth of a balance's 0.01 g
}
