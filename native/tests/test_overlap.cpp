// (Stage 1045, GAME_SPEC §7 "Reactions on an overlap") two reactants that lie apart react where their front overlaps them
#include <doctest/doctest.h>

#include "chem/overlap.hpp"

#include <algorithm>
#include <cmath>

using namespace chem;

namespace {

// A of 1 over B of b0, each layer one deep, D of B 1 and of A da, for END: as the engine steps them, each layer reacting at
// its mean by the overlap's share (`mixed`: at its mean alone, as before the stage), then 909's flux. What reacted per area
constexpr double END = 0.0025;
double two_layers(double b0, double da, double k, int steps, bool mixed) {
	double a[2] = { 1.0, 0.0 }, b[2] = { 0.0, b0 }, x[2] = { 0.0, 0.0 }, all = 0.0;
	const double dt = END / steps;
	for (int i = 0; i < steps; ++i) {
		const double age = i * dt;
		Overlap o{ .age = age, .reach = 1.0, .upper = 1.0, .lower = 1.0, .d_a = da, .d_b = 1.0, .nu_a = 1.0, .nu_b = 1.0,
			.a_upper = a[0], .a_lower = a[1], .b_upper = b[0], .b_lower = b[1], .reacted_upper = x[0], .reacted_lower = x[1] };
		const OverlapRead read = mixed ? OverlapRead{} : read_overlap(o);
		for (int l = 0; l < 2; ++l) {
			const double share = l == 0 ? read.upper : read.lower, front = l == 0 ? read.front_upper : read.front_lower;
			const double by_a = a[l] * -std::expm1(-k * b[l] * share * dt), by_b = b[l] * -std::expm1(-k * a[l] * share * dt);
			const double r = std::min(by_a, by_b);
			a[l] -= r;
			b[l] -= r;
			all += r;
			x[l] += r * front;
		}
		const double grown = std::sqrt(age + dt) - std::sqrt(age);
		const double ja = (a[0] - a[1]) * std::sqrt(da / 3.14159265358979) * grown, jb = (b[1] - b[0]) * std::sqrt(1.0 / 3.14159265358979) * grown;
		a[0] -= ja;
		a[1] += ja;
		b[1] -= jb;
		b[0] += jb;
	}
	return all;
}

// tools/research/overlap_reference.cpp, `reference`: the reaction and diffusion on a fine graded grid (halved it moves by 0.01 %)
struct Row {
	double b0, da, tau, reacted; // tau = k (the greater concentration) END
};
constexpr Row ROWS[] = {
	{ 1, 1, 0.01, 0.00026489 },
	{ 1, 1, 0.1, 0.0025569 },
	{ 1, 1, 1, 0.018825 },
	{ 1, 1, 10, 0.047261 },
	{ 1, 1, 100, 0.054567 },
	{ 1, 1, 1000, 0.056023 },
	{ 1, 3, 0.01, 0.00037459 },
	{ 1, 3, 0.1, 0.0036137 },
	{ 1, 3, 1, 0.026501 },
	{ 1, 3, 10, 0.066119 },
	{ 1, 3, 100, 0.075934 },
	{ 1, 3, 1000, 0.077785 },
	{ 10, 1, 0.01, 0.00026537 },
	{ 10, 1, 0.1, 0.0026022 },
	{ 10, 1, 1, 0.021728 },
	{ 10, 1, 10, 0.080324 },
	{ 10, 1, 100, 0.11612 },
	{ 10, 1, 1000, 0.12487 },
	{ 10, 3, 0.01, 0.00037514 },
	{ 10, 3, 0.1, 0.0036662 },
	{ 10, 3, 1, 0.029731 },
	{ 10, 3, 10, 0.099755 },
	{ 10, 3, 100, 0.14138 },
	{ 10, 3, 1000, 0.15331 },
};

} // namespace

TEST_CASE("overlap: what a front between two layers reacts is the fine grid's within 15 %, and two mixed layers' is not (Stage 1045)") {
	double worst = 0.0, worst_mixed = 0.0;
	for (const Row &row : ROWS) {
		const double k = row.tau / (END * std::max(1.0, row.b0));
		const double off = two_layers(row.b0, row.da, k, 2000, false) / row.reacted - 1.0;
		CAPTURE(row.b0);
		CAPTURE(row.da);
		CAPTURE(row.tau);
		CAPTURE(off);
		CHECK(std::fabs(off) < 0.15);
		worst = std::max(worst, std::fabs(off));
		worst_mixed = std::max(worst_mixed, std::fabs(two_layers(row.b0, row.da, k, 2000, true) / row.reacted - 1.0));
	}
	MESSAGE("off by at most " << worst << ", mixed by " << worst_mixed);
	CHECK(worst_mixed > 0.3); // (the test can tell the two apart)
}
