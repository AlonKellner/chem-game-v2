// (Stage 1842) look B's one place: the one corner, and the three reaction colours alike in lightness (OKLCH, within 0.01)
#include "lab/look_b.hpp"

#include <doctest/doctest.h>

#include <cmath>

namespace {
double lin(double c) { return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4); }
// OKLab lightness of 0xRRGGBBAA
double oklch_l(uint32_t rgba) {
	const double r = lin(((rgba >> 24) & 255) / 255.0), g = lin(((rgba >> 16) & 255) / 255.0), b = lin(((rgba >> 8) & 255) / 255.0);
	const double l = std::cbrt(0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b);
	const double m = std::cbrt(0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b);
	const double s = std::cbrt(0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b);
	return 0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s;
}
} // namespace

TEST_CASE("look B: the one corner is 2 px, a quarter of a height where that is less (Stage 1842)") {
	CHECK(lab::look_b::CORNER == doctest::Approx(2.0f));
	CHECK(lab::look_b::corner_of(100.0f) == doctest::Approx(2.0f));
	CHECK(lab::look_b::corner_of(6.0f) == doctest::Approx(1.5f));
}

TEST_CASE("look B: the reactions' exothermic, endothermic and neutral colours are alike in lightness, within 0.01 (Stage 1842)") {
	const double a = oklch_l(lab::look_b::REACTION_EXO), b = oklch_l(lab::look_b::REACTION_ENDO), c = oklch_l(lab::look_b::REACTION_NEUTRAL);
	CHECK(std::fabs(a - b) < 0.01);
	CHECK(std::fabs(a - c) < 0.01);
	CHECK(std::fabs(b - c) < 0.01);
	CHECK(a == doctest::Approx(0.89).epsilon(0.02));
}

TEST_CASE("look B: the icons' four colours differ and each tint is paler than its colour (Stage 1842)") {
	for (int i = 0; i < 4; ++i) {
		CHECK(oklch_l(lab::look_b::ICON_TINT[i]) > oklch_l(lab::look_b::ICON_COLOUR[i]));
		for (int j = i + 1; j < 4; ++j) {
			CHECK(lab::look_b::ICON_COLOUR[i] != lab::look_b::ICON_COLOUR[j]);
		}
	}
}
