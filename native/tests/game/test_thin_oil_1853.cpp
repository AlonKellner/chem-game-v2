// Oil on water over a flame (Stage 1853, GAME_SPEC §6, §10, invariants P1, X3): the air over the beaker holds the water's mist, and
// the last of that mist. The checks are on, as in every build that is tested: a step that breaks one refuses the command.
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>

namespace {

// 46 g of water under 3 g of dodecane, its flame at VALVE, waited for WAIT s at a time to SECONDS
void boiled(const std::string &valve, int wait, int seconds) {
	const std::string bench = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
		{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [29, 22], "label": "cup",
			"contents": {"water": {"g": 46}, "dodecane": {"g": 3}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [33, 26]}]})";
	std::string why;
	const std::unique_ptr<lab::Lab> l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "heat", "burner": "burner", "vessel": "cup"})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "valve", "burner": "burner", "to": )" + valve + "}", why), why);
	for (int at = 0; at < seconds; at += wait) {
		CAPTURE(at);
		REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": )" + std::to_string(wait) + "}", why), why);
	}
}

} // namespace

// (each stopped the lab at the time beside it, in one of its steps' checks)
TEST_CASE("thin oil: water boiled under dodecane by a third of a flame, a second at a time (Stage 1853)") {
	boiled("0.3", 1, 180); // P1 at 93 s
}
TEST_CASE("thin oil: water boiled under dodecane by a low flame, a minute at a time (Stage 1853)") {
	boiled("0.1", 60, 300); // P1 at 120 s
}
TEST_CASE("thin oil: water boiled away from under dodecane by a full flame, five seconds at a time (Stage 1853)") {
	boiled("1", 5, 360); // X3 at 250 s
}
TEST_CASE("thin oil: water boiled away from under dodecane by a full flame, a minute at a time (Stage 1853)") {
	boiled("1", 60, 360); // X3 at 240 s
}
