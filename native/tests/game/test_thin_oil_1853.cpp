// A thin oil on boiling water (Stage 1853; found by Year1)
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <cstdlib>
#include <memory>
#include <string>

static void sweep(const std::string &OIL, const std::string &VALVE, const std::string &WAIT) {
	const std::string bench = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
		{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [29, 22], "label": "cup",
			"contents": {"water": {"g": 46}, "dodecane": {"g": )" + OIL + R"(}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [33, 26]}]})";
	std::string why;
	const std::unique_ptr<lab::Lab> l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "heat", "burner": "burner", "vessel": "cup"})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "valve", "burner": "burner", "to": )" + VALVE + "}", why), why);
	const double w = std::stod(WAIT);
	for (int i = 0; i < 1200 / w; ++i) {
		if (!l->command(R"({"do": "wait", "seconds": )" + WAIT + "}", why)) { MESSAGE("STOP oil " << OIL << " valve " << VALVE << " wait " << WAIT << " at " << i * w << " s: " << why); CHECK(false); return; }
	}
}
TEST_CASE("oil 1") { sweep("3", "0.3", "1"); }
TEST_CASE("oil 2") { sweep("3", "0.3", "5"); }
TEST_CASE("oil 3") { sweep("3", "1", "5"); }
TEST_CASE("oil 4") { sweep("3", "1", "60"); }
TEST_CASE("oil 5") { sweep("3", "0.1", "1"); }
TEST_CASE("oil 6") { sweep("3", "0.1", "5"); }
TEST_CASE("oil 7") { sweep("3", "0.1", "15"); }
TEST_CASE("oil 8") { sweep("3", "0.1", "60"); }
