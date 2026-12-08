// A flame under a floor (GAME_SPEC §12.5 "Under a floor", Stage 320): each Bunsen rung solved again against a cold
// wall across its top (chem_flamegen), read at the gap: as it is where the floor is past its free flame, its box's
// top the floor under it, spread along the floor as the gap closes, dark within the wall's quench layer, and a sweep
// of the valve or of the gap a smooth change of each channel's light (R-LIQ-8).
#include "lab/flame_field.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace ff = lab::flame_field;

namespace {

const ff::Kind &bunsen() {
	const ff::Kind *k = ff::kind("bunsen");
	REQUIRE(k != nullptr);
	return *k;
}

// a channel's light over its box (its columns' sum times the box: what a step of it moves on the screen)
double light(const ff::Field &f, int channel) { return f.total(channel) * f.half_width_m * f.height_m; }

// a channel's mean column in a row of the grid
double row(const ff::Field &f, int channel, int z) {
	double sum = 0.0;
	for (int x = 0; x < ff::GRID_X; ++x) {
		sum += f.at(x, z, channel);
	}
	return sum / ff::GRID_X;
}

} // namespace

TEST_CASE("flame: under a floor, a Bunsen's ladder is solved again at each of its floors, parameter for parameter (Stage 320)") {
	const ff::Kind &k = bunsen();
	REQUIRE(k.floor_shares.size() == 4);
	REQUIRE(k.floors.size() == k.floor_shares.size());
	for (size_t n = 0; n < k.floors.size(); ++n) {
		REQUIRE(k.floors[n].size() == k.rungs.size());
		CHECK((n == 0 || k.floor_shares[n] < k.floor_shares[n - 1]));
		for (size_t r = 0; r < k.rungs.size(); ++r) {
			const ff::Rung &f = k.floors[n][r];
			CHECK(f.param == k.rungs[r].param);
			CHECK(f.floor == k.floor_shares[n]);
			// (its box's top the floor, its share of the free box's height)
			CHECK(std::abs(f.height_m - k.floor_shares[n] * k.rungs[r].height_m) < 1e-12);
		}
	}
	const ff::Kind *spirit = ff::kind("spirit");
	REQUIRE(spirit != nullptr);
	CHECK(spirit->floors.empty()); // (its flame short of any floor the bench puts over it: TDD 320 Open)
}

TEST_CASE("flame: a floor past its free flame changes nothing; under it, its box's top is the floor and the flame spreads along it (Stage 320)") {
	const ff::Kind &k = bunsen();
	for (const ff::Rung &r : k.rungs) {
		CAPTURE(r.param);
		const ff::Field free = ff::at(k, r.param);
		for (const double gap : { 0.0, -1.0, free.height_m, 1.5 * free.height_m }) {
			const ff::Field same = ff::at(k, r.param, gap);
			CHECK(same.grid == free.grid);
			CHECK(same.half_width_m == free.half_width_m);
			CHECK(same.height_m == free.height_m);
		}
		double widest = 0.0;
		for (const double share : { 0.9, 0.7, 0.5, 0.3, 0.2 }) {
			CAPTURE(share);
			const ff::Field f = ff::at(k, r.param, share * free.height_m);
			CHECK(std::abs(f.height_m - share * free.height_m) < 1e-12);
			widest = std::max(widest, f.half_width_m);
		}
		CHECK(widest >= 1.5 * free.half_width_m); // (what reaches the floor goes out along it)
	}
}

TEST_CASE("flame: no flame lives within a cold floor's quench layer: its mantle's light at the floor is a small part of its brightest row's (Stage 320)") {
	const ff::Kind &k = bunsen();
	for (size_t n = 0; n < k.floors.size(); ++n) {
		for (const ff::Rung &r : k.floors[n]) {
			CAPTURE(r.param);
			CAPTURE(r.floor);
			ff::Field f;
			f.half_width_m = r.half_width_m;
			f.height_m = r.height_m;
			f.grid = r.mean;
			double brightest = 0.0;
			for (int z = 0; z < ff::GRID_Z; ++z) {
				brightest = std::max(brightest, row(f, ff::MANTLE, z));
			}
			REQUIRE(brightest > 0.0);
			// (its top row: a 48th of its height, within the quench layer at every floor the ladder has; the solver's
			// cell there, 0.83 mm, about as deep as the layer, so its light is faded, not gone)
			CHECK(row(f, ff::MANTLE, ff::GRID_Z - 1) <= 0.25 * brightest);
			CHECK(row(f, ff::INNER, ff::GRID_Z - 1) <= 0.2 * std::max(row(f, ff::INNER, 0), 1e-30) + 1e-30);
		}
	}
}

TEST_CASE("flame: a sweep of the gap from past its flame to a fifth of it, and of the valve under a floor, in small steps, is a smooth change of each channel's light (Stage 320)") {
	const ff::Kind &k = bunsen();
	const double lo = k.rungs.front().param, hi = k.rungs.back().param;
	for (int c = 0; c < ff::CHANNELS; ++c) {
		CAPTURE(c);
		// the gap, at each rung's parameter and between
		for (const double param : { lo, 0.2, 0.5, 0.8, hi }) {
			CAPTURE(param);
			const double high = ff::at(k, param).height_m;
			double was = -1.0, most = 0.0, biggest = 0.0;
			for (int i = 0; i <= 400; ++i) {
				const double l = light(ff::at(k, param, high * (1.2 - 1.0 * i / 400.0)), c);
				most = std::max(most, l);
				if (was >= 0.0) {
					biggest = std::max(biggest, std::abs(l - was));
				}
				was = l;
			}
			MESSAGE("bunsen " << param << " channel " << c << ", the gap: the biggest step " << biggest / std::max(most, 1e-30) << " of its most");
			CHECK(biggest <= 0.02 * most);
		}
		// the valve, under a floor at a gauze's height (5.5 cm) and lower
		for (const double gap : { 0.055, 0.035, 0.02 }) {
			CAPTURE(gap);
			double was = -1.0, most = 0.0, biggest = 0.0, where = 0.0;
			for (int i = 0; i <= 400; ++i) {
				const double l = light(ff::at(k, lo + (hi - lo) * i / 400.0, gap), c);
				most = std::max(most, l);
				if (was >= 0.0 && std::abs(l - was) > biggest) {
					biggest = std::abs(l - was);
					where = lo + (hi - lo) * i / 400.0;
				}
				was = l;
			}
			MESSAGE("bunsen under " << gap << " m, channel " << c << ", the valve: the biggest step " << biggest / std::max(most, 1e-30) << " of its most, at " << where);
			// (a fixed floor lies at a falling share of the flame as the valve opens: from 0.15 to 0.3 open its free flame
			// grows from 45 to 74 mm, so 3.5 cm crosses two floors there, where soot fades from its most to nothing: a
			// fortieth of its most a step at that corner, the free sweep's 1.4 % elsewhere)
			CHECK(biggest <= 0.025 * most);
		}
	}
}
