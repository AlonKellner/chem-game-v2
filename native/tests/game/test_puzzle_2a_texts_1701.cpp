// (Stage 1701, the user's play of 2026-12-27, note 3: "'Carry safely' doesn't ask or require me to put on my safety gear") The goals
// require only the gloves (every bar at 0.99, Stage 1645, with Stage 1644's loss that does not heal; the eyes' and the body's bars take no
// harm yet, so the goggles and the coat were asked for here but not required; Stage 1708 requires them for the acid); the puzzle's words now ask for all four: the summary says
// the gear, the second hint names each piece against its bar, the third says each goal reads the bars at their lowest since the bench opened (Stage 1644: a loss does not heal), and the
// explanation says so.
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <string>

TEST_CASE("puzzle 2a: its words ask for the gear: each piece named against its bar, and a fallen bar loses the goal for good (Stage 1701)") {
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	int seen = 0;
	for (const nlohmann::json &e : catalogue.at("experiments")) {
		if (e.at("id") != "carry_safely") {
			continue;
		}
		++seen;
		const auto has = [](const nlohmann::json &text, const char *words) { return text.get<std::string>().find(words) != std::string::npos; };
		CHECK(has(e.at("summary"), "gear"));
		const nlohmann::json &second = e.at("hints").at(1);
		for (const char *piece : { "goggles for the eyes", "lab coat for the body", "gloves for the hands", "gas mask for the lungs" }) {
			CHECK_MESSAGE(has(second, piece), "the second hint does not say: " << piece);
		}
		CHECK(has(second, "put on before you lift it"));
		CHECK(has(second, "left of the clock")); // (where the game draws the gear: no hook)
		const nlohmann::json &third = e.at("hints").at(2);
		CHECK(has(third, "lowest"));
		CHECK(has(third, "since the bench opened"));
		CHECK(has(third, "does not come back"));
		CHECK((has(third, "nobody hurt") && has(third, "is lost")));
		CHECK((has(third, "Caution") && has(third, "it comes back"))); // (Stage 1874: a bar that may fall)
		CHECK(has(e.at("explain"), "at its lowest"));
	}
	CHECK(seen == 1);
}
