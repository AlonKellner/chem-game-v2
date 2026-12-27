// The tests' Approx (Stage 128): relative by default. doctest's own allowed epsilon * (1 + |x|), so on a number far
// under 1 a check held next to nothing (a solubility of 1.8e-4 "equalled" 6.1e-4 at epsilon 0.02). The vendored
// header (native/extern/doctest/doctest.h) is changed in two lines: the scale 0 by default, and the tolerance inclusive.
#include <doctest/doctest.h>

#include "support/approx.hpp"

TEST_CASE("tests: Approx is relative by default; .scale(s) adds an absolute margin of epsilon * s; a value is its own Approx (Stage 128)") {
	// relative: the same share of a small number as of a large one
	CHECK(1.8e-4 != doctest::Approx(6.1e-4).epsilon(0.02));
	CHECK(1.8e-4 == doctest::Approx(1.83e-4).epsilon(0.02));
	CHECK(1.8e-4 != doctest::Approx(1.84e-4).epsilon(0.02));
	CHECK(1.8e6 == doctest::Approx(1.83e6).epsilon(0.02));
	CHECK(1.8e6 != doctest::Approx(1.84e6).epsilon(0.02));
	// the default epsilon (100 single-precision epsilons, about 1.2e-5) relative as well
	CHECK(1e-9 != doctest::Approx(1.001e-9));
	CHECK(1e-9 == doctest::Approx(1e-9 * (1.0 + 1e-6)));
	// a value is its own Approx at no tolerance: zero is zero, and nothing else
	CHECK(0.0 == doctest::Approx(0.0));
	CHECK(1e-300 != doctest::Approx(0.0));
	CHECK(0.0 == doctest::Approx(0.0).epsilon(0.0));
	CHECK(2.5 == doctest::Approx(2.5).epsilon(0.0));
	// an absolute margin, asked for: epsilon * scale
	CHECK(1e-10 == doctest::Approx(0.0).epsilon(1e-9).scale(1.0));
	CHECK(2e-9 != doctest::Approx(0.0).epsilon(1e-9).scale(1.0));
	CHECK(1e-4 == doctest::Approx(3e-4).epsilon(0.02).scale(10.0)); // 0.02 * (10 + 3e-4): the old, loose meaning
	// ordering keeps doctest's meaning: greater and not equal
	CHECK(doctest::Approx(1.1) > 1.0);
	CHECK_FALSE(doctest::Approx(1.0) > 1.0);
}

TEST_CASE("tests: within is a share under one of the value or a margin, whichever is wider (Stage 1440)") {
	CHECK(101.0 == testing_support::within(100.0, 0.01, 0.0));
	CHECK(102.0 != testing_support::within(100.0, 0.01, 0.0));
	CHECK(1e-10 == testing_support::within(0.0, 1e-6, 1e-9));
	CHECK(2e-9 != testing_support::within(0.0, 1e-6, 1e-9));
}

// (Stage 1440) its self-test: each of these held anything, and fails now (should_fail: the case passes only where it fails)
TEST_CASE("tests: within fails a share of one or more, which would pass nought and the wrong sign (Stage 1440)" * doctest::should_fail()) {
	CHECK(0.0 == testing_support::within(802.3e3, 1.5e3, 0.0));
}

TEST_CASE("tests: within fails a share of nought or a negative margin (Stage 1440)" * doctest::should_fail()) {
	CHECK(1.0 == testing_support::within(1.0, 0.0, 1e-9));
}
