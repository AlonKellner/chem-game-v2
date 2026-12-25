// Water carrying mercury poured onto dodecane over water (Stage 1401, docs/TDD_1401_A_LAYER_ABOUT_TO_GO.md)
#include <doctest/doctest.h>

#include "lab/lab.hpp"

#include <memory>
#include <string>

TEST_CASE("invariant: water carrying mercury poured onto dodecane over water stops nothing: every settle gains entropy (T1) (Stage 1401)") {
	// Year1's bench: it stopped at the pour's second step, a settle 2.3e-8 J/K down
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "room": {"celsius": 25}, "items": [
		{"id": "first", "kind": "vessel", "glassware": "beaker", "volume_ml": 2000, "wall": "glass", "wall_g": 400, "at": [0, 0], "contents": {"dodecane": {"mol": 0.1}, "water": {"g": 500}}},
		{"id": "second", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 200, "at": [10, 0], "contents": {"mercury": {"mol": 0.1}, "water": {"g": 500}}}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(true);
	CHECK_MESSAGE(l->command(R"({"do": "pour", "from": "second", "to": "first", "all": true})", why), why);
	CHECK_MESSAGE(l->command(R"({"do": "wait", "seconds": 30})", why), why);
}
