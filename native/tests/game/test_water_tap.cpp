// A water tap (Stage 1164, GAME_SPEC §13 water tap; docs/TDD_1164_WATER_TAP.md): water from the main, counted.
#include <doctest/doctest.h>

#include "lab/conditions.hpp"
#include "lab/lab.hpp"

#include "chem/species.hpp"

#include <memory>
#include <string>

namespace {

// a tap at column 5 (its foot 3 squares, its spout 3 past it, at column 11), a dish of salt under it, another away
std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "tap", "kind": "water_tap", "at": [5, 18]},
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 22], "contents": {"sodium_chloride": {"g": 5, "particles": 5000}}},
		{"id": "waste", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [25, 22]}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
	REQUIRE_FALSE(l.failed());
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

} // namespace

TEST_CASE("water tap: open over a vessel it fills it at its flow, shut it stops, and the main has lost what the vessel holds (Stage 1164)") {
	auto l = bench();
	CHECK(item(*l, "tap").runs_into == "dish");
	must(*l, R"({"do": "wait", "seconds": 2})");
	CHECK(item(*l, "dish").liquid_ml == doctest::Approx(0.0));
	const double main_was = item(*l, "tap").liquid_ml;
	must(*l, R"({"do": "cap", "item": "tap", "to": 0.5})"); // 50 mL a second
	CHECK(lab::measure(l->view(), lab::Quantity{ "tap", "tap", "g" }).value_or(-1.0) == doctest::Approx(50.0)); // %, as a burette's
	must(*l, R"({"do": "wait", "seconds": 2})");
	must(*l, R"({"do": "cap", "item": "tap", "to": 0})");
	must(*l, R"({"do": "wait", "seconds": 2})");
	const double got = item(*l, "dish").liquid_ml;
	CHECK(got > 95.0);
	CHECK(got < 106.0); // (the salt dissolving in it a mL or two)
	CHECK(main_was - item(*l, "tap").liquid_ml == doctest::Approx(100.0).epsilon(0.01));
	must(*l, R"({"do": "wait", "seconds": 5})");
	CHECK(item(*l, "dish").liquid_ml == doctest::Approx(got).epsilon(0.01));
}

TEST_CASE("water tap: with nothing under it its water is on the floor, and a vessel moved under it takes it from then on (Stage 1164)") {
	auto l = bench();
	must(*l, R"({"do": "place", "item": "dish", "at": [40, 22]})");
	CHECK(item(*l, "tap").runs_into.empty());
	must(*l, R"({"do": "cap", "item": "tap", "to": 0.2})");
	must(*l, R"({"do": "wait", "seconds": 2})");
	CHECK(item(*l, "dish").liquid_ml == doctest::Approx(0.0));
	must(*l, R"({"do": "place", "item": "dish", "at": [10, 22]})");
	CHECK(item(*l, "tap").runs_into == "dish");
	must(*l, R"({"do": "wait", "seconds": 2})");
	CHECK(item(*l, "dish").liquid_ml > 30.0);
}

TEST_CASE("water tap: saved with it open, the lab loaded goes on as the one not saved (Stage 1164)") {
	auto l = bench();
	must(*l, R"({"do": "cap", "item": "tap", "to": 0.3})");
	must(*l, R"({"do": "wait", "seconds": 1})");
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	must(*l, R"({"do": "wait", "seconds": 2})");
	must(*again, R"({"do": "wait", "seconds": 2})");
	CHECK(item(*again, "dish").liquid_ml > 60.0);
	CHECK(again->digest() == l->digest());
}

TEST_CASE("water tap: left open over a dish it overflows onto the floor, and fillings poured away leave the main short of what they held (Stage 1164)") {
	auto l = bench();
	const double main_was = item(*l, "tap").liquid_ml;
	for (int i = 0; i < 5; ++i) {
		must(*l, R"({"do": "cap", "item": "tap", "to": 1})");
		must(*l, R"({"do": "wait", "seconds": 1.5})");
		must(*l, R"({"do": "cap", "item": "tap", "to": 0})");
		must(*l, R"({"do": "pour", "from": "dish", "to": "waste", "all": true})");
	}
	CHECK(main_was - item(*l, "tap").liquid_ml == doctest::Approx(750.0).epsilon(0.01));
	CHECK(item(*l, "waste").liquid_ml + item(*l, "dish").liquid_ml == doctest::Approx(750.0).epsilon(0.02));
	must(*l, R"({"do": "cap", "item": "tap", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 5})"); // 500 mL into a beaker of 250
	must(*l, R"({"do": "cap", "item": "tap", "to": 0})");
	must(*l, R"({"do": "wait", "seconds": 20})"); // (what was in the air comes down, what ran over runs off)
	double floor_ml = 0.0;
	for (const lab::LabView::PuddleView &p : l->view().puddles) {
		floor_ml += p.made.liquid_ml;
	}
	const lab::ItemView full = item(*l, "dish");
	// full to its brim (its own volume, over the 250 mL of its name), and over it no more than water stands: twice its
	// capillary length, 5.4 mm, over a mouth 7 cm across
	CHECK(full.liquid_ml - full.liquid_over_ml == doctest::Approx(full.volume_ml).epsilon(0.01));
	CHECK(full.liquid_over_ml < 21.0);
	CHECK(full.liquid_ml + floor_ml == doctest::Approx(500.0).epsilon(0.03)); // the rest is on the floor
}

TEST_CASE("water tap: each rinse from it leaves of the salt the share its last drops are of the water (walkthrough 9; Stage 1164)") {
	auto l = bench();
	const auto salt = [&] {
		double mol = 0.0;
		for (const lab::SubstanceView &s : item(*l, "dish").contents) {
			if (s.species == "sodium_ion" || s.species == "sodium_chloride" || s.species == "sodium_chloride_aq") {
				mol += s.mol;
			}
		}
		return mol;
	};
	const auto fill = [&](double seconds) {
		must(*l, R"({"do": "cap", "item": "tap", "to": 1})");
		must(*l, R"({"do": "wait", "seconds": )" + std::to_string(seconds) + "}");
		must(*l, R"({"do": "cap", "item": "tap", "to": 0})");
		must(*l, R"({"do": "stir", "vessel": "dish", "on": true})");
		must(*l, R"({"do": "wait", "seconds": 60})");
		must(*l, R"({"do": "stir", "vessel": "dish", "on": false})");
	};
	REQUIRE(salt() > 0.08); // 5 g
	for (int rinse = 0; rinse < 2; ++rinse) {
		fill(1.0);
		const double had = salt(), full = item(*l, "dish").liquid_ml;
		must(*l, R"({"do": "pour", "from": "dish", "to": "waste", "ml": 90})");
		const double left = item(*l, "dish").liquid_ml;
		CHECK(left < 0.2 * full);
		CHECK(salt() == doctest::Approx(had * left / full).epsilon(0.05));
	}
	CHECK(salt() < 0.0035); // of 0.086 mol, near a tenth twice
}

TEST_CASE("water tap: a burette's own tap is read beside it, as before there was one (Stage 1164)") {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "tap", "kind": "water_tap", "at": [5, 18]},
		{"id": "burette", "kind": "vessel", "glassware": "burette", "volume_ml": 50, "wall": "glass", "wall_g": 80, "at": [20, 2], "contents": {"water": {"g": 20}}}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const auto open = [&](const char *of) { return lab::measure(l->view(), lab::Quantity{ of, "tap", "g" }).value_or(-1.0); };
	CHECK(open("burette") == doctest::Approx(0.0));
	CHECK(open("tap") == doctest::Approx(0.0));
	must(*l, R"({"do": "cap", "item": "burette", "to": 0.25})");
	CHECK(open("burette") == doctest::Approx(25.0));
	CHECK(open("tap") == doctest::Approx(0.0)); // each its own
}

TEST_CASE("water tap: it says what its main still holds, and that is less by what has run out of it (the inbox on Stage 1164; Stage 1234)") {
	auto l = bench();
	const double full = item(*l, "tap").main_l;
	CHECK(full == doctest::Approx(90.0).epsilon(0.01)); // what its card says
	must(*l, R"({"do": "cap", "item": "tap", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 2})");
	const double left = item(*l, "dish").liquid_ml;
		CHECK(left < 0.2 * full);
		CHECK(salt() == doctest::Approx(had * left / full).epsilon(0.05));
	}
	CHECK(salt() < 0.0035); // of 0.086 mol, near a tenth twice
}

TEST_CASE("water tap: a burette's own tap is read beside it, as before there was one (Stage 1164)") {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "tap", "kind": "water_tap", "at": [5, 18]},
		{"id": "burette", "kind": "vessel", "glassware": "burette", "volume_ml": 50, "wall": "glass", "wall_g": 80, "at": [20, 2], "contents": {"water": {"g": 20}}}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const auto open = [&](const char *of) { return lab::measure(l->view(), lab::Quantity{ of, "tap", "g" }).value_or(-1.0); };
	CHECK(open("burette") == doctest::Approx(0.0));
	CHECK(open("tap") == doctest::Approx(0.0));
	must(*l, R"({"do": "cap", "item": "burette", "to": 0.25})");
	CHECK(open("burette") == doctest::Approx(25.0));
	CHECK(open("tap") == doctest::Approx(0.0)); // each its own
}

TEST_CASE("water tap: it says what its main still holds, and that is less by what has run out of it (the inbox on Stage 1164; Stage 1234)") {
	auto l = bench();
	const double full = item(*l, "tap").main_l;
	CHECK(full == doctest::Approx(90.0).epsilon(0.01)); // what its card says
	must(*l, R"({"do": "set", "item": "tap", "cap": 1.0})");
	std::string why;
	REQUIRE_MESSAGE(l->advance(120, why), why);
	const double left = item(*l, "tap").main_l;
	CHECK(left < full);
	CHECK(full - left == doctest::Approx(0.2).epsilon(0.05)); // 100 mL a second for two seconds
}
