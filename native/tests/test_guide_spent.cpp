// The step guide's spent rate (GAME_SPEC §3, The step guide; Stage 620): a rate that took, in its step, GUIDE_SPENT of
// what its cell held of its own species as the step began has spent it, and its driver as the step ends (what was
// brought in the step) is read by the guide no more; any rate that took less is followed by its driver as before.
#include "chem/sim.hpp"

#include <doctest/doctest.h>

#include <cmath>

using namespace chem;

TEST_CASE("guide: a rate that took two e-folds or more of its species in its step has spent it, one that took less is followed: and nothing held spends nothing (Stage 620)") {
	// a spirit lamp's vapour: all but e^-9 of it burnt in a step of 1/60 s; all but e^-2.3 in one of 1/240 s
	CHECK(guide_spent(1'000'000, 1'000'000.0 * (1.0 - std::exp(-9.0))));
	CHECK(guide_spent(1'000'000, 1'000'000.0 * (1.0 - std::exp(-2.3))));
	CHECK(guide_spent(1'000'000, 1'000'000.0));
	// the self-test: a rate that took less than its two e-folds (a slow burning, a decay through its step), or nothing,
	// is not spent: the guide follows its driver
	CHECK_FALSE(guide_spent(1'000'000, 1'000'000.0 * (1.0 - std::exp(-1.9))));
	CHECK_FALSE(guide_spent(1'000'000, 500'000.0));
	CHECK_FALSE(guide_spent(1'000'000, 0.0));
	// nothing held as it began: whatever it took was brought in the step, read where it was brought
	CHECK_FALSE(guide_spent(0, 10.0));
	CHECK(GUIDE_SPENT == doctest::Approx(1.0 - std::exp(-2.0)).epsilon(1e-15));
}
