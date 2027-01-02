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
TEST_CASE("sweep 1") { sweep("1", "0.3", "1"); }
TEST_CASE("sweep 2") { sweep("3", "0.3", "1"); }
TEST_CASE("sweep 3") { sweep("5", "0.3", "1"); }
TEST_CASE("sweep 4") { sweep("1", "0.3", "5"); }
TEST_CASE("sweep 5") { sweep("3", "0.3", "5"); }
TEST_CASE("sweep 6") { sweep("5", "0.3", "5"); }
TEST_CASE("sweep 7") { sweep("1", "0.3", "15"); }
TEST_CASE("sweep 8") { sweep("3", "0.3", "15"); }
TEST_CASE("sweep 9") { sweep("5", "0.3", "15"); }
TEST_CASE("sweep 10") { sweep("1", "0.3", "60"); }
TEST_CASE("sweep 11") { sweep("3", "0.3", "60"); }
TEST_CASE("sweep 12") { sweep("5", "0.3", "60"); }
TEST_CASE("sweep 13") { sweep("1", "1", "1"); }
TEST_CASE("sweep 14") { sweep("3", "1", "1"); }
TEST_CASE("sweep 15") { sweep("5", "1", "1"); }
TEST_CASE("sweep 16") { sweep("1", "1", "5"); }
TEST_CASE("sweep 17") { sweep("3", "1", "5"); }
TEST_CASE("sweep 18") { sweep("5", "1", "5"); }
TEST_CASE("sweep 19") { sweep("1", "1", "15"); }
TEST_CASE("sweep 20") { sweep("3", "1", "15"); }
TEST_CASE("sweep 21") { sweep("5", "1", "15"); }
TEST_CASE("sweep 22") { sweep("1", "1", "60"); }
TEST_CASE("sweep 23") { sweep("3", "1", "60"); }
TEST_CASE("sweep 24") { sweep("5", "1", "60"); }
TEST_CASE("sweep 25") { sweep("1", "0.1", "1"); }
TEST_CASE("sweep 26") { sweep("3", "0.1", "1"); }
TEST_CASE("sweep 27") { sweep("5", "0.1", "1"); }
TEST_CASE("sweep 28") { sweep("1", "0.1", "5"); }
TEST_CASE("sweep 29") { sweep("3", "0.1", "5"); }
TEST_CASE("sweep 30") { sweep("5", "0.1", "5"); }
TEST_CASE("sweep 31") { sweep("1", "0.1", "15"); }
TEST_CASE("sweep 32") { sweep("3", "0.1", "15"); }
TEST_CASE("sweep 33") { sweep("5", "0.1", "15"); }
TEST_CASE("sweep 34") { sweep("1", "0.1", "60"); }
TEST_CASE("sweep 35") { sweep("3", "0.1", "60"); }
TEST_CASE("sweep 36") { sweep("5", "0.1", "60"); }
