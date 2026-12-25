// Stage 1293: a flame's fifth column, what glows by heat in the burner's stream (GAME_SPEC §12.5 "A flame's fields";
// docs/TDD_1293_SALT_GLOW.md). One law for what emits by heat: its density times the Boltzmann factor of its light at the
// gas's temperature (the soot's at 0.6 um, as before; the burner's stream's, which carries a salt, at 589 nm). The
// limits were set before any number was read (data/simplifications.json "flame_salt_edge": about a decade a millimetre).

#include "lab/flame_field.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace ff = lab::flame_field;

namespace {

// a channel's columns along a row `over_m` over the burner, every 0.05 mm from the axis out to the box's side
std::vector<double> row_of(const ff::Field &f, int channel, double over_m) {
	std::vector<double> out;
	for (double r = 0.0; r < f.half_width_m; r += 5e-5) {
		out.push_back(f.read(channel, r / f.half_width_m, over_m / f.height_m));
	}
	return out;
}

// where a row first falls under `share` of its most, outward from its most (m)
double fall_to(const std::vector<double> &row, double share) {
	const auto top = std::max_element(row.begin(), row.end());
	for (auto it = top; it != row.end(); ++it) {
		if (*it < share * *top) {
			return static_cast<double>(it - row.begin()) * 5e-5;
		}
	}
	return static_cast<double>(row.size()) * 5e-5;
}

} // namespace

TEST_CASE("flame glow: a Bunsen's burner stream glows where it is hot, inside the mantle's sheet too, and its light falls into the air a decade a millimetre (0.5 to 1.5) at mid-height (Stage 1293)") {
	const ff::Kind *k = ff::kind("bunsen");
	REQUIRE(k != nullptr);
	for (const double open : { 1.0, 0.5 }) {
		INFO(open);
		const ff::Field f = ff::at(*k, ff::Point(open));
		REQUIRE(f.height_m > 0.0);
		const double over = 0.5 * f.height_m / 1.1; // (its box's height is a tenth over its light's)
		const std::vector<double> glow = row_of(f, ff::GLOW, over), mantle = row_of(f, ff::MANTLE, over);
		const double most = *std::max_element(glow.begin(), glow.end());
		REQUIRE(most > 0.0);
		const double ten = fall_to(glow, 0.1), one = fall_to(glow, 0.01);
		const double decades_per_mm = 1e-3 / std::max(one - ten, 1e-9);
		MESSAGE("open " << open << ", " << over * 1e3 << " mm over the burner: the glow's column on the axis " << glow.front() / most << " of its most; 10 % at " << ten * 1e3 << " mm, 1 % at " << one * 1e3
						<< " mm (" << decades_per_mm << " decades a mm); the mantle's 10 % at " << fall_to(mantle, 0.1) * 1e3 << " mm, 1 % at " << fall_to(mantle, 0.01) * 1e3 << " mm");
		// what is inside the sheet is hot and of the burner's stream: it glows (the mantle's own light is the sheet's)
		CHECK(glow.front() >= 0.5 * most);
		CHECK(decades_per_mm >= 0.5);
		CHECK(decades_per_mm <= 1.5);
		// and it reaches past the sheet's light into the air
		CHECK(one > fall_to(mantle, 0.01));
	}
}
