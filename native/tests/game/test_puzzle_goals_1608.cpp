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

TEST_CASE("goals review: 7, by hand: three days of waiting and the top poured off, against ten minutes (Stage 1608)") {
	std::string why;
	auto days = lab::Lab::open(pupil::read("data/puzzles/cloud.json"), why);
	REQUIRE_MESSAGE(days != nullptr, why);
	run(*days, nlohmann::json{ { "do", "wait" }, { "seconds", 3 * 86400.0 } });
	pour_forty_by_hand(*days);
	MESSAGE("three days: " << grams_in(*days, "flask", "water") << " g of water and " << grams_in(*days, "flask", "kaolinite") << " g of clay in the flask; " << grams_in(*days, "cloudy", "kaolinite") << " g of clay left in the cup; goals met " << all_met(*days));
	auto minutes = lab::Lab::open(pupil::read("data/puzzles/cloud.json"), why);
	REQUIRE_MESSAGE(minutes != nullptr, why);
	run(*minutes, nlohmann::json{ { "do", "wait" }, { "seconds", 600.0 } });
	pour_forty_by_hand(*minutes);
	MESSAGE("ten minutes: " << grams_in(*minutes, "flask", "water") << " g of water and " << grams_in(*minutes, "flask", "kaolinite") << " g of clay in the flask; goals met " << all_met(*minutes));
	CHECK_FALSE(all_met(*minutes)); // the cloud goes with it after minutes
	CHECK(all_met(*days));           // PHYSICS, not an exploit (if it holds): the days cost the player their time
}
