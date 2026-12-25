// Stage 1293: a flame's fifth column, what glows by heat in the burner's stream (GAME_SPEC §12.5 "A flame's fields";
// docs/TDD_1293_SALT_GLOW.md). One law for what emits by heat: its density times the Boltzmann factor of its light at the
// gas's temperature (the soot's at 0.6 um, as before; the burner's stream's, which carries a salt, at 589 nm); its side
// as real salt flames are photographed to fall (data/flame.json "salt_edge": 0.8 decades a millimetre), the log10's
// least-squares slope between 3 % and 60 % of its row's most, held within a fifth (0.64 to 0.96). The limits were set
// before any number was read.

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

// the log10's least-squares slope of a row's side, outward from its most, between 3 % and 60 % of it (decades a mm)
double side_fall(const std::vector<double> &row) {
	const auto top = std::max_element(row.begin(), row.end());
	double n = 0.0, mx = 0.0, my = 0.0, sxy = 0.0, sxx = 0.0;
	std::vector<std::pair<double, double>> pts;
	for (auto it = top; it != row.end() && *it >= 0.03 * *top; ++it) {
		if (*it <= 0.6 * *top) {
			pts.emplace_back(static_cast<double>(it - row.begin()) * 5e-2, std::log10(*it));
		}
	}
	for (const auto &[x, y] : pts) {
		n += 1.0;
		mx += x;
		my += y;
	}
	if (n < 4.0) {
		return 0.0;
	}
	mx /= n;
	my /= n;
	for (const auto &[x, y] : pts) {
		sxy += (x - mx) * (y - my);
		sxx += (x - mx) * (x - mx);
	}
	return -sxy / sxx;
}

} // namespace

TEST_CASE("flame glow: a Bunsen's burner stream glows where it is hot, inside the mantle's sheet too, and its light falls into the air at its side 0.8 decades a millimetre as photographed (0.64 to 0.96) at mid-height (Stage 1293)") {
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
		const double decades_per_mm = side_fall(glow);
		MESSAGE("open " << open << ", " << over * 1e3 << " mm over the burner: the glow's column on the axis " << glow.front() / most << " of its most; 10 % at " << ten * 1e3 << " mm, 1 % at " << one * 1e3
						<< " mm (" << decades_per_mm << " decades a mm); the mantle's 10 % at " << fall_to(mantle, 0.1) * 1e3 << " mm, 1 % at " << fall_to(mantle, 0.01) * 1e3 << " mm");
		// what is inside the sheet is hot and of the burner's stream: it glows (the mantle's own light is the sheet's)
		CHECK(glow.front() >= 0.5 * most);
		CHECK(decades_per_mm >= 0.64);
		CHECK(decades_per_mm <= 0.96);
		// and it reaches past the sheet's light into the air
		CHECK(one > fall_to(mantle, 0.01));
	}
}
