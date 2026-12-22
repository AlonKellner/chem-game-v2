// A drop's plume solved (GAME_SPEC §13.4; Stage 716): its share bands, its liquid conserved, its symmetry, its sinking
#include "lab/drop_plume.hpp"

#include <doctest/doctest.h>

#include <cmath>

using namespace lab::drop_plume;

namespace {

// a small, quick solve: 3 cells a radius, half a second
Options quick(int threads = 0) {
	Options o;
	o.cells_per_radius = 3;
	o.box_radii = 4.0;
	o.most_radii = 12.0;
	o.frame_s = 0.1;
	o.end_s = 0.5;
	o.threads = threads;
	return o;
}

// the depth (m) of the middle of what a frame's columns hold of the drop's liquid (each band at its knot's share)
double middle_depth(const Frames &f, size_t age) {
	double sum = 0.0, held = 0.0;
	for (int z = 0; z < f.grid_z; ++z) {
		for (int x = 0; x < f.grid_x; ++x) {
			for (int b = 0; b < BANDS; ++b) {
				const double m = static_cast<double>(f.at(age, x, z, b)) * KNOTS[static_cast<size_t>(b)];
				sum += m * (z + 0.5);
				held += m;
			}
		}
	}
	return held > 0.0 ? sum / held * f.height_m / f.grid_z : 0.0;
}

} // namespace

TEST_CASE("drop plume: a share's band weights are hats in its log between the knots, one in all, and under the last its share of it (Stage 716)") {
	for (double s = 0.0156; s <= 1.0; s *= 1.07) {
		const auto w = weights(s);
		double sum = 0.0;
		for (double x : w) {
			CHECK(x >= 0.0);
			sum += x;
		}
		if (s >= KNOTS[BANDS - 1]) {
			CHECK(sum == doctest::Approx(1.0).epsilon(1e-12));
		}
	}
	for (size_t b = 0; b < BANDS; ++b) {
		CHECK(weights(KNOTS[b])[b] == doctest::Approx(1.0));
	}
	CHECK(weights(KNOTS[BANDS - 1] / 2)[BANDS - 1] == doctest::Approx(0.5));
	CHECK(weights(0.0)[BANDS - 1] == 0.0);
	// continuous across a knot
	const double k = KNOTS[1];
	for (size_t b = 0; b < BANDS; ++b) {
		CHECK(std::fabs(weights(k * (1 + 1e-9))[b] - weights(k * (1 - 1e-9))[b]) < 1e-6);
	}
}

TEST_CASE("drop plume: a dense drop's liquid sinks as a ring about its axis, every bit of it kept, the same bits on any threads; a light one stays up (Stage 716)") {
	Drop d;
	d.ring_m_s = 0.02;
	const Frames f = solve(d, quick());
	REQUIRE(f.frames.size() == 6);
	// its liquid: the drop's whole volume, at every age (carried in flux form, none made or lost)
	const double volume = 4.0 / 3.0 * 3.141592653589793 * std::pow(d.radius_m, 3);
	CHECK(f.held.front() == doctest::Approx(volume).epsilon(0.1));
	for (double h : f.held) {
		CHECK(h == doctest::Approx(f.held.front()).epsilon(1e-9));
	}
	// what a view through it sees holds it too: each column's band lengths times their knots' shares, over the half
	// width's strips (each its width, both sides), the drop's volume within its grid's resolution
	double seen = 0.0;
	for (int z = 0; z < f.grid_z; ++z) {
		for (int x = 0; x < f.grid_x; ++x) {
			for (int b = 0; b < BANDS; ++b) {
				seen += static_cast<double>(f.at(0, x, z, b)) * KNOTS[static_cast<size_t>(b)];
			}
		}
	}
	seen *= 2.0 * (f.half_width_m / f.grid_x) * (f.height_m / f.grid_z);
	MESSAGE("its volume " << volume * 1e9 << " uL, held " << f.held.front() * 1e9 << ", seen through it " << seen * 1e9);
	CHECK(seen == doctest::Approx(f.held.front()).epsilon(0.15));
	// it sinks: its middle deeper at each age
	for (size_t a = 1; a < f.frames.size(); ++a) {
		CHECK(middle_depth(f, a) > middle_depth(f, a - 1));
	}
	MESSAGE("its middle " << middle_depth(f, 0) * 1e3 << " mm down at landing, " << middle_depth(f, 5) * 1e3 << " mm half a second on");
	// one thread or three: the same frames, to the bit
	const Frames one = solve(d, quick(1)), three = solve(d, quick(3));
	CHECK(one.frames == three.frames);
	// a light drop stays up
	Drop light = d;
	light.reduced_gravity = -0.044;
	light.ring_m_s = 0.0;
	const Frames up = solve(light, quick());
	CHECK(middle_depth(up, 5) <= middle_depth(up, 0) + 1e-4);
}
