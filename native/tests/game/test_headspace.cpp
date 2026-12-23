// (Stage 838, GAME_SPEC §6 "A vessel's gas") a vessel's liquid evaporates into its own gas at a rate at its surface: the
// first drops into an empty flask do not flash to saturate its air
#include "lab/lab.hpp"
#include "lab/signals.hpp"
#include "lab/verify.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <algorithm>
#include <string>

TEST_CASE("experiment separating_funnel: the first cyclohexane into the empty flask stays near the room's temperature and never freezes (Stage 838)") {
	pupil::Pupil p("data/benches/separating_funnel.json", "data/tutorials/separating_funnel.json");
	double coldest = 1e9, most_solid = 0.0;
	int64_t last = -1;
	std::string why;
	REQUIRE_MESSAGE(lab::follow_through(p, 3600, why, nullptr, {}, [&](const lab::Lab &lab, int, const std::string &, int) {
		if (lab.step() == last) {
			return;
		}
		last = lab.step();
		for (const lab::ItemView &v : lab.view().items) {
			if (v.id == "flask_b" && v.liquid_ml > 0.0) {
				coldest = std::min(coldest, v.celsius);
				most_solid = std::max(most_solid, v.solid_ml);
			}
		}
	}), why);
	MESSAGE("flask_b: coldest " << coldest << " C, most solid " << most_solid << " mL");
	CHECK(coldest > 18.0); // (the funnel's liquid at 19.6 C, the room at 20 C: a drop on glass cools by hundredths of a kelvin)
	CHECK(most_solid == 0.0); // (cyclohexane melts at 6.5 C)
}
