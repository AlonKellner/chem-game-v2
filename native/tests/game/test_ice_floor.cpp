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

TEST_CASE("experiment heating_curve: the ice's beaker over the flame, its floor's glass while ice lies on it (Stage 766)") {
	Pupil p("data/benches/heating_curve.json", "data/tutorials/heating_curve.json");
	double printed = -10.0, hottest = -300.0, hottest_at = 0.0, first_melt = -1.0, ice0 = -1.0;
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
			if (t >= printed + 10.0) {
				printed = t;
				MESSAGE(t << " s: floor " << v.wall_c[0] << " C, contents " << v.celsius << " C, ice " << ice << " g, water " << water << " g");
			}
		}
	});
	REQUIRE_MESSAGE(ok, why);
	MESSAGE("the floor at its hottest while a tenth of the ice lay on it: " << hottest << " C at " << hottest_at << " s; first melt " << first_melt << " s");
	CHECK(hottest < 150.0); // (a floor under its melt: about its boiling, not the flame's)
	CHECK(first_melt < 60.0);
}
