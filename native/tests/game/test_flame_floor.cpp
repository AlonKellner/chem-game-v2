// A flame under a floor (GAME_SPEC §12.5 "Under a floor", Stage 320): each Bunsen rung solved again against a cold
// wall across its top (chem_flamegen), read at the gap: as it is where the floor is past its free flame, its box's
// top the floor under it, spread along the floor as the gap closes, dark within the wall's quench layer, and a sweep
// of the valve or of the gap a smooth change of each channel's light (R-LIQ-8).
#include "lab/flame_field.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <string>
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

TEST_CASE("flame: no flame lives at a cold floor: its light fades to nothing within half of methane in air's quenching distance of it (Stage 320)") {
	// methane in air's quenching distance between parallel plates, 1.9 mm (docs/DATA_SOURCES.md, "A flame under a floor
	// (Stage 320)"): one wall's layer half of it. (Stage 336: the solver's cell, a sixth of a 6.5 mm radius, is about as
	// deep as the layer, so the solved fields hold it only as their wall's cell faded, some 0.6; on the screen it is
	// 0.6 px at 1x: docs/TDD_336_BUNSEN_GAS.md)
	CHECK(ff::quench_share(0.0) == 0.0);
	CHECK(ff::quench_share(0.5 * 0.95e-3) == doctest::Approx(0.5));
	CHECK(ff::quench_share(0.95e-3) == 1.0);
	CHECK(ff::quench_share(1e-2) == 1.0);
	for (int i = 1; i <= 100; ++i) {
		CHECK(ff::quench_share(0.95e-3 * i / 100.0) >= ff::quench_share(0.95e-3 * (i - 1) / 100.0));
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

// (Stage 616) a spirit burner's ladders, each of its fuels', solved again under a floor at the Bunsen's shares
TEST_CASE("flame: under a floor, a spirit burner's ladder is solved again at each of its floors, each fuel's; past its free flame a floor changes nothing, under it its box's top is the floor and the flame spreads along it; a sweep of the gap and of its burning is a smooth change of each channel's light (Stage 616)") {
	for (const std::string name : { "spirit", "spirit_methanol", "spirit_isopropanol" }) {
		CAPTURE(name);
		const ff::Kind *found = ff::kind(name);
		REQUIRE(found != nullptr);
		const ff::Kind &k = *found;
		REQUIRE(k.floor_shares == bunsen().floor_shares);
		REQUIRE(k.floors.size() == k.floor_shares.size());
		for (size_t n = 0; n < k.floors.size(); ++n) {
			REQUIRE(k.floors[n].size() == k.rungs.size());
			for (size_t r = 0; r < k.rungs.size(); ++r) {
				const ff::Rung &f = k.floors[n][r];
				CHECK(f.param == k.rungs[r].param);
				CHECK(f.floor == k.floor_shares[n]);
				CHECK(std::abs(f.height_m - k.floor_shares[n] * k.rungs[r].height_m) < 1e-12);
			}
		}
		for (const ff::Rung &r : k.rungs) {
			CAPTURE(r.param);
			const ff::Field free = ff::at(k, r.param);
			for (const double gap : { 0.0, free.height_m, 1.5 * free.height_m }) {
				const ff::Field same = ff::at(k, r.param, gap);
				CHECK(same.grid == free.grid);
				CHECK(same.height_m == free.height_m);
			}
			double widest = 0.0;
			for (const double share : { 0.9, 0.7, 0.5, 0.3, 0.2 }) {
				const ff::Field f = ff::at(k, r.param, share * free.height_m);
				CHECK(std::abs(f.height_m - share * free.height_m) < 1e-12);
				widest = std::max(widest, f.half_width_m);
			}
			MESSAGE(name << " " << r.param << ": free " << free.half_width_m * 1e3 << " mm wide, " << free.height_m * 1e3 << " mm tall; under a floor at its widest " << widest * 1e3 << " mm");
			CHECK(widest >= 1.5 * free.half_width_m); // (what reaches the floor goes out along it)
		}
		const double lo = k.rungs.front().param, hi = k.rungs.back().param;
		const double brightest = [&] {
			double b = 0.0;
			for (int c = 0; c < ff::CHANNELS; ++c) {
				b = std::max(b, light(ff::at(k, 1.0), c));
			}
			return b;
		}();
		for (int c = 0; c < ff::CHANNELS; ++c) {
			CAPTURE(c);
			if (!(light(ff::at(k, 1.0), c) > 1e-6 * brightest)) {
				continue; // (a channel it has no light in)
			}
			for (const double param : { lo, 0.65, 1.0, hi }) {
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
				MESSAGE(name << " " << param << " channel " << c << ", the gap: the biggest step " << biggest / std::max(most, 1e-30) << " of its most");
				CHECK(biggest <= 0.02 * most);
			}
			// its burning, under a floor at half and at a third of its free flame at its middle rung
			const double middle = ff::at(k, 1.0).height_m;
			for (const double gap : { 0.5 * middle, 0.33 * middle }) {
				CAPTURE(gap);
				double was = -1.0, most = 0.0, biggest = 0.0;
				for (int i = 0; i <= 400; ++i) {
					const double l = light(ff::at(k, lo + (hi - lo) * i / 400.0, gap), c);
					most = std::max(most, l);
					if (was >= 0.0) {
						biggest = std::max(biggest, std::abs(l - was));
					}
					was = l;
				}
				MESSAGE(name << " under " << gap << " m, channel " << c << ", its burning: the biggest step " << biggest / std::max(most, 1e-30) << " of its most");
				CHECK(biggest <= 0.025 * most);
			}
		}
	}
}
