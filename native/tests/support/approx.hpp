// A check within a share of its value or an absolute margin, whichever is wider (Stage 128).
//
// The tests' doctest::Approx is relative (native/extern/doctest/doctest.h, Stage 128): epsilon(e) allows e times the
// larger of the two values. A value whose truth is zero, or a whole number of quanta, needs an absolute margin as
// well; this names it, where doctest's own spelling, .scale(margin / e), would hide it.
#pragma once

#include <doctest/doctest.h>

namespace testing_support {

inline doctest::Approx within(double value, double share, double margin) {
	return doctest::Approx(value).epsilon(share).scale(margin / share);
}

} // namespace testing_support
