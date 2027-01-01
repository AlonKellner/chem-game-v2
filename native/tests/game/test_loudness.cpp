// The tests' own loudness (loudness_iso532.hpp; GAME_SPEC §13.22, Stage 1810), held to ISO 532-1:2017's definition of a sone and to
// what MoSQITo 1.2.1, which is checked against the standard's own signals, gives for the same sounds (read 2027-01-01).
#include "loudness_iso532.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <vector>

static double most(double (*pa)(double)) {
	std::vector<double> x(48000);
	for (size_t n = 0; n < x.size(); ++n) {
		x[n] = pa(static_cast<double>(n) / 48000.0);
	}
	const std::vector<double> n = iso532::loudness(x);
	return *std::max_element(n.begin(), n.end());
}

constexpr double TURN = 6.283185307179586;

TEST_CASE("loudness: 1 kHz at 40 dB is 1 sone, 60 dB 4 and 80 dB 16; a ring and a click are as the published method has them (Stage 1810)") {
	CHECK(most([](double t) { return 2e-3 * std::sqrt(2.0) * std::sin(TURN * 1000.0 * t); }) == doctest::Approx(1.0).epsilon(0.01));
	CHECK(most([](double t) { return 2e-2 * std::sqrt(2.0) * std::sin(TURN * 1000.0 * t); }) == doctest::Approx(4.019).epsilon(0.01));
	CHECK(most([](double t) { return 2e-1 * std::sqrt(2.0) * std::sin(TURN * 1000.0 * t); }) == doctest::Approx(16.27).epsilon(0.01));
	CHECK(most([](double t) { return t <= 0.1 ? 0.0 : 0.5 * std::exp(-(t - 0.1) * 40.0) * std::sin(TURN * 2700.0 * t) + 0.3 * std::exp(-(t - 0.1) * 9.0) * std::sin(TURN * 6100.0 * t); }) ==
	      doctest::Approx(22.78).epsilon(0.01));
	CHECK(most([](double t) { return t > 0.1 && t < 0.1003 ? 1.0 : 0.0; }) == doctest::Approx(15.13).epsilon(0.01));
}
