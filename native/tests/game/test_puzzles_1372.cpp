// (Stage 1372) Puzzle 2's spoils by a stated rule (GAME_SPEC §13.7, A spoilt bench): acid and water once mixed never
// part, so a cup holding more water than any one cup began with (water from both) and more chloride than the water's goal
// allows can never be brought within that goal: spoilt, however little acid it took
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench_of(const std::string &path) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(path), why);
	REQUIRE_MESSAGE(l != nullptr, path << ": " << why);
	return l;
}
void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
bool spoilt(const lab::Lab &x, const std::string &id) {
	for (const lab::Goal &s : x.view().spoils) {
		if (s.id == id) {
			return s.spoilt;
		}
	}
	return false;
}
bool any_spoilt(const lab::Lab &x) {
	for (const lab::Goal &s : x.view().spoils) {
		if (s.spoilt) {
			return true;
		}
	}
	return false;
}
std::unique_ptr<lab::Lab> acid_into(const char *cup, double ml) {
	auto l = bench_of("data/puzzles/one_cup_short.json");
	must(*l, nlohmann::json{ { "do", "pour" }, { "from", "cup_c" }, { "to", cup }, { "ml", ml } });
	must(*l, nlohmann::json{ { "do", "wait" }, { "seconds", 30 } });
	return l;
}

} // namespace

TEST_CASE("puzzles: 2, a little acid in the water spoils the bench, as its goals' limits say; half a millilitre, within the water's goal, does not; the acid waiting in the oil's cup does not (Stage 1372)") {
	CHECK(spoilt(*acid_into("cup_a", 3.0), "mixed_cup_a")); // about 43 g of water, 3 mmol of chloride: past the water's goal (at most 42 g, Stage 1529)
	CHECK_FALSE(any_spoilt(*acid_into("cup_a", 0.5))); // 0.5 mmol: still within it
	CHECK_FALSE(any_spoilt(*acid_into("cup_a", 1.5))); // (Stage 1529) a few mg over the acid's own 40 g is not mixing: the spoils sit at the goal's own 42 g
	CHECK_FALSE(any_spoilt(*acid_into("cup_b", 39.0))); // the acid under the oil: the right first move
	CHECK(spoilt(*acid_into("cup_a", 40.0), "mixed_cup_a")); // all of it, as 1209's
}
