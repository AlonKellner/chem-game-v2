// (Stage 766, GAME_SPEC §11 "What lies on a floor") a bed of ice over a flame: its floor's glass under it
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "lab/signals.hpp"
#include "lab/verify.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <algorithm>
#include <string>

using pupil::Pupil;

TEST_CASE("experiment heating_curve: the ice melts where it touches its beaker's floor over the flame, and the floor under it is no hotter than under its water boiling (Stage 766)") {
	Pupil p("data/benches/heating_curve.json", "data/tutorials/heating_curve.json");
	double printed = -10.0, boiling = -300.0, hottest = -300.0, hottest_at = 0.0, first_melt = -1.0, ice0 = -1.0;
	int64_t last = -1;
	std::string why;
	const bool ok = lab::follow_through(p, 3600, why, nullptr, {}, [&](const lab::Lab &lab, int step, const std::string &, int) {
		if (lab.step() == last) {
			return;
		}
		last = lab.step();
		for (const lab::ItemView &v : lab.view().items) {
			if (v.id != "ice" || v.wall_c.empty()) {
				continue;
			}
			const double ice = lab::grams(v, "ice"), water = lab::grams(v, "water"), t = static_cast<double>(lab.view().ticks) / lab::TICKS_PER_SECOND;
			ice0 = ice0 < 0.0 ? ice : ice0;
			if (first_melt < 0.0 && water > 0.05) {
				first_melt = t;
				MESSAGE("first melt at " << t << " s, floor " << v.wall_c[0] << " C, ice " << ice << " g, step " << step);
			}
			if (ice > 0.1 * ice0 && v.wall_c[0] > hottest) {
				hottest = v.wall_c[0];
				hottest_at = t;
			}
			if (ice <= 0.0 && v.celsius > 99.0) {
				boiling = std::max(boiling, v.wall_c[0]);
			}
			if (t >= printed + 10.0) {
				printed = t;
				MESSAGE(t << " s: floor " << v.wall_c[0] << " C, contents " << v.celsius << " C, ice " << ice << " g, water " << water << " g");
			}
		}
	});
	REQUIRE_MESSAGE(ok, why);
	MESSAGE("the floor at its hottest while a tenth of the ice lay on it: " << hottest << " C at " << hottest_at << " s; under its boiling water " << boiling << " C; first melt " << first_melt << " s");
	// its floor's glass under the ice no hotter than under its water boiling after it: the ice melts where it touches the
	// floor, and its melt carries the flame's heat as the water does (before, 556 to 810 C, the ice's first melt 166.5 s)
	REQUIRE(boiling > 100.0);
	CHECK(hottest < boiling);
	CHECK(first_melt < 60.0);
}
