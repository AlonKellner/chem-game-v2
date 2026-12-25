// A check within a share of its value or an absolute margin, whichever is wider (Stage 128).
//
// The tests' doctest::Approx is relative (native/extern/doctest/doctest.h, Stage 128): epsilon(e) allows e times the
// larger of the two values. A value whose truth is zero, or a whole number of quanta, needs an absolute margin as
// well; this names it, where doctest's own spelling, .scale(margin / e), would hide it.
#pragma once

#include <doctest/doctest.h>

namespace testing_support {

//
// (Stage 1440) A share is a part of the value, under one; a margin is not negative. A share of 1 or more passes nought
// and the wrong sign (`within(802.3e3, 1.5e3, 0.0)` held a heat of 802 kJ/mol to anything), so it fails the check
// that asks for it: a margin goes third.
inline doctest::Approx within(double value, double share, double margin) {
	if (!(share > 0.0 && share < 1.0) || !(margin >= 0.0)) {
		FAIL_CHECK("within(" << value << ", " << share << ", " << margin << "): a share is a part of the value in (0, 1) and a margin is not negative (Stage 1440)");
	}
	return doctest::Approx(value).epsilon(share).scale(margin / share);
}

} // namespace testing_support
