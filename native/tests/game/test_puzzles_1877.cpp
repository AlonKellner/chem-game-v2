// (Stage 1877, docs/TDD_1877_TAPS_FOR_RINSING.md) "Wait before you pour" with a tap: endless water must not win without the wait (the Judge, request 2301)
#include <doctest/doctest.h>

#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <memory>
#include <string>

using nlohmann::json;

namespace {

std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/wait_pour.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
void wait(lab::Lab &l, double s) { must(l, { { "do", "wait" }, { "seconds", s } }); }
double in_pile(const lab::Lab &l, const char *species) {
	const lab::LabView v = l.view();
	return lab::grams(*lab::item_of(v, "pile"), species);
}

} // namespace

TEST_CASE("puzzles: 6, wait before you pour, at a tap: quick rinses poured off at once never win, stirred or not, nor the tap left running over the pile (Stage 1877)") {
	for (const double stirred : { 0.0, 5.0, 60.0 }) {
		for (const double stood : { 0.0, 5.0 }) {
			CAPTURE(stirred);
			CAPTURE(stood);
			auto l = bench();
			bool won = false;
			for (int k = 1; k <= 8; ++k) {
				must(*l, { { "do", "place" }, { "item", "pile" }, { "at", { 31, 22 } } });
				must(*l, { { "do", "fill" }, { "tap", "tap" }, { "to_ml", 100 } });
				wait(*l, 2);
				if (stirred > 0.0) {
					must(*l, { { "do", "stir" }, { "vessel", "pile" }, { "on", true } });
					wait(*l, stirred);
					must(*l, { { "do", "stir" }, { "vessel", "pile" }, { "on", false } });
				}
				if (stood > 0.0) {
					wait(*l, stood);
				}
				must(*l, { { "do", "place" }, { "item", "pile" }, { "at", { 22, 22 } } });
				must(*l, { { "do", "pour" }, { "from", "pile" }, { "to", "tap" }, { "all", true } });
				wait(*l, 2);
				won = won || l->view().goals[0].met;
				MESSAGE("stirred " << stirred << " s, stood " << stood << " s, rinse " << k << ": chalk " << in_pile(*l, "calcium_carbonate") << " g, salt " << in_pile(*l, "sodium_chloride") << " g, sodium " << in_pile(*l, "sodium_ion") << " g");
			}
			CHECK_FALSE(won);
		}
	}
	for (const double open : { 1.0, 0.2 }) {
		CAPTURE(open);
		auto l = bench();
		must(*l, { { "do", "place" }, { "item", "pile" }, { "at", { 31, 22 } } });
		must(*l, { { "do", "cap" }, { "item", "tap" }, { "to", open } });
		bool won = false;
		for (int k = 0; k < 30; ++k) {
			wait(*l, 20);
			won = won || l->view().goals[0].met;
			if (k % 5 == 4) {
				MESSAGE("open " << open << ", " << 20 * (k + 1) << " s: chalk " << in_pile(*l, "calcium_carbonate") << " g, salt " << in_pile(*l, "sodium_chloride") << " g, sodium " << in_pile(*l, "sodium_ion") << " g");
			}
		}
		CHECK_FALSE(won);
	}
}
