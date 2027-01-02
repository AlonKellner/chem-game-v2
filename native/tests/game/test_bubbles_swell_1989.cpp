// (Stage 1989, GAME_SPEC §11 Boiling over, §12.8 SM1) A boil's bubbles end as far up the liquid their vapour has swollen as they do up
// the liquid alone: in the step they came to the surface their end, and the haze of them, leapt by the swell.
#include "sm1_walk.hpp"

#include <doctest/doctest.h>

TEST_CASE("precipitate: as its boil's bubbles come to the surface, the top of the liquid does not whiten at once (Stage 1989)") {
	// main's walk: step 5 by 8.3, the bubbles' end from 2.24 to 2.76 cm in one step of the lab
	const sm1::Walked w = sm1::walked("data/benches/precipitate.json", "data/tutorials/precipitate.json", 5, 0.0, 5, 1.0e9, 1.0e9, false);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}
