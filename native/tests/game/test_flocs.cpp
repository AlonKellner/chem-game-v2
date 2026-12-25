// A precipitate's flocs (GAME_SPEC §11, A precipitate's flocs; Stage 316): their laws, held to what was measured.
#include "doctest/doctest.h"

#include "chem/builtin_ids.hpp"
#include "lab/flocs.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"

#include <cmath>
#include <string>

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
	// at about 20 C: iron's 0.90 to 1.89 mm/s (1.42 +- 0.30), aluminium's 0.29 to 1.61 mm/s. Flocs at their cap
	// (data/flocs.json "cap_um", calibrated to iron's mean) of the lab's grains of each, settling together (hindered by
	// how much of the liquid they fill, Richardson and Zaki's):
	const F::Suspension iron = grains_of(builtin::iron_iii_hydroxide, 0.1 * 106.87 / 55.845);
	const F::Suspension aluminium = grains_of(builtin::aluminium_hydroxide, 0.1 * 78.0 / 26.98);
	const double cap = F::constants().cap_m;
	const double iron_v = F::settling_m_s(cap, iron), aluminium_v = F::settling_m_s(cap, aluminium);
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

TEST_CASE("flocs: zone settling: crowded flocs are hindered as Richardson and Zaki's, a network drains as Kozeny and Carman's, a sludge packs ever slower (Stage 316)") {
	const F::Constants &c = F::constants();
	F::Suspension s = grains_of(builtin::copper_hydroxide, 2.0);
	const double share = F::grains_share(s);
	// alone (a share of none) a floc falls freely; crowded, at (1 - phi)^n of it, phi its flocs' share of the liquid
	const double floc = 50e-6, phi = F::floc_share(floc, s.grain_m, share);
	CHECK(phi == doctest::Approx(share * std::pow(floc / s.grain_m, 3.0 - c.fractal)));
	CHECK(F::settling_m_s(floc, s) == doctest::Approx(F::floc_fall_m_s(floc, s) * std::pow(1.0 - phi, c.hindered)));
	F::Suspension alone = s;
	alone.grains_m3 *= 1e-9;
	CHECK(F::settling_m_s(floc, alone) == doctest::Approx(F::floc_fall_m_s(floc, alone)).epsilon(1e-6));
	// filling the liquid (at the gel), they settle as their network drains: Darcy's speed through a Kozeny-Carman bed
	// of their mesh, phi_s^(-1 / (3 - D)) grains across, porosity e: k = e^3 m^2 / (180 (1 - e)^2), w = k dRho phi_s g / mu
	const double e = c.porosity, mesh = s.grain_m * std::pow(share, -1.0 / (3.0 - c.fractal)), gel = F::cap_m(0.0, s.grain_m, share);
	CHECK(gel == doctest::Approx(std::min(mesh, c.cap_m))); // (flocs grow to the smaller of their cap and their gel)
	const double darcy = e * e * e * mesh * mesh / (c.kozeny * (1.0 - e) * (1.0 - e)) * s.grain_excess_kg_m3 * share * 9.80665 / s.viscosity;
	CHECK(F::network_m_s(share, s) == doctest::Approx(darcy).epsilon(1e-3));
	CHECK(F::settling_m_s(mesh, s) == doctest::Approx(darcy).epsilon(1e-3));
	// never faster than the faster of the two, and slowest where they meet: no jump as the flocs grow
	double was = F::settling_m_s(s.grain_m, s), most_step = 0.0;
	for (double d = s.grain_m; d < mesh; d *= 1.01) {
		const double v = F::settling_m_s(d, s);
		most_step = std::max(most_step, std::fabs(v - was) / std::max(was, 1e-12));
		was = v;
	}
	MESSAGE("the most a 1 % larger floc settles faster or slower: " << most_step * 100.0 << " %");
	CHECK(most_step < 0.1); // (continuous: steep only where the network takes over)
	// a sludge of flocs lies at their own share, (d / d0)^(D - 3), the packing's at most
	CHECK(F::sludge_share(100e-6, s) == doctest::Approx(std::pow(100e-6 / s.grain_m, c.fractal - 3.0)));
	CHECK(F::sludge_share(s.grain_m, s) == doctest::Approx(c.packing));
	// and packs as its network drains: its closed form as its many small steps (d phi / dt = phi^2 w(phi) / solids),
	// its top (solids / phi high) falling ever slower, never past the packing
	const double solids = 1e-4; // m of solid on its floor
	double many = 0.01;
	for (int i = 0; i < 100000; ++i) {
		many += many * many * F::network_m_s(many, s) / solids * 0.01;
	}
	const double one = F::packed_share(0.01, 1000.0, solids, s);
	MESSAGE("a sludge at 1 % after 1000 s: " << one * 100.0 << " % (" << many * 100.0 << " % in 100000 steps)");
	CHECK(one == doctest::Approx(many).epsilon(1e-3));
	CHECK(solids / one - solids / F::packed_share(one, 1000.0, solids, s) < solids / 0.01 - solids / one);
	CHECK(F::packed_share(0.4, 1e9, solids, s) == doctest::Approx(c.packing));
}

TEST_CASE("measured: a drained bed keeps the film Haugen and others measured in six sands, and holds its water as high as Hernandez-Perez and others' two sands do (Stage 1167)") {
	const double tension = 0.0728, weight = WATER_20C * 9.80665; // water at 20 C, wetting
	// Haugen and others (arXiv 2301.07347), tables 2 and 3: quartz sands' mean widths, porosities, and the
	// water left in them once gas has run through (the film: a bed far higher than its pores hold)
	const struct {
		double mm, porosity, left;
	} sands[] = { { 0.16, 0.44, 0.32 }, { 0.67, 0.44, 0.14 }, { 1.05, 0.44, 0.12 }, { 1.44, 0.45, 0.12 }, { 1.78, 0.44, 0.12 }, { 2.56, 0.45, 0.10 } };
	for (const auto &s : sands) {
		const double film = F::drained_share(s.mm * 1e-3, 1.0 - s.porosity, 1e6, tension, weight);
		MESSAGE(s.mm << " mm: film " << film << ", measured " << s.left);
		CHECK(std::fabs(film - s.left) < 0.05);
	}
	// Hernandez-Perez and others (C. R. Geoscience), figure 5: the pull at which each sand is half drained, read off its
	// curve: some 4.0 kPa (0.21 mm, porosity 0.368) and 1.25 kPa (0.65 mm, 0.366)
	const struct {
		double mm, porosity, kpa;
	} rises[] = { { 0.21, 0.368, 4.0 }, { 0.65, 0.366, 1.25 } };
	for (const auto &r : rises) {
		// the highest bed that stays full
		double lo = 1e-3, hi = 10.0;
		for (int i = 0; i < 60; ++i) {
			const double mid = 0.5 * (lo + hi);
			(F::drained_share(r.mm * 1e-3, 1.0 - r.porosity, mid, tension, weight) >= 1.0 ? lo : hi) = mid;
		}
		MESSAGE(r.mm << " mm: full to " << lo * 100.0 << " cm, measured " << r.kpa * 1e3 / weight * 100.0);
		CHECK(lo * weight == doctest::Approx(r.kpa * 1e3).epsilon(0.2));
	}
	CHECK(F::drained_share(1e-3, 0.5, 0.02, -0.4, 1.3e5) == 0.0); // (mercury wets no sand)
}

TEST_CASE("flocs: a solid whose surfaces hold its grains apart never clumps: polystyrene's 7 um beads fall as beads, a precipitate's grains as fine stick (Stage 522)") {
	CHECK(lab::flocs::sticks("polystyrene", 7e-6) == 0.0);
	CHECK(lab::flocs::sticks("pmma", 1e-6) == 0.0);
	CHECK(lab::flocs::sticks("barium_sulfate", 7e-6) == lab::flocs::sticks(7e-6));
	CHECK(lab::flocs::sticks("barium_sulfate", 7e-6) > 0.95);
	// and in a vessel: let go, each falls at its own speed (Stokes', hindered): the beads' cloud no faster
	std::string why;
	const double cm = 7e-4, g = 0.05, grains = g / 1.05 / (3.14159265358979323846 / 6.0 * cm * cm * cm);
	const std::string bench = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "v", "kind": "vessel", "glassware": "measuring_cylinder", "volume_ml": 100, "wall": "glass", "wall_g": 80, "at": [5, 7], "contents": {"water": {"g": 90}, "polystyrene": {"g": 0.05, "particles": )" + std::to_string(static_cast<int64_t>(grains)) + "}}}]}";
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "stir", "vessel": "v", "on": true})", why), why);
	REQUIRE(l->command(R"({"do": "wait", "seconds": 60})", why));
	REQUIRE(l->command(R"({"do": "stir", "vessel": "v", "on": false})", why));
	REQUIRE(l->command(R"({"do": "wait", "seconds": 600})", why));
	const auto top = [&] { return l->view().items.at(0).cloud_ml; };
	const double a = top();
	REQUIRE(l->command(R"({"do": "wait", "seconds": 3600})", why));
	const double b = top(), ml_cm = 100.0 / 18.0; // (a 100 mL cylinder: some 18 cm of scale)
	const double stokes = 9.80665 * (1050.0 - 998.2) * 49e-12 / (18.0 * 1.0016e-3) * 100.0 * 3600.0 * ml_cm; // mL in an hour
	MESSAGE("the cloud's top " << a << " -> " << b << " mL in an hour; Stokes' some " << stokes);
	CHECK(l->view().items.at(0).suspended > 0.5);
	CHECK(a - b > 0.7 * stokes);
	CHECK(a - b < 1.4 * stokes);
}
