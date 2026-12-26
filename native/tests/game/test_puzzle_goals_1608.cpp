// (Stage 1608) The goals review (PZ1): an exploit is claimed only after it is run. Puzzle 7's goal (40 g of water in the flask with at
// most 0.002 g of clay) against the other road: a long wait for the clay to settle, then the top poured off without the paper. It
// meets the goal, and that is PHYSICS, not an exploit (the Inbox, for the user's simulationist rule: no spoils rule, no named clock):
// 1.5 um clay settles in days, and the days cost the player their time. The walkthrough and the hints say "no wait of minutes".
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>

namespace {

void run(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}
double grams_in(const lab::Lab &l, const char *id, const char *species) {
	for (const auto &i : l.view().items)
		if (i.id == id)
			return lab::grams(i, species);
	return -1;
}
// by hand (the screen's pour: the cup held over the flask, tipped a second at a time until 40 g of water are in it, then set upright)
void pour_forty_by_hand(lab::Lab &l) {
	run(l, nlohmann::json{ { "do", "hold" }, { "item", "cloudy" }, { "over", "flask" } });
	run(l, nlohmann::json{ { "do", "pour" }, { "from", "cloudy" }, { "rate", 1 } });
	for (int s = 0; s < 40 && grams_in(l, "flask", "water") < 40.5; ++s)
		run(l, nlohmann::json{ { "do", "wait" }, { "seconds", 1 } });
	run(l, nlohmann::json{ { "do", "pour" }, { "from", "cloudy" }, { "rate", 0 } });
	run(l, nlohmann::json{ { "do", "unpour" }, { "item", "cloudy" } });
	run(l, nlohmann::json{ { "do", "wait" }, { "seconds", 5 } });
}

} // namespace

// the settling time, by hand: one cup per wait, the same pour; what the flask holds, and whether the goals are met
static bool by_hand_after(double seconds, double &clay_g) {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/cloud.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	run(*l, nlohmann::json{ { "do", "wait" }, { "seconds", seconds } });
	pour_forty_by_hand(*l);
	clay_g = grams_in(*l, "flask", "kaolinite");
	return all_met(*l);
}

TEST_CASE("goals review: 7, by hand: the clay settles in hours, not minutes: not met at ten minutes, met after a long wait; physics, not an exploit (Stage 1608)") {
	// (Stage 1608; the review found the first claim, "days", false: Stokes' law gives a 1.5 um grain about 2 um/s, a few mm an hour,
	// and 50 mL stands only about 14 mm deep in this beaker.) The hours are measured here, not told.
	double clay = 0;
	for (const double hours : { 1.0, 2.0, 3.0, 6.0 }) {
		const bool met = by_hand_after(hours * 3600.0, clay);
		MESSAGE(hours << " h: " << clay << " g of clay in the flask; goals met " << met);
	}
	CHECK_FALSE(by_hand_after(600.0, clay)); // the cloud goes with it after minutes
	CHECK(clay > 0.1);
	CHECK_FALSE(by_hand_after(3600.0, clay)); // measured: 0.077 g still carried over after an hour
	CHECK(clay > 0.002);
	CHECK(by_hand_after(2 * 3600.0, clay)); // PHYSICS: two hours of the player's time (the paper does it in seconds)
	CHECK(clay <= 0.002);
}
