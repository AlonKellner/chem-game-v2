// What several gases carry off a solid together (GAME_SPEC §7 Surface law, Stage 1364; docs/TDD_1364_SAL_AMMONIAC_HEATED.md)
#include "chem/sim.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cmath>

using namespace chem;

TEST_CASE("spreading: one gas by the several gases' sum is its closed form, 2 D (c_eq - c) / d, leaving and settling (Stage 1364)") {
	const double d = 3e-4, diffusion = 8e-6;
	for (const double c : { 0.0, 0.002, 0.05 }) {
		const double c_eq = 0.017, from = c > 0.0 ? c : 1e-12;
		const std::array<SpreadingGas, 1> gas{ { { 1, diffusion, c, from } } };
		const double closed = 2.0 * diffusion * std::fabs(c_eq - c) / d;
		CHECK(spreading_rate(gas, d, std::log(c_eq / from)) == doctest::Approx(closed).scale(0.0).epsilon(1e-10));
	}
}

TEST_CASE("spreading: two gases stand at the surface together at the equilibrium, and one there already holds the other back (Stage 1364)") {
	const double d = 3e-4, k = 4.0e-4; // (mol/m^3)^2
	const auto rate = [&](double d1, double d2, double c1, double c2) {
		const double f1 = c1 > 0.0 ? c1 : 1e-12, f2 = c2 > 0.0 ? c2 : 1e-12;
		return spreading_rate(std::array<SpreadingGas, 2>{ { { 1, d1, c1, f1 }, { 1, d2, c2, f2 } } }, d, std::log(k / (f1 * f2)));
	};
	// none of either about: (J d / 2)^2 / (D1 D2) = K, so J = 2 sqrt(D1 D2 K) / d
	CHECK(rate(2e-5, 2e-5, 0.0, 0.0) == doctest::Approx(2.0 * 2e-5 * 0.02 / d).scale(0.0).epsilon(1e-10));
	CHECK(rate(2.4e-5, 1.6e-5, 0.0, 0.0) == doctest::Approx(2.0 * std::sqrt(2.4e-5 * 1.6e-5 * k) / d).scale(0.0).epsilon(1e-10));
	// one of them about already: the quadratic's root, x (0.05 + x) = K for one D
	const double x = 0.5 * (-0.05 + std::sqrt(0.05 * 0.05 + 4.0 * k));
	CHECK(rate(2e-5, 2e-5, 0.05, 0.0) == doctest::Approx(2.0 * 2e-5 * x / d).scale(0.0).epsilon(1e-10));
	CHECK(rate(2e-5, 2e-5, 0.05, 0.0) < rate(2e-5, 2e-5, 0.0, 0.0));
	// more than the equilibrium holds: they settle, (0.05 - x)(0.03 - x) = K, the same size either way round
	const double y = 0.5 * (0.08 - std::sqrt(0.08 * 0.08 - 4.0 * (0.05 * 0.03 - k)));
	CHECK(rate(2e-5, 2e-5, 0.05, 0.03) == doctest::Approx(2.0 * 2e-5 * y / d).scale(0.0).epsilon(1e-10));
	CHECK(rate(2e-5, 2e-5, 0.03, 0.05) == doctest::Approx(rate(2e-5, 2e-5, 0.05, 0.03)).scale(0.0).epsilon(1e-10));
}
