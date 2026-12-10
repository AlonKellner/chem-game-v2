// A precipitate's flocs (GAME_SPEC §11, A precipitate's flocs; Stage 316): their laws, held to what was measured.
#include "doctest/doctest.h"

#include "chem/builtin_ids.hpp"
#include "lab/flocs.hpp"
#include "lab/tables.hpp"

#include <cmath>

namespace {

namespace F = lab::flocs;
namespace builtin = chem::builtin;

constexpr double WATER_20C = 998.2; // kg/m^3
constexpr double MU_20C = 1.0016e-3; // Pa s

// a solid's grains in water at 20 C, as the lab's table has them
F::Suspension grains_of(chem::SpeciesId id, double grams_l) {
	const chem::SpeciesTable &t = lab::builtin_table();
	const chem::SpeciesDef &def = t.species(id);
	F::Suspension s;
	const double density = static_cast<double>(t.molar_mass_ug(id)) * 1e-9 / def.molar_volume; // kg/m^3
	s.grain_m = def.grain;
	s.grain_excess_kg_m3 = density - WATER_20C;
	s.grains_m3 = grams_l / density / (3.14159265358979 / 6.0 * def.grain * def.grain * def.grain);
	s.liquid_kg_m3 = WATER_20C;
	s.viscosity = MU_20C;
	s.kelvin = 293.15;
	return s;
}

} // namespace

TEST_CASE("flocs: a grain's fall is Stokes' where it is slow, slower past it, and a floc's excess falls as its fractal's (Stage 316)") {
	// a 1 um grain of 2650 kg/m^3: Stokes' g dRho d^2 / 18 mu, to a part in a thousand
	const double stokes = 9.80665 * 1650.0 * 1e-12 / (18.0 * MU_20C);
	CHECK(F::fall_m_s(1650.0, 1e-6, 1000.0, MU_20C) == doctest::Approx(stokes).epsilon(1e-3));
	// a 2 mm sand grain falls slower than Stokes' would have it (its wake's drag), and faster than a 1 mm one
	const double coarse = F::fall_m_s(1650.0, 2e-3, 1000.0, MU_20C);
	CHECK(coarse < 0.5 * 9.80665 * 1650.0 * 4e-6 / (18.0 * MU_20C));
	CHECK(coarse > F::fall_m_s(1650.0, 1e-3, 1000.0, MU_20C));
	// Ferguson and Church's natural grains (C1 18, C2 1): a 2 mm quartz grain falls at some 0.2 m/s
	CHECK(coarse > 0.1);
	CHECK(coarse < 0.3);
	// a floc 100 grains across weighs 100^(D - 3) of its grain's excess
	CHECK(F::excess_kg_m3(30e-6, 0.3e-6, 2650.0) == doctest::Approx(2650.0 * std::pow(100.0, F::constants().fractal - 3.0)));
	CHECK(F::excess_kg_m3(0.2e-6, 0.3e-6, 2650.0) == 2650.0);
	// fine grains stick, coarse ones do not
	CHECK(F::sticks(0.3e-6) > 0.99);
	CHECK(F::sticks(F::constants().cohesive_m) == doctest::Approx(0.5));
	CHECK(F::sticks(650e-6) < 1e-4);
}

TEST_CASE("measured: a metal hydroxide's flocs fall at what Guerra and others measured them to, 20 C (Stage 316)") {
	// Guerra, Valenzuela, Ramila and Cattaneo (2022), Water 14, 2231: flocs of 50 and 100 mg/L of iron(III) or
	// aluminium, made at pH 4.5 to 6.5 by sodium hydroxide, flocculated 30 min at 50 rpm in a jar test and let settle
	// at about 20 C: iron's 0.90 to 1.89 mm/s (1.42 +- 0.30), aluminium's 0.29 to 1.61 mm/s. A floc at its cap
	// (data/flocs.json "cap_um", calibrated to iron's mean) of the lab's grains of each:
	const F::Suspension iron = grains_of(builtin::iron_iii_hydroxide, 0.1 * 106.87 / 55.845);
	const F::Suspension aluminium = grains_of(builtin::aluminium_hydroxide, 0.1 * 78.0 / 26.98);
	const double cap = F::constants().cap_m;
	const double iron_v = F::floc_fall_m_s(cap, iron), aluminium_v = F::floc_fall_m_s(cap, aluminium);
	MESSAGE("iron(III) hydroxide's floc ", cap * 1e3, " mm: ", iron_v * 1e3, " mm/s; aluminium's ", aluminium_v * 1e3, " mm/s");
	CHECK(iron_v == doctest::Approx(1.42e-3).epsilon(0.05));
	CHECK(iron_v > 0.90e-3);
	CHECK(iron_v < 1.89e-3);
	CHECK(aluminium_v > 0.29e-3);
	CHECK(aluminium_v < 1.61e-3);
	// and their flocs grow to it in the test's own 30 minutes at its slow stir (a jar test's 50 rpm: cap_shear_s)
	F::Suspension stirred = iron;
	stirred.shear_s = F::constants().cap_shear_s;
	const double grown = F::grown_m(0.0, 1800.0, stirred);
	MESSAGE("iron's flocs after 30 min at ", stirred.shear_s, "/s: ", grown * 1e6, " um");
	CHECK(grown == doctest::Approx(cap));
	// the grains alone would have fallen 300 times slower
	CHECK(F::floc_fall_m_s(0.0, iron) < iron_v / 300.0);
}

TEST_CASE("flocs: Smoluchowski's Brownian rate alone, a floc's growth over one step or many, its caps (Stage 316)") {
	// so few grains that only their Brownian meetings count: k = 1 + (4 kT / 3 mu) n t, the closed form
	F::Suspension dilute = grains_of(builtin::copper_hydroxide, 1e-6);
	const double t = 3600.0, k = 1.0 + 4.0 * 1.380649e-23 * 293.15 / (3.0 * MU_20C) * dilute.grains_m3 * t * F::sticks(dilute.grain_m);
	const double d = F::grown_m(0.0, t, dilute);
	CHECK(std::pow(d / dilute.grain_m, F::constants().fractal) == doctest::Approx(k).epsilon(1e-3));
	// a dense precipitate's flocs (20 g/L of copper hydroxide, still): over one step of a minute as over 600 of 0.1 s
	const F::Suspension dense = grains_of(builtin::copper_hydroxide, 20.0);
	double many = 0.0;
	for (int i = 0; i < 600; ++i) {
		many = F::grown_m(many, 0.1, dense);
	}
	const double one = F::grown_m(0.0, 60.0, dense);
	MESSAGE("20 g/L of copper hydroxide after a minute: ", one * 1e6, " um in one step, ", many * 1e6, " um in 600");
	CHECK(many == doctest::Approx(one).epsilon(0.05));
	// they gel: grown until they would fill the liquid, phi (d / d0)^(3 - D) = 1
	const double share = dense.grains_m3 * 3.14159265358979 / 6.0 * std::pow(dense.grain_m, 3.0);
	const double gel = F::cap_m(0.0, dense.grain_m, share);
	CHECK(share * std::pow(gel / dense.grain_m, 3.0 - F::constants().fractal) == doctest::Approx(1.0));
	CHECK(F::grown_m(0.0, 3600.0, dense) == doctest::Approx(gel));
	// stirred hard, the cap falls as G^-breakup, and a floc past it is broken at once
	const double cap = F::constants().cap_m, g0 = F::constants().cap_shear_s;
	CHECK(F::cap_m(4.0 * g0, 0.3e-6, 0.0) == doctest::Approx(cap * std::pow(0.25, F::constants().breakup)));
	CHECK(F::cap_m(0.5 * g0, 0.3e-6, 0.0) == doctest::Approx(cap));
	F::Suspension stirred = dense;
	stirred.shear_s = 100.0 * g0;
	CHECK(F::grown_m(gel, 0.01, stirred) == doctest::Approx(F::cap_m(stirred.shear_s, dense.grain_m, share)));
	// a coarse crystal's grains never floc
	F::Suspension crystals = dense;
	crystals.grain_m = 650e-6;
	crystals.grains_m3 = 20.0 / 2286.0 / (3.14159265358979 / 6.0 * std::pow(650e-6, 3.0));
	CHECK(F::grown_m(0.0, 3600.0, crystals) < 1.01 * 650e-6);
}
