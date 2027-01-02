// (Stage 1894, docs/TDD_1894_A_TAP_USED_AGAIN.md) a tap used a second time in the step a command's transfer has begun
#include "lab/conditions.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

using nlohmann::json;

namespace {

const char *BENCH = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
	{"id": "tap", "kind": "water_tap", "at": [20, 12], "hangs": true},
	{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 16]},
	{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [30, 17], "contents": {"calcium_carbonate": {"g": 2, "particles": 2000000}}},
	{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [35, 17]}
]})";

void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
double water(const lab::Lab &l, const char *id) {
	const lab::LabView v = l.view();
	const lab::ItemView *i = lab::item_of(v, id);
	REQUIRE(i != nullptr);
	return lab::grams(*i, "water");
}

} // namespace

TEST_CASE("tap again: filled from once, a powder tipped elsewhere, and filled from again with no time between: the tap gives what the cup gets, not its whole main (Stage 1894)") {
	for (const double to_ml : { 25.0, 40.0, 100.0 }) {
		for (const double between : { 0.0, 60.0 }) {
			CAPTURE(to_ml);
			CAPTURE(between);
			std::string why;
			auto l = lab::Lab::open(BENCH, why);
			REQUIRE_MESSAGE(l != nullptr, why);
			const double main = water(*l, "tap");
			must(*l, { { "do", "fill" }, { "tap", "tap" }, { "to_ml", 20 } });
			must(*l, { { "do", "wait" }, { "seconds", 10 } });
			if (between > 0.0) {
				must(*l, { { "do", "wait" }, { "seconds", between } });
			}
			must(*l, { { "do", "tip" }, { "from", "jar" }, { "to", "dish" }, { "species", "calcium_carbonate" }, { "g", 0.1 } });
			must(*l, { { "do", "fill" }, { "tap", "tap" }, { "to_ml", to_ml } });
			must(*l, { { "do", "wait" }, { "seconds", 10 } });
			const double gave = main - water(*l, "tap"), got = water(*l, "cup");
			MESSAGE("to " << to_ml << " mL, " << between << " s between: the tap gave " << gave << " g, the cup holds " << got << " g");
			CHECK(got == doctest::Approx(to_ml).epsilon(0.02));
			CHECK(gave == doctest::Approx(got).epsilon(0.01)); // (a little of it evaporates)
		}
	}
}
