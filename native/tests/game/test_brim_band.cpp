// A beaker filled into its brim band holds no air it has no room for (Stage 1515, docs/TDD_1515_TOP_SIZED_TO_NOUGHT.md;
// the review ledger's C-21, found by the fuzzer). Its limits were written before the first run.
#include <doctest/doctest.h>

#include "lab/conditions.hpp"
#include "lab/lab.hpp"

#include <memory>
#include <string>

namespace {

// a 50 mL beaker (74.55 mL to its rim, 5.9 mL more under its brim) of 1 mol/kg sucrose; `flask` more of the same to
// pour in, `bottle` water: what the fuzzer's seed 21 came down to, with no ice, cold or solid in it
std::string bench(double flask_g, double bottle_g) {
	const auto s = [](double x) { return std::to_string(x); };
	return R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100, "at": [16, 21],
		"contents": {"water": {"g": )" + s(flask_g) + R"(}, "sucrose_aq": {"mol": )" + s(flask_g * 0.001) + R"(}}},
	{"id": "bottle", "kind": "vessel", "volume_ml": 500, "wall": "glass", "glassware": "bottle", "wall_g": 250, "at": [26, 21],
		"contents": {"water": {"g": )" + s(bottle_g) + R"(}}},
	{"id": "beaker", "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40, "at": [40, 23],
		"contents": {"water": {"g": 34.92}, "sucrose_aq": {"mol": 0.03492}}}]})";
}

const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	for (const lab::ItemView &i : v.items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no item " << id);
	return v.items.front();
}

double air_g(lab::Lab &l) {
	const lab::ItemView &b = item(l.view(), "beaker");
	return lab::grams(b, "nitrogen") + lab::grams(b, "oxygen");
}

} // namespace

TEST_CASE("a beaker filled into its brim band holds no air it has no room for, and water poured into one that overflowed breaks no invariant (Stage 1515)") {
	// A column's top was given the size its layers leave it only where they left some. With the liquid standing at or
	// over the rim's volume (in the brim band) they leave none, the top kept its last size, and once the lab had moved
	// its liquid into a layer that was the whole vessel's: the room's air filled 73.6 mL of a beaker holding 76.3 mL of
	// liquid, water evaporated into it and the surface cooled; an overflow in that state left V1 failing.
	// The limits, set before the first run: every command runs (the lab checks every invariant on every step); and the
	// beaker's air is under 0.001 g after each (the 73 mL it held is 0.088 g; a beaker full past its rim has room for none)
	std::string why;
	SUBCASE("filled into the band, then 2 g of water laid on gently, left a minute") {
		auto l = lab::Lab::open(bench(28.0, 2.0).c_str(), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		for (const char *const command : { R"({"do": "pour", "from": "flask", "to": "beaker", "all": true})",
					 R"({"do": "pour", "from": "bottle", "to": "beaker", "all": true, "gentle": true})", R"({"do": "wait", "seconds": 60})" }) {
			REQUIRE_MESSAGE(l->command(command, why), command << ": " << why);
			MESSAGE(command << ": the beaker's air " << air_g(*l) << " g, its liquid " << item(l->view(), "beaker").liquid_ml << " mL");
			CHECK(air_g(*l) < 0.001);
		}
	}
	SUBCASE("overflowed, then water poured in") {
		auto l = lab::Lab::open(bench(124.59, 215.24).c_str(), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		for (const char *const command : { R"({"do": "pour", "from": "flask", "to": "beaker", "all": true})", R"({"do": "pour", "from": "bottle", "to": "beaker", "all": true})" }) {
			REQUIRE_MESSAGE(l->command(command, why), command << ": " << why);
			MESSAGE(command << ": the beaker's air " << air_g(*l) << " g, its liquid " << item(l->view(), "beaker").liquid_ml << " mL");
			CHECK(air_g(*l) < 0.001);
		}
	}
}
