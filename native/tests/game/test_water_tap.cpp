// A water tap (Stage 1164, GAME_SPEC §13 water tap; docs/TDD_1164_WATER_TAP.md): water from the main, counted.
#include <doctest/doctest.h>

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
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 24], "contents": {"sodium_chloride": {"g": 5, "particles": 5000}}},
		{"id": "waste", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [25, 20]}]})", why);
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
	must(*l, R"({"do": "advance", "seconds": 2})");
	CHECK(item(*l, "dish").liquid_ml == doctest::Approx(0.0));
	const double main_was = item(*l, "tap").liquid_ml;
	must(*l, R"({"do": "cap", "item": "tap", "to": 0.5})"); // 50 mL a second
	must(*l, R"({"do": "advance", "seconds": 2})");
	must(*l, R"({"do": "cap", "item": "tap", "to": 0})");
	must(*l, R"({"do": "advance", "seconds": 2})");
	const double got = item(*l, "dish").liquid_ml;
	CHECK(got > 95.0);
	CHECK(got < 106.0); // (the salt dissolving in it a mL or two)
	CHECK(main_was - item(*l, "tap").liquid_ml == doctest::Approx(100.0).epsilon(0.01));
	must(*l, R"({"do": "advance", "seconds": 5})");
	CHECK(item(*l, "dish").liquid_ml == doctest::Approx(got).epsilon(0.01));
}

TEST_CASE("water tap: with nothing under it its water is on the floor, and a vessel moved under it takes it from then on (Stage 1164)") {
	auto l = bench();
	must(*l, R"({"do": "place", "item": "dish", "at": [40, 24]})");
	CHECK(item(*l, "tap").runs_into.empty());
	must(*l, R"({"do": "cap", "item": "tap", "to": 0.2})");
	must(*l, R"({"do": "advance", "seconds": 2})");
	CHECK(item(*l, "dish").liquid_ml == doctest::Approx(0.0));
	must(*l, R"({"do": "place", "item": "dish", "at": [10, 24]})");
	CHECK(item(*l, "tap").runs_into == "dish");
	must(*l, R"({"do": "advance", "seconds": 2})");
	CHECK(item(*l, "dish").liquid_ml > 30.0);
}
