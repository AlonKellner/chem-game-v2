// The pour bar's two pure laws, tested as properties (Stage 1709, GAME_SPEC §18 BM1): the ease after a crossing and the stops a pointer height
// is read against. Seeded random runs, the line's own rules checked on every frame.
#include "lab/bar_ease.hpp"
#include "lab/bar_stops.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <random>
#include <string>
#include <vector>

namespace {

constexpr double EASE_S = 0.25;

// one random run of the ease; `broken` puts back a fault of the reviews' (1: g0 never reset between crossings, 2: the step may pass the target)
std::string run_ease(unsigned seed, int broken) {
	std::mt19937 rng(seed);
	const auto u = [&](double a, double b) { return std::uniform_real_distribution<double>(a, b)(rng); };
	double shown = 500.0, target = 500.0;
	lab::BarEase st;
	double g0_kept = 0.0, widest = 0.0; // (widest: the largest gap since the crossing)
	for (int k = 0; k < 400; ++k) {
		if (k % 97 == 0 || (rng() % 60) == 0) { // (a crossing, also in mid-ease: a fresh state)
			target = shown + (rng() % 2 ? 1.0 : -1.0) * u(0.5, 300.0);
			st = lab::BarEase{ true, broken == 1 ? g0_kept : 0.0, 0.0 };
			widest = 0.0;
		}
		const double dt = u(1.0 / 144.0, 0.1);
		const double move = (rng() % 3 == 0) ? 0.0 : u(-3.0, 3.0);
		const bool may = (rng() % 4) != 0;
		const double was_gap = target - shown;
		target += move;
		const double follow = move;
		widest = std::max(widest, std::fabs(target - shown));
		lab::BarEaseOut out = lab::ease_bar(shown, target, follow, may, dt, st, EASE_S);
		double next = out.shown;
		if (broken == 2 && st.on && out.state.on == false && std::fabs(target - shown) > 1e-3) {
			next = target + (target > shown ? 5.0 : -5.0); // (past the target)
		}
		const double gap_after = target - next;
		if (st.on && was_gap * (target - shown) > 0.0 && gap_after * (target - shown) < -1e-4) {
			return "the line passed its target (seed " + std::to_string(seed) + ", frame " + std::to_string(k) + ")";
		}
		if (st.on && std::fabs(gap_after) > std::fabs(target - shown) + std::fabs(follow) + 1e-4 && gap_after * (target - shown) >= 0.0) {
			return "the line moved away from its target on its own (seed " + std::to_string(seed) + ", frame " + std::to_string(k) + ")";
		}
		if (st.on && out.state.on && out.state.g0 > widest + 1e-6) {
			return "the ease closes a gap it never had: a crossing's state was kept (seed " + std::to_string(seed) + ", frame " + std::to_string(k) + ")";
		}
		if (st.on && may && out.state.on) {
			const double limit = out.state.g0 * dt / EASE_S + std::fabs(follow) + 1e-4;
			if (std::fabs(next - shown) > limit) {
				return "the line closed faster than g0 x dt / 0.25 s plus the target's move (seed " + std::to_string(seed) + ", frame " + std::to_string(k) + ")";
			}
		}
		if (broken == 1) {
			g0_kept = out.state.g0;
		}
		shown = next;
		st = out.state;
	}
	return "";
}

} // namespace

TEST_CASE("bar ease: a few thousand seeded runs - never past the target, never away on its own, no faster than g0 x dt / 0.25 s plus the target's move (Stage 1709)") {
	for (unsigned seed = 1; seed <= 3000; ++seed) {
		const std::string why = run_ease(seed, 0);
		REQUIRE_MESSAGE(why.empty(), why);
	}
}

TEST_CASE("bar ease: a still target with the pointer going its way arrives within 0.25 s of closing, from every gap and every frame time (Stage 1709)") {
	std::mt19937 rng(7);
	for (int run = 0; run < 2000; ++run) {
		const double gap = std::uniform_real_distribution<double>(0.5, 300.0)(rng) * (rng() % 2 ? 1.0 : -1.0);
		double shown = 400.0;
		const double target = shown + gap;
		lab::BarEase st{ true, 0.0, 0.0 };
		double t = 0.0;
		bool arrived = false;
		for (int k = 0; k < 400 && !arrived; ++k) {
			const double dt = std::uniform_real_distribution<double>(1.0 / 144.0, 0.1)(rng);
			const lab::BarEaseOut out = lab::ease_bar(shown, target, 0.0, true, dt, st, EASE_S);
			shown = out.shown;
			st = out.state;
			t += dt;
			arrived = !st.on;
		}
		REQUIRE_MESSAGE(arrived, "the line arrived, from a gap of " << gap);
		CHECK_MESSAGE(t <= EASE_S + 0.1 + 1e-9, "after 0.25 s of closing (the last frame may overrun by its own length): " << t << " s from " << gap);
		CHECK(shown == doctest::Approx(target));
	}
}

TEST_CASE("bar ease: the self-check - with a crossing's state kept (the fault of round 1) or the step let pass the target (round 3) the property fails (Stage 1709)") {
	bool kept_fails = false, passes_fails = false;
	for (unsigned seed = 1; seed <= 3000 && !(kept_fails && passes_fails); ++seed) {
		kept_fails = kept_fails || !run_ease(seed, 1).empty();
		passes_fails = passes_fails || !run_ease(seed, 2).empty();
	}
	CHECK(kept_fails);
	CHECK(passes_fails);
}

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
