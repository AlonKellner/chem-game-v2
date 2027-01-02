// (Stage 1982, GAME_SPEC §12.8, SM1) A vessel's last liquid goes from as much of it as was drawn. What drips fast is drawn a little
// behind the lab; the lab's last drop gone, that lag went at once (main's walk: standard's step 8 by 5.3).
#include "sm1_walk.hpp"

#include <doctest/doctest.h>

TEST_CASE("standard: the pipette's last half millilitre runs down its stem, and is not gone from it at once (Stage 1982)") {
	const sm1::Walked w = sm1::walked("data/benches/standard.json", "data/tutorials/standard.json", 8, 0.0, 8, 1.0e9, 1.0e9, false);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}
