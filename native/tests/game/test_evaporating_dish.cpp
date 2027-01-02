// The porcelain evaporating dish (GAME_SPEC §6 "Glass that cracks", §13; Stage 1856, docs/TDD_1856_EVAPORATING_DISH.md): its
// maker's size, and the hottest wall water wets.
#include "chem/species.hpp"
#include "lab/bubbles.hpp"
#include "lab/glassware.hpp"
#include "lab/shock.hpp"
#include "lab/tables.hpp"

#include <doctest/doctest.h>

#include <cmath>

TEST_CASE("measured: the evaporating dish is Marienfeld's 6830408, 86 mm across and 33 mm high, 93 mL (Stage 1856)") {
	const lab::glass::Vessel *g = lab::glass::find("evaporating_dish", 93.0);
	REQUIRE(g != nullptr);
	CHECK(g->diameter == doctest::Approx(8.6).epsilon(1e-6)); // cm
	CHECK(g->height == doctest::Approx(3.3).epsilon(1e-6));
	MESSAGE("its inside to the brim: " << g->volume_below(g->height) << " mL");
	CHECK(g->volume_below(g->height) == doctest::Approx(93.0).epsilon(0.05));
}

TEST_CASE("measured: water's superheat limit is Skripov's as Lienhard fits it, 313 C, and no hotter wall is wetted than one that meets it there (Stage 1856)") {
	using namespace lab::shock;
	const chem::SpeciesTable &table = *lab::builtin_tables().species;
	// Lienhard 1986, after his eq. 16: T / Tc = A + (1 - A) (Tsat / Tc)^B, A 0.905 and B 8
	const double tc = 647.096, tsat = 373.124;
	CHECK(superheat_limit_k() == doctest::Approx(tc * (0.905 + 0.095 * std::pow(tsat / tc, 8.0))).epsilon(1e-4));
	const double water = water_effusivity(table, 293.15);
	for (const char *id : { "glass", "porcelain", "fused_silica" }) {
		CAPTURE(id);
		const double own = effusivity(props(*material(id), table)), k = wets_under_k(own, water, 293.15);
		MESSAGE(id << ": " << k - 273.15 << " C");
		// a wall just so hot and the water meet at the limit, by the law's own contact temperature
		CHECK(k - contact_share(own, water) * (k - 293.15) == doctest::Approx(superheat_limit_k()).epsilon(1e-9));
		CHECK(wets_under_k(own, water, 373.15) < k); // (water already warm is thrown off sooner)
	}
}

TEST_CASE("measured: water held off a wall too hot to wet takes a steam film's heat, the textbook's law and steam table, over its least flux (Stage 1856)") {
	using namespace lab::bubbles;
	// by hand at a 573.15 K film (Lienhard's Table A.6, eqs. 9.28 and 9.29), the wall at 500 C and the water at 100 C
	const double sat = 373.15, wall = 773.15, over = wall - sat;
	const double rho = 0.3840, mu = 20.29e-6, k = 0.04341, cp = 2013.0, pr = 0.941, g = 9.80665, excess = 958.0 - rho, sigma = 0.0589;
	const double h_fg = 2.257e6 + (0.968 - 0.163 / pr) * cp * over, length = 2.0 * 3.14159265 * std::sqrt(sigma / (g * excess));
	const double by_hand = 0.62 * std::pow(rho * excess * g * h_fg * k * k * k / (mu * over * length), 0.25);
	CHECK(film_boiling(wall, sat, 0.0) == doctest::Approx(by_hand).epsilon(0.01));
	// over the least flux a film stands at (Berenson's, the book's Example 9.8: 19.0 kW/m^2)
	CHECK(film_boiling(wall, sat, 0.0) * over > 19.0e3);
	// its radiation adds to it, and a wall no hotter than the water boils passes none
	CHECK(film_boiling(wall, sat, 0.8) > film_boiling(wall, sat, 0.0));
	CHECK(film_boiling(sat, sat, 0.8) == 0.0);
}
