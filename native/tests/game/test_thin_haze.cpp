// A haze's light by two fluxes (Stage 457, GAME_SPEC §12.2, docs/TDD_457_THIN_HAZE.md): the per-pixel source's
// `diffused`, held to its limits and to a Monte Carlo of the same slab.
#include "lab/optics_scene.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {

// A slab of optical depth `tau` whose grains scatter isotropically with albedo `albedo`, lit by the room (1) from
// both sides, seen along its normal: what reaches the eye besides what comes straight through (e^-tau), traced back
// from the eye (each meeting keeps `albedo` of the weight, a new way at random; out of either face, the room's light).
double slab(double tau, double albedo, int paths) {
	uint64_t state = 0x9E3779B97F4A7C15ull; // (the same paths at every albedo: its bisection is monotone)
	const auto uniform = [&]() {
		state ^= state << 13;
		state ^= state >> 7;
		state ^= state << 17;
		return (static_cast<double>(state >> 11) + 0.5) / 9007199254740992.0;
	};
	double sum = 0.0;
	for (int p = 0; p < paths; ++p) {
		double z = 0.0, mu = 1.0, w = 1.0; // (depth into it, the way's cosine)
		bool scattered = false;
		for (int k = 0; k < 10000; ++k) {
			const double step = -std::log(uniform());
			z += mu * step;
			if (z < 0.0 || z > tau) {
				sum += scattered ? w : 0.0;
				break;
			}
			w *= albedo;
			scattered = true;
			mu = 2.0 * uniform() - 1.0;
			if (w < 1e-6) {
				break;
			}
		}
	}
	return sum / paths;
}

} // namespace

TEST_CASE("thin haze: two fluxes are a deep haze's row, a white haze's all sent on, a thin haze paler than its row (Stage 457)") {
	for (const double r : { 0.05, 0.3, 0.7, 0.95 }) {
		CAPTURE(r);
		// (deep: R∞, as Stage 45's; a pale haze at the deepest a haze holds, tau 16, still passes some of the room's light
		// from behind, as a sheet of paper does)
		CHECK(lab::optics_diffused(1.0 - 1e-7, r) >= r - 1e-6);
		CHECK(lab::optics_diffused(1.0 - 1e-7, r) <= r + (r < 0.5 ? 1e-6 : 0.04));
		CHECK(lab::optics_diffused(0.0, r) == 0.0);
		const double h = 0.1;
		CHECK(lab::optics_diffused(h, r) > r * h); // (thin: its grains' own light, paler than a deep heap's)
		CHECK(lab::optics_diffused(h, r) <= h);
		const double s = (1.0 - r) / (1.0 + r);
		CHECK(lab::optics_diffused(1e-4, r) == doctest::Approx(1e-4 * (1.0 - s * s)).epsilon(1e-3)); // (thin: what it does not take in)
		double was = 0.0;
		for (double haze = 0.01; haze < 1.0; haze += 0.01) {
			const double now = lab::optics_diffused(haze, r);
			CHECK(now <= haze + 1e-7); // (never more than the room's light it meets)
			CHECK(std::fabs(now - was) < 0.05); // (smooth in its depth: no snap where a branch is taken)
			was = now;
		}
	}
	for (const double haze : { 0.01, 0.3, 0.9 }) {
		CHECK(lab::optics_diffused(haze, 1.0) == doctest::Approx(haze).epsilon(1e-5)); // (a white haze in a uniform room: not seen)
	}
}

TEST_CASE("thin haze: two fluxes against a Monte Carlo of the same slab, lit by the room from both sides and seen along its normal (Stage 457)") {
	// (the slab's grains scatter isotropically, their albedo the one whose deep slab sends r along the normal: Kubelka
	// and Munk's two fluxes are diffuse ones, the eye's ray one way; a half-deep slab sends more than a deep one, in
	// both, light from behind scattered on. Within an eighth of the room's light, nearer where the slab is thin)
	double worst = 0.0;
	for (const double r : { 0.1, 0.4, 0.8 }) {
		double lo = 0.0, hi = 1.0;
		for (int k = 0; k < 16; ++k) {
			const double mid = 0.5 * (lo + hi);
			(slab(30.0, mid, 20000) < r ? lo : hi) = mid;
		}
		const double albedo = 0.5 * (lo + hi);
		for (const double tau : { 0.1, 0.5, 1.0, 2.0, 5.0 }) {
			const double haze = 1.0 - std::exp(-tau);
			const double mc = slab(tau, albedo, 100000), km = lab::optics_diffused(haze, r);
			CAPTURE(r);
			CAPTURE(albedo);
			CAPTURE(tau);
			CAPTURE(mc);
			CAPTURE(km);
			CHECK(std::fabs(km - mc) < 0.125);
			if (tau <= 0.5) {
				CHECK(std::fabs(km - mc) < 0.04);
			}
			CHECK(std::fabs(km - mc) < std::fabs(r * haze - mc) + 0.01); // (nearer than Stage 45's r haze, or as near)
			worst = std::max(worst, std::fabs(km - mc));
		}
	}
	MESSAGE("two fluxes from the Monte Carlo: at most " << worst << " of the room's light");
}
