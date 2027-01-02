// Oil on water over a flame (Stage 1852; found by Year1 on the bench of puzzle 31): less than two minutes in, the water under the
// oil boils at its own depth's pressure, and T1, which read it at the surface's, stopped the lab.
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <memory>
#include <string>

namespace {

void boils(const std::string &holds) {
	const std::string bench = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
		{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [29, 22], "label": "cup", "contents": {)" +
			holds + R"(}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [33, 26]}]})";
	std::string why;
	const std::unique_ptr<lab::Lab> l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "heat", "burner": "burner", "vessel": "cup"})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "valve", "burner": "burner", "to": 0.3})", why), why);
	double most = 0.0;
	for (int i = 0; i < 28; ++i) { // seven minutes, every check on
		REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 15})", why), i << ": " << why);
		for (const lab::ItemView &v : l->view().items) {
			most = v.id == "cup" ? std::max(most, v.celsius) : most;
		}
	}
	CHECK(most > 85.0); // (it came to where it stopped)
}

} // namespace

TEST_CASE("oil on water: a cup of both goes on over a flame, every law held (Stage 1852)") {
	SUBCASE("water alone under it") { boils(R"("water": {"g": 46}, "cyclohexane": {"g": 15})"); }
	SUBCASE("salt water under it") { boils(R"("water": {"g": 46}, "sodium_chloride_aq": {"mol": 0.08}, "cyclohexane": {"g": 15})"); }
}
