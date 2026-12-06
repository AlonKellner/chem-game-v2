// Bubbles as a texture (GAME_SPEC §11, Stage 233): the weight a source's bubbles put on its mean extinction, a closed
// form of the phase and of what the state gives (lab::optics_bubble_weight, the pass's own source).
#include "lab/optics_scene.hpp"
#include <doctest/doctest.h>
#include <algorithm>
#include <string>
#include <cmath>
#include <vector>

namespace {

struct Source {
	double n, chord, r0, u, end, shrink;
};

// the weight's mean over many lanes and the whole period at one height (a low-discrepancy walk over x and t)
double mean_weight(const Source &s, double z, double sigma, int samples) {
	double sum = 0.0;
	for (int i = 0; i < samples; ++i) {
		const double a = std::fmod(0.5 + i * 0.6180339887498949, 1.0), b = std::fmod(0.5 + i * 0.7548776662466927, 1.0);
		sum += lab::optics_bubble_weight(-10.0 + 20.0 * a, z, 64.0 * b, s.n, s.chord, s.r0, s.u, s.end, s.shrink, sigma, 0);
	}
	return sum / samples;
}

// a slot's bubbles: n u times a lane's width (0.5 cm) times the chord times a slot (1/128 s)
double per_slot(const Source &s) {
	return s.n * s.u * 0.5 * s.chord / 128.0;
}

// The most the haze of a grid of points moves at each of a sweep's steps (what the eye sees: 1 - exp(-tau), tau the
// extinction, Q n pi r^2 at the height times the weight, times the chord): no step's more than `ratio` times the steps'
// median (no snap)
void smooth_sweep(const char *what, int steps, auto source_at, double ratio, double most_seen = 0.0) {
	std::vector<double> before, moves;
	for (int k = 0; k <= steps; ++k) {
		const Source s = source_at(k);
		std::vector<double> now;
		for (int i = 0; i < 60; ++i) {
			for (int j = 0; j < 40; ++j) {
				const double x = -2.0 + i * 0.07, z = 0.2 + j * 0.05;
				const double rz = z < s.end ? s.r0 * std::pow(1.0 - z / s.end, 0.5 * s.shrink) : 0.0;
				const double tau = 2.0 * s.n * 3.14159265358979 * rz * rz * s.chord * lab::optics_bubble_weight(x, z, 17.3, s.n, s.chord, s.r0, s.u, s.end, s.shrink, 0.17, 0);
				now.push_back(1.0 - std::exp(-tau));
			}
		}
		if (!before.empty()) {
			double most = 0.0;
			for (size_t p = 0; p < now.size(); ++p) {
				most = std::max(most, std::fabs(now[p] - before[p]));
			}
			moves.push_back(most);
		}
		before = now;
	}
	std::vector<double> sorted = moves;
	std::sort(sorted.begin(), sorted.end());
	const double median = sorted[sorted.size() / 2], largest = sorted.back();
	MESSAGE(std::string(what) << ": a step moves a point's haze by at most " << largest << " (median " << median << ")");
	CHECK_MESSAGE(largest <= std::max(ratio * std::max(median, 1e-3), most_seen), std::string(what) << ": a step " << largest / std::max(median, 1e-3) << " times the median");
}

} // namespace

TEST_CASE("bubbles as a texture: the weight's mean is one, sparse or dense, steam shrinking as it rises or a gas's alike, so the extinction keeps the state's mean (Stage 233)") {
	const double sigma = 0.17; // a pixel at the bench's scale, cm
	const Source sources[] = {
		{ 0.05, 6.0, 0.12, 22.0, 8.0, 0.0 }, // a few: some 0.03 a slot
		{ 1.0, 6.0, 0.12, 22.0, 8.0, 0.0 }, // about one in two slots
		{ 6.0, 6.0, 0.12, 22.0, 8.0, 0.0 }, // three a slot
		{ 20.0, 6.0, 0.12, 22.0, 8.0, 0.0 }, // past the six a slot holds: the rest spread
		{ 1.0, 2.0, 0.02, 4.0, 8.0, 0.0 }, // small and slow, under a pixel
	};
	for (const Source &s : sources) {
		const double m = mean_weight(s, 1.0, sigma, 4000000);
		MESSAGE("a slot's share " << per_slot(s) << ": mean " << m);
		CHECK(std::fabs(m - 1.0) < 0.02);
	}
	// steam's: its radius falls as (1 - z / end)^(shrink / 2); the mean at a height is one there too
	const Source steam{ 2.0, 6.0, 0.12, 22.0, 5.0, 1.5 };
	for (const double z : { 0.5, 2.5, 4.0 }) {
		const double m = mean_weight(steam, z, sigma, 400000);
		MESSAGE("steam at " << z << " cm of 5: mean " << m);
		CHECK(std::fabs(m - 1.0) < 0.02);
	}
	// nothing where there are none: under the source, past the end, no number
	CHECK(lab::optics_bubble_weight(0.3, -0.1, 3.0, 1.0, 6.0, 0.12, 22.0, 8.0, 0.0, sigma, 0) == 1.0);
	CHECK(lab::optics_bubble_weight(0.3, 8.5, 3.0, 1.0, 6.0, 0.12, 22.0, 8.0, 0.0, sigma, 0) == 1.0);
	CHECK(lab::optics_bubble_weight(0.3, 1.0, 3.0, 0.0, 6.0, 0.12, 22.0, 8.0, 0.0, sigma, 0) == 1.0);
}

TEST_CASE("bubbles as a texture: bubbles are there, at their size (a sparse source's weight is far from its mean on a bubble and nothing between), and the period closes (Stage 233)") {
	const Source s{ 0.3, 6.0, 0.12, 22.0, 8.0, 0.0 };
	int on = 0, off = 0;
	double most = 0.0;
	for (int i = 0; i < 4000; ++i) {
		const double x = -5.0 + i * 0.0025;
		const double w = lab::optics_bubble_weight(x, 2.0, 11.0, s.n, s.chord, s.r0, s.u, s.end, s.shrink, 0.02, 0);
		most = std::max(most, w);
		if (w > 2.0) {
			++on;
		} else if (w < 0.05) {
			++off;
		}
		// the period: the same picture a period on
		CHECK(lab::optics_bubble_weight(x, 2.0, 11.0 + 64.0, s.n, s.chord, s.r0, s.u, s.end, s.shrink, 0.02, 0) == doctest::Approx(w));
	}
	MESSAGE("along a row: " << on << " samples on a bubble, " << off << " clear, the most " << most);
	CHECK(on > 0);
	CHECK(off > on);
}

TEST_CASE("bubbles as a texture: a smooth change of rate, size, rise or depth is a smooth change of the weight, with no snap (decision 6; R-LIQ-8's row for the bubbles) (Stage 233)") {
	const Source base{ 1.0, 6.0, 0.12, 22.0, 8.0, 0.0 };
	// a rate rising by 0.2 % a step through three times itself: new bubbles grow from nothing
	smooth_sweep("rate", 550, [&](int k) { Source s = base; s.n = base.n * std::pow(1.002, k); return s; }, 6.0);
	// a falling rate, by 2 % a step to a ten-thousandth of itself: the last bubbles shrink to nothing
	smooth_sweep("rate to nothing", 4600, [&](int k) { Source s = base; s.n = base.n * std::pow(0.998, k); return s; }, 6.0, 0.06);
	smooth_sweep("size", 400, [&](int k) { Source s = base; s.r0 = base.r0 * (1.0 + k / 400.0); return s; }, 6.0);
	smooth_sweep("rise", 400, [&](int k) { Source s = base; s.u = base.u * (1.0 + k / 800.0); return s; }, 6.0);
	smooth_sweep("chord", 400, [&](int k) { Source s = base; s.chord = base.chord * (1.0 - k / 800.0); return s; }, 6.0);
	smooth_sweep("steam's end", 400, [&](int k) { Source s = base; s.end = 3.0 + k / 100.0; s.shrink = 1.5; return s; }, 6.0);
}
