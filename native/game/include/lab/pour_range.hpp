#pragma once
// The pour bars' regions (GAME_SPEC §13, Stage 1736; the user, 2026-12-28: "The effective pouring range is whatever quantity can be poured
// without exceeding the maximum volume marker of the target vessel ... green regions which pour within max markers, yellow regions which
// pour over the max markers, and red regions which overflow. Regions without color are just strictly impossible"): one pure function, read
// by the rails, the line's colour and the words alike. Every number is true mL; `p` is the amount poured.
#include <algorithm>

namespace lab {

enum class Region { None, Green, Yellow, Red };

struct PourRange {
	double least = 0.0;       // the least that can be poured (one drop)
	double most = 0.0;        // the most the pour can give (what the vessel holds)
	double green_end = 0.0;   // within the mark up to this p
	double yellow_end = 0.0;  // under the brim up to this p (past it: red)
	bool green() const { return green_end >= least && most >= least && least > 0.0; } // the effective range: empty, no icons
	bool any() const { return most >= least && least > 0.0; }
	Region at(double p) const {
		if (!any() || p < least - 1e-12 || p > most + 1e-12) {
			return Region::None;
		}
		return p <= green_end + 1e-12 ? Region::Green : p <= yellow_end + 1e-12 ? Region::Yellow : Region::Red;
	}
};

// `held` what the vessel in hand gives at most, `into0` what the target held at the press, `mark` its maximum marker (0: it has none, the brim
// stands for it: no yellow), `spill_at` the volume the target spills past (its brim), `drop` the least poured
inline PourRange pour_range(double held, double into0, double mark, double spill_at, double drop) {
	PourRange r;
	r.least = drop;
	r.most = held;
	const double top = mark > 0.0 ? std::min(mark, spill_at) : spill_at;
	r.green_end = std::min(held, std::max(top - into0, 0.0));
	r.yellow_end = std::min(held, std::max(spill_at - into0, 0.0));
	return r;
}

} // namespace lab
