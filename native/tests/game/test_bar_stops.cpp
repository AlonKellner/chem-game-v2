// The pour bar's pure law, tested as a property (Stage 1709, GAME_SPEC §18 BM1): the stops a pointer height is read against. Seeded random runs, the line's own rules checked on every frame.
#include "lab/bar_stops.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <random>
#include <string>
#include <vector>

namespace {

// a bar of 300 px, 0 mL at the foot (y 1000) up to `most` mL at y 700, the vessel holding `held` mL, marks every 10 mL
std::string run_stops(unsigned seed, bool drop_ends) {
	std::mt19937 rng(seed);
	const auto u = [&](double a, double b) { return std::uniform_real_distribution<double>(a, b)(rng); };
	const double most = u(1.0, 500.0);
	const int kind = static_cast<int>(rng() % 4);
	const double held = kind == 0 ? 0.0 : kind == 1 ? most : kind == 2 ? u(0.01, 0.2) : u(0.0, most);
	const double span = (rng() % 3 == 0) ? u(0.1, 1.5) : u(1.5, 300.0); // (the bar's pixels from foot to top: a vessel that holds almost nothing is under a pixel)
	const auto y_on = [&](double ml) { return static_cast<float>(1000.0 - span * ml / most); };
	std::vector<double> all{ 0.0, most }, layers;
	for (double m = 10.0; m < most; m += 10.0) {
		all.push_back(m);
	}
	const int nl = static_cast<int>(rng() % 4);
	for (int i = 0; i < nl; ++i) {
		const double b = u(0.0, held);
		if (b > 1e-9 && b < most - 1e-9) {
			layers.push_back(b);
			all.push_back(b);
		}
	}
	std::sort(all.begin(), all.end());
	const double top = held;
	if (top > 1e-9 && top < most - 1e-9) {
		all.push_back(top);
	}
	std::sort(all.begin(), all.end());
	const double top_used = std::max(top, 0.0);
	double prev = -1.0;
	for (float y = 1028.0f; y >= 672.0f; y -= 0.25f) {
		const double ml = lab::read_bar_stops(-1.0, all, layers, most, y_on, y, 6.0f, 15.0f);
		const double line = ml < 0.0 ? std::clamp(1000.0 - y, 0.0, span) * most / span : ml; // (in no window the pointer's own height)
		if (prev > line + 1e-9) {
			return "the line is not monotone in the pointer's height (seed " + std::to_string(seed) + ", y " + std::to_string(y) + ")";
		}
		prev = line;
	}
	// the ends are reachable: the pointer on the foot reads 0, on the bar's top reads `most`
	if (!drop_ends) {
		if (lab::read_bar_stops(-1.0, all, layers, most, y_on, 1000.0f, 6.0f, 15.0f) != 0.0) {
			return "the foot is not reachable (seed " + std::to_string(seed) + ")";
		}
		if (lab::read_bar_stops(-1.0, all, layers, most, y_on, y_on(most), 6.0f, 15.0f) != most) {
			return "the top is not reachable (seed " + std::to_string(seed) + ")";
		}
		if (top_used > 1e-9 && top_used < most - 1e-9) { // (the pointer on the top of what it holds reads within a pixel of it: its own height, or the stop that took it in)
			const double got = lab::read_bar_stops(-1.0, all, layers, most, y_on, y_on(top_used), 6.0f, 15.0f);
			const double line = got < 0.0 ? top_used : got;
			if (std::fabs(y_on(line) - y_on(top_used)) > 15.0) {
				return "the top of what the vessel holds is not reachable (seed " + std::to_string(seed) + ")";
			}
		}
	}
	return "";
}

} // namespace

TEST_CASE("bar stops: over random holdings (empty to full, films, nearly empty) the ends are always reachable and the line is monotone over the bar and 28 px beyond each end (Stage 1709)") {
	for (unsigned seed = 1; seed <= 3000; ++seed) {
		const std::string why = run_stops(seed, false);
		REQUIRE_MESSAGE(why.empty(), why);
	}
}

TEST_CASE("bar stops: a pour's line over a bed is monotone in the pointer's height - a film of 0.01 to 0.15 mL over the bed's top, the bed's drop added (Stages 1709, 1724)") {
	std::mt19937 rng(11);
	for (int run = 0; run < 3000; ++run) {
		const double edge = std::uniform_real_distribution<double>(0.1, 5.0)(rng), film = std::uniform_real_distribution<double>(0.01, 0.15)(rng);
		const double most = edge + film + (rng() % 2 ? 0.0 : 3.0), near = 0.05;
		double prev = -1.0;
		for (double e = 0.0; e <= most + 1e-9; e += film / 40.0) { // (the pointer goes up the bar: the volume it reads grows)
			const double line = lab::bed_top_target(std::min(e, most), edge, near, most);
			REQUIRE_MESSAGE(line >= prev - 1e-12, "the line turned back at " << e << " mL over a bed of " << edge << " (film " << film << ")");
			REQUIRE(line <= most + 1e-12);
			prev = line;
		}
		CHECK(lab::bed_top_target(edge, edge, near, most) == doctest::Approx(std::min(edge + near, most)));
	}
}
