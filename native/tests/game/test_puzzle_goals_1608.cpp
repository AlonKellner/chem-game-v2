// (Stage 1608) The goals review (PZ1): an exploit is claimed only after it is run. Puzzle 7's goal (40 g of water in the flask with at
// most 0.002 g of clay) against the other road: a long wait for the clay to settle, then the top poured off without the paper.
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
double clay_in(const lab::Lab &l, const char *id) {
	for (const auto &i : l.view().items)
		if (i.id == id)
			return lab::grams(i, "kaolinite");
	return -1;
}

} // namespace

TEST_CASE("goals review: 7, a long wait and the top poured off does not meet the clear flask (Stage 1608)") {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/cloud.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	run(*l, nlohmann::json{ { "do", "wait" }, { "seconds", 3 * 86400.0 } });
	run(*l, nlohmann::json{ { "do", "pour" }, { "from", "cloudy" }, { "to", "flask" }, { "ml", 42 } });
	run(*l, nlohmann::json{ { "do", "wait" }, { "seconds", 5 } });
	MESSAGE("clay in the flask after three days and a careful pour: " << clay_in(*l, "flask") << " g (the goal: 0.002 g at most)");
	CHECK_FALSE(all_met(*l));
}
