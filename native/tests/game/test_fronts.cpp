// Several grain sizes settling (GAME_SPEC §6, Sizes settling; Stage 513, docs/TDD_513_SIZES_SETTLE.md): the law alone,
// against exact answers.
#include "lab/fronts.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

using namespace lab::fronts;

namespace {

double sum(const std::vector<double> &v) { return std::accumulate(v.begin(), v.end(), 0.0); }

constexpr double PACKING = 0.5;

// a cloud of all of `sizes`, through `height` from the floor, let fall `seconds` in `steps`, as a lab steps it: what is
// held is all it keeps
struct Run {
	double held = 0.0, bed = 0.0, clock = 0.0;
	std::vector<double> of;
};
Run let_go(const std::vector<Size> &sizes, double height, double seconds, int steps, bool hindered = false) {
	Run r;
	for (const Size &s : sizes) {
		r.held += s.m3;
		r.of.push_back(s.m3);
	}
	const auto at = [&](double clock) {
		std::vector<Fallen> f;
		for (const Size &s : sizes) {
			f.push_back(fallen(s, clock));
		}
		return f;
	};
	for (int i = 0; i < steps; ++i) {
		const std::vector<Fallen> was = at(r.clock);
		const std::vector<double> held = held_of(sizes, r.of, r.held);
		std::vector<double> deep;
		for (const Fallen &f : was) {
			deep.push_back(depth_left(f, height - r.bed));
		}
		r.clock += seconds / steps * (hindered ? hindrance(crowding(held, deep)) : 1.0);
		const Settled now = settled(held, was, at(r.clock), height, height, r.bed, PACKING);
		r.of = now.held;
		r.held = sum(now.held);
		r.bed = now.bed;
	}
	return r;
}

} // namespace

TEST_CASE("fronts: two sizes each fall at their own speed, in one step or in a thousand: the coarse gone first, the bed what they leave (Stage 513)") {
	// a millionth of 0.1 each: so thin that their bed hardly rises
	const std::vector<Size> sizes{ { 1e-7, 1e-3, 1e-3 }, { 1e-7, 1e-5, 1e-5 } };
	for (const int steps : { 1, 1000 }) {
		for (const double t : { 10.0, 50.0, 99.0, 150.0, 5000.0, 10100.0 }) {
			const Run r = let_go(sizes, 0.1, t, steps);
			CAPTURE(t);
			CAPTURE(steps);
			CHECK(std::fabs(r.of[0] - 1e-7 * std::max(1.0 - 1e-3 * t / 0.1, 0.0)) < 1e-11);
			CHECK(std::fabs(r.of[1] - 1e-7 * std::max(1.0 - 1e-5 * t / 0.1, 0.0)) < 1e-11);
			CHECK(std::fabs(r.bed * PACKING + r.held - 2e-7) < 1e-16); // (none lost)
		}
	}
	// by height: at 50 s the coarse's top has come down to the middle, the fine's a half of a hundredth of it
	CHECK(still_at(fallen(sizes[0], 50.0), 0.0501) == 1.0);
	CHECK(still_at(fallen(sizes[0], 50.0), 0.0499) == 0.0);
	CHECK(still_at(fallen(sizes[1], 50.0), 0.0006) == 1.0);
}

TEST_CASE("fronts: a crowded cloud's bed rises to meet it as Kynch's shock has it, all of it lying where they meet (Stage 513)") {
	// a fifth of the bulk solid, packing at a half: the bed ends at 0.04, the top has 0.06 to fall, the bed rising at
	// phi v / (packing - phi): two thirds of its speed
	const std::vector<Size> sizes{ { 0.2 * 0.1, 1e-3, 1e-3 } };
	for (const int steps : { 1, 7, 600 }) {
		CAPTURE(steps);
		CHECK(let_go(sizes, 0.1, 30.0, steps).bed == doctest::Approx(2.0 / 3.0 * 1e-3 * 30.0).epsilon(1e-9));
		CHECK(let_go(sizes, 0.1, 59.9, steps).held > 0.0);
		const Run after = let_go(sizes, 0.1, 60.1, steps);
		CHECK(std::fabs(after.held) < 1e-12);
		CHECK(after.bed == doctest::Approx(0.04).epsilon(1e-9));
	}
}

TEST_CASE("fronts: how crowded a cloud is, is where its grains are: one size falls at its share's one speed all the way down, whatever clear liquid stands over it; a size the rest have left behind, at its own (Stage 513)") {
	// Kynch's exact answer: the top at H - v (1 - phi)^4.65 t, the share the cloud's as it began, till the bed meets it
	const double height = 0.1, phi = 0.12, v = 1e-3, falls = v * hindrance(phi);
	const double meets = height * (1.0 - phi / PACKING) / falls; // (its solids, packed, reach phi H / packing: where the top comes down to)
	for (const double t : { 0.2 * meets, 0.5 * meets, 0.9 * meets }) {
		const Run r = let_go({ { phi * height, v, v } }, height, t, 400, true);
		CAPTURE(t);
		CHECK(v * r.clock == doctest::Approx(falls * t).epsilon(1e-3)); // (how far its top has come)
		CHECK(r.held == doctest::Approx(phi * (height - falls * t - r.bed)).epsilon(1e-3)); // (as thick as it began)
	}
	// two sizes mixed through: all of them, each; the coarse down, the fine's share alone
	CHECK(crowding({ 0.002, 0.004 }, { 0.1, 0.1 }) == doctest::Approx(0.06));
	CHECK(crowding({ 0.0, 0.004 }, { 0.0, 0.08 }) == doctest::Approx(0.05));
	// and half come apart: the coarse's grains at both sizes' share, the fine's at both's as deep as the coarse stands
	CHECK(crowding({ 0.001, 0.004 }, { 0.05, 0.1 }) == doctest::Approx((0.05 * 0.06 * 0.06 + 0.05 * 0.04 * 0.04) / 0.005));
}

TEST_CASE("fronts: eight sizes of a spread powder settle as the whole of its spread does (Oden's integral), their tops one ramp (Stage 513)") {
	// a log-normal by volume, 20 um its median, a geometric deviation of 1.5, falling as d^2 (Stokes'): 4e-4 m/s at 20 um
	const double spread = std::log(1.5), H = 0.1, all = 1e-7;
	const auto speed_of = [](double d) { return 4e-4 * (d / 20e-6) * (d / 20e-6); };
	const auto part = [&](double d) { return 0.5 * std::erfc(-std::log(d / 20e-6) / (spread * std::sqrt(2.0))); }; // (the volume finer)
	std::vector<double> m3, d, v;
	const double step = 6.0 * spread / 8.0; // eight cuts of the log, three deviations to each side
	for (int k = 7; k >= 0; --k) {
		const double lo = 20e-6 * std::exp(-3.0 * spread + k * step), hi = lo * std::exp(step);
		m3.push_back(all * (part(hi) - part(lo)));
		d.push_back(std::sqrt(lo * hi));
		v.push_back(speed_of(d.back()));
	}
	const std::vector<Size> sizes = sizes_of(m3, d, v);
	for (size_t k = 0; k + 1 < sizes.size(); ++k) {
		CHECK(sizes[k].slow == doctest::Approx(sizes[k + 1].fast).epsilon(1e-12)); // (no speed between them missed)
	}
	double worst = 0.0;
	for (const double t : { 30.0, 60.0, 120.0, 250.0, 500.0, 1000.0, 2000.0 }) {
		double held = 0.0; // the spread's own, in four thousand parts
		for (int i = 0; i < 4000; ++i) {
			const double a = 20e-6 * std::exp(spread * (-5.0 + 10.0 * i / 4000)), b = 20e-6 * std::exp(spread * (-5.0 + 10.0 * (i + 1) / 4000));
			held += all * (part(b) - part(a)) * std::max(1.0 - speed_of(std::sqrt(a * b)) * t / H, 0.0);
		}
		worst = std::max(worst, std::fabs(let_go(sizes, H, t, 50).held - held) / all);
	}
	MESSAGE("eight sizes against the whole spread: off by " << worst << " of it at most");
	CHECK(worst < 0.02);
	// up from the floor, a hundredth of the column moves the cloud's thickness by under a tenth of it; thinner upward
	double last = -1.0;
	for (int i = 0; i <= 100; ++i) {
		double here = 0.0;
		for (const Size &s : sizes) {
			here += s.m3 / sum(m3) * still_at(fallen(s, 250.0), H * (100 - i) / 100);
		}
		CHECK((last < 0.0 || (last - here < 0.1 && here <= last + 1e-12)));
		last = here;
	}
}

TEST_CASE("fronts: what is held of each size follows what there is: dissolved or poured off, each its share; lifted or born, the slowest first (Stage 513)") {
	const std::vector<Size> sizes{ { 3e-7, 9e-4, 9e-4 }, { 2e-7, 4e-4, 4e-4 }, { 1e-7, 1e-4, 1e-4 } };
	std::vector<double> held = held_of(sizes, {}, 2.5e-7); // (a turning liquid's: none held before)
	CHECK(held[2] == doctest::Approx(1e-7));
	CHECK(held[1] == doctest::Approx(1.5e-7));
	CHECK(held[0] == 0.0);
	held = held_of(sizes, { 1e-7, 1e-7, 5e-8 }, 1e-7); // (fewer: each its share)
	CHECK(held[0] == doctest::Approx(4e-8));
	CHECK(held[1] == doctest::Approx(4e-8));
	CHECK(held[2] == doctest::Approx(2e-8));
	held = held_of(sizes, { 1e-7, 1e-7, 5e-8 }, 3.5e-7); // (more: the finest's 5e-8, then the middle's)
	CHECK(held[0] == doctest::Approx(1e-7));
	CHECK(held[1] == doctest::Approx(1.5e-7));
	CHECK(held[2] == doctest::Approx(1e-7));
	CHECK(sum(held_of(sizes, {}, 9e-7)) == doctest::Approx(6e-7)); // (no more than there are)
	// far apart, none of one spread
	const std::vector<Size> two = sizes_of({ 1.0, 1.0 }, { 100e-6, 10e-6 }, { 1e-2, 1e-4 });
	CHECK(two[0].slow == two[0].fast);
	CHECK(two[1].slow == two[1].fast);
	CHECK(hindrance(0.0) == 1.0);
	CHECK(hindrance(0.1) == doctest::Approx(std::pow(0.9, 4.65)).epsilon(1e-9));
}

TEST_CASE("fronts: in a field that grows with depth a grain's fall is dr/dt = v (1 + g r), however it is stepped (Stage 513)") {
	const Size one{ 1e-7, 2e-4, 2e-4 };
	const double g = 12.0; // a unit of height down
	double r = 0.0;
	for (int i = 0; i < 100000; ++i) { // (midpoint)
		const double h = 200.0 / 100000, half = r + 0.5 * h * one.slow * (1.0 + g * r);
		r += h * one.slow * (1.0 + g * half);
	}
	CHECK(fallen(one, 200.0, g).least == doctest::Approx(r).epsilon(1e-7));
	CHECK(fallen(one, 200.0, 1e-12).least == doctest::Approx(0.04).epsilon(1e-9));
}

TEST_CASE("fronts: in a field that grows with depth a cloud thins as it falls: what is held is what began over the bed by less than it has fallen, in one step or in a thousand (Stage 522)") {
	// (a grain that began x under the top is x e^(g v t) under it: held is what began less than (D - fallen) / e^(g v t) under)
	const Size one{ 1e-7, 2e-4, 2e-4 };
	const double g = 12.0, deep = 0.1, t = 200.0, thins = std::exp(g * one.slow * t), down = (thins - 1.0) / g;
	REQUIRE(down < deep);
	for (const int steps : { 1, 1000 }) {
		std::vector<double> held{ one.m3 };
		double bed = 0.0;
		for (int i = 0; i < steps; ++i) {
			const Settled now = settled(held, { fallen(one, t * i / steps, g) }, { fallen(one, t * (i + 1) / steps, g) }, deep, deep, bed, PACKING, g);
			held = now.held;
			bed = now.bed;
		}
		CHECK(sum(held) / one.m3 == doctest::Approx((deep - down) / thins / deep).epsilon(1e-4));
		CHECK(bed == doctest::Approx((one.m3 - sum(held)) / PACKING).epsilon(1e-9));
	}
}

TEST_CASE("fronts: cut from the top, each size stands as it stood, under the new surface, and falls on as it fell (Stage 513)") {
	// three sizes let go through 0.1 m^3, the surface then taken down to 0.06: the slowest's top is over it, the fastest's
	// under; a spread one's ramp across it
	const std::vector<Size> sizes{ { 1e-7, 1e-3, 1e-3 }, { 1e-7, 3e-4, 5e-4 }, { 1e-7, 1e-4, 1e-4 } };
	const double height = 0.1, level = 0.06, clock = 80.0;
	std::vector<Fallen> f;
	for (const Size &s : sizes) {
		f.push_back(fallen(s, clock));
	}
	CHECK(depth_left(f[0], height, height - level) == doctest::Approx(0.02)); // (its top at 0.02: not cut)
	CHECK(depth_left(f[2], height, height - level) == doctest::Approx(level)); // (its top at 0.092: to the surface)
	// the ramp's tops from 0.06 up to 0.076: all over the surface; a little later, some under it
	CHECK(depth_left(f[1], height, height - level) == doctest::Approx(level));
	const Fallen later = fallen(sizes[1], 100.0); // (tops from 0.05 to 0.07: half of them over it)
	CHECK(depth_left(later, height, height - level) == doctest::Approx(0.5 * level + 0.5 * 0.055));
	// let fall on: what is held is what stands under its top and the surface, the bed what landed
	std::vector<double> held;
	for (size_t k = 0; k < 3; ++k) {
		held.push_back(1e-6 * depth_left(f[k], height, height - level)); // (each a millionth of its room)
	}
	std::vector<Fallen> now;
	for (const Size &s : sizes) {
		now.push_back(fallen(s, 100.0));
	}
	const Settled s = settled(held, f, now, height, level, 0.0, PACKING);
	CHECK(s.held[0] < 1e-6 * 2e-6);
	CHECK(s.held[1] == doctest::Approx(1e-6 * 0.0575).epsilon(1e-4));
	CHECK(s.held[2] == doctest::Approx(1e-6 * level).epsilon(1e-4)); // (its top at 0.09 still: none of it thinner)
	CHECK(s.bed * PACKING == doctest::Approx(sum(held) - sum(s.held)).epsilon(1e-6));
}
