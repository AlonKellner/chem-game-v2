// (Stage 721, GAME_SPEC §12.5 A mouth's gas) A heavy gas that lands on the bench spreads over it as a gravity current.
#include "doctest/doctest.h"

#include "lab/plume.hpp"
#include "lab/shimmer.hpp"

#include <cmath>

using namespace lab;

TEST_CASE("measured: a heavy gas spreads over the bench as Britter's steady source, its radius 0.84 (g' Q)^(1/4) t^(3/4) (Stage 721)") {
	// a steady source on a horizontal surface, as Britter's (its volume flux Q, its reduced gravity g'), stepped at a
	// frame's 1/60 s from as wide as a beaker's foot; read while its front is faster than the room's draughts
	const double g = plume::constants().g;
	for (const double q : { 1e-4, 4e-4, 1e-3 }) {
		for (const double delta : { -0.1, -0.5 }) {
			shimmer::Pool pool;
			const shimmer::Landing l{ q, delta, 0.005, 1.0 };
			double t = 0.0;
			const double gq = g * -delta * q;
			const double until = 0.6; // (s)
			while (t < until - 1e-9) {
				shimmer::spread(pool, l, 1.0 / 60.0);
				t += 1.0 / 60.0;
			}
			const double britter = shimmer::constants().britter * std::pow(gq, 0.25) * std::pow(t, 0.75);
			const double front = shimmer::front_froude() * std::sqrt(pool.weight / (3.14159265358979323846 * pool.radius_m * pool.radius_m));
			MESSAGE("Q " << q << " m3/s, delta " << delta << ": radius " << pool.radius_m << " m at " << t << " s, Britter's " << britter << " m; its front " << front << " m/s");
			CHECK(front > shimmer::constants().draught_m_s);
			CHECK(pool.radius_m == doctest::Approx(britter).epsilon(0.03));
			CHECK(pool.volume_m3 == doctest::Approx(q * t).epsilon(1e-9));
		}
	}
}

TEST_CASE("a heavy gas's layer: what lands weighs what left, it spreads on once its source stops, the room's draughts mix it away, and nothing in it steps (Stage 721)") {
	// what lands weighs what its mouth sent
	shimmer::Mouth m;
	m.heavy_kg_s = 2e-4;
	m.index_m3_s = 4e-6;
	m.index = 1.5e-4;
	m.delta = -0.4;
	m.radius_m = 0.03;
	const shimmer::Wall beaker{ 0.09, 0.035, 0.035, 0.035, 293.15, 0.0 };
	const plume::Constants &pc = plume::constants();
	const double rho = 101325.0 / (pc.r_air * 293.15);
	for (const double fall : { 0.0, 0.05, 0.2 }) {
		const shimmer::Landing l = shimmer::landing_of(beaker, 293.15, m, fall);
		REQUIRE(l.q_m3_s > 0.0);
		CHECK(l.delta < 0.0);
		CHECK(l.q_m3_s * rho * -l.delta == doctest::Approx(m.heavy_kg_s).epsilon(1e-9));
		CHECK(l.shown > 0.0);
		CHECK(l.shown <= 1.0);
	}
	// a light gas lands nowhere
	shimmer::Mouth light = m;
	light.heavy_kg_s = -2e-4;
	CHECK(shimmer::landing_of(beaker, 293.15, light, 0.0).q_m3_s == 0.0);
	// poured for a few seconds, then left: it spreads on, slower, then is mixed away; its radius and its column
	// (deficit times depth times radius: what a line of sight across it meets) never step from one frame to the next,
	// its source as the screen settles it (cloud::SETTLE_S: here eased in and out over it)
	shimmer::Pool pool;
	const shimmer::Landing l = shimmer::landing_of(beaker, 293.15, m, 0.0);
	double r_then = 0.0, col_then = 0.0, most_col = 0.0, most_step = 0.0;
	int frames = 0;
	const int settle = 84, poured = 240;
	for (int f = 0; f < 60 * 600 && (f < poured + settle || pool.any()); ++f, ++frames) {
		const double share = f < settle ? f / static_cast<double>(settle) : f < poured ? 1.0 : std::max(0.0, 1.0 - (f - poured) / static_cast<double>(settle));
		shimmer::Landing now = l;
		now.q_m3_s *= share;
		shimmer::spread(pool, share > 0.0 ? now : shimmer::Landing{}, 1.0 / 60.0);
		const double col = pool.any() ? -pool.delta() * pool.depth_m() * pool.radius_m : 0.0;
		if (f > 0) {
			if (pool.any()) {
				CHECK(pool.radius_m >= r_then - 1e-12);
			}
			most_step = std::max(most_step, std::abs(col - col_then));
		}
		most_col = std::max(most_col, col);
		r_then = pool.radius_m;
		col_then = col;
	}
	MESSAGE("poured 4 s: gone after " << frames / 60.0 << " s; its column's most " << most_col << ", its largest step a frame " << most_step);
	CHECK_FALSE(pool.any());
	CHECK(frames < 60 * 600);
	CHECK(most_step < 0.05 * most_col);
	// a long frame (the clock run fast) lands what as many short ones do
	shimmer::Pool fast, slow;
	shimmer::spread(fast, l, 0.5);
	for (int f = 0; f < 30; ++f) {
		shimmer::spread(slow, l, 0.5 / 30.0);
	}
	CHECK(fast.volume_m3 == doctest::Approx(slow.volume_m3).epsilon(1e-9));
	CHECK(fast.radius_m == doctest::Approx(slow.radius_m).epsilon(0.05));
}
