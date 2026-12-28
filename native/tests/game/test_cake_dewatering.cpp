// A filter cake's capillary pressure curve (GAME_SPEC §11 A wet solid holds its liquid; Stage 773): Wakeman's, as a
// Virginia Tech dissertation's chapter 5 (pp. 198-199, eqs. 21-24), Urwin et al. 2023 (Chem. Eng. Res. Des. 196, p. 738,
// eqs. 16, 18-20) and le Roux 2003 (pp. 18-19, eq. 2.12; p. 23) give it (docs/DATA_SOURCES.md, A cake sucked on a frit)
#include "lab/glassware.hpp"

#include <doctest/doctest.h>

#include <cmath>

using namespace lab;

TEST_CASE("measured: a cake's breakthrough pressure is the chapter's five coal cakes', alpha (1 - e) sigma cos(theta) / (e d) (Stage 773)") {
	// the dissertation's chapter 5, its table of five coal cakes (Span 80 at 0 to 5 lb/ton): porosity 0.41 and its
	// breakthrough constant 0.83 (fine coal's) for all; each one's contact angle, filtrate surface tension, Kozeny mean
	// diameter and the breakthrough pressure it gives
	struct Row {
		double degrees, sigma, um, kpa;
	};
	const Row rows[] = { { 21, 0.072, 2.7, 29.3 }, { 59, 0.068, 5.1, 8.2 }, { 72, 0.063, 9.3, 2.5 }, { 83, 0.060, 12.5, 0.8 }, { 88, 0.056, 13.7, 0.2 } };
	for (const Row &r : rows) {
		CAPTURE(r.degrees);
		const double theta = r.degrees * 3.14159265358979323846 / 180.0;
		const double kpa = glass::breakthrough_pa(0.83, 0.41, r.sigma, std::cos(theta), r.um * 1e-6) * 1e-3;
		// within what its printed figures allow: half its last digit, and its inputs' (a diameter to 0.1 um, a tension to
		// 0.001 N/m, an angle to a degree: near 90 degrees its cosine is known to a quarter)
		const double allowed = 0.05 + kpa * (0.05 / r.um + 0.0005 / r.sigma + std::tan(theta) * 0.5 * 3.14159265358979323846 / 180.0);
		MESSAGE(r.degrees << " degrees: " << kpa << " kPa (the table: " << r.kpa << ")");
		CHECK(std::fabs(kpa - r.kpa) <= allowed);
	}
}

TEST_CASE("measured: a cake keeps its pores full under its breakthrough pressure, and over it falls towards its irreducible saturation, no less than 0.155 (Stage 773)") {
	const glass::CakeDewatering &w = glass::cake_dewatering();
	// the sources' constants: sand's breakthrough constant 4.6 and pore size distribution index 5 (Wakeman's, le Roux
	// p. 23; the chapter p. 198), S_inf = 0.155 (1 + 0.031 N_cap^-0.49) over N_cap 1e-5 to 0.14 (the chapter, eqs. 23-24)
	CHECK(w.breakthrough == 4.6);
	CHECK(w.pore_index == 5.0);
	CHECK(w.irreducible == 0.155);
	CHECK(w.irreducible_coefficient == 0.031);
	CHECK(w.irreducible_power == -0.49);
	CHECK(w.capillary_least == 1e-5);
	CHECK(w.capillary_most == 0.14);
	// a cake of 100 um sand, 0.4 porous, 2 cm deep, under water (0.072 N/m)
	const double grain = 100e-6, porosity = 0.4, depth = 0.02, sigma = 0.072;
	const double pb = glass::breakthrough_pa(w.breakthrough, porosity, sigma, 1.0, grain);
	CHECK(glass::cake_saturation(grain, depth, porosity, 0.99 * pb, sigma, w.breakthrough, 1.0) == 1.0); // (no air enters)
	CHECK(glass::cake_saturation(grain, depth, porosity, pb, sigma, w.breakthrough, 1.0) == 1.0);
	double was = 1.0;
	for (double over = 1.01; over < 1e4; over *= 1.5) {
		CAPTURE(over);
		const double s = glass::cake_saturation(grain, depth, porosity, over * pb, sigma, w.breakthrough, 1.0);
		CHECK(s < was); // (falling as the pressure grows)
		CHECK(s >= w.irreducible);
		was = s;
	}
	// towards its irreducible saturation: (S - S_inf) / (1 - S_inf) = (P_b / dP)^5, a straight line of slope 5 in
	// -ln S_R against ln(dP / P_b) (le Roux, p. 19)
	const auto reduced = [&](double over) {
		const double pa = over * pb;
		const double n = glass::capillary_number(porosity, grain, depth, pa, sigma, 1.0);
		const double least = 0.155 * (1.0 + 0.031 * std::pow(n, -0.49));
		return (glass::cake_saturation(grain, depth, porosity, pa, sigma, w.breakthrough, 1.0) - least) / (1.0 - least);
	};
	CHECK(-std::log(reduced(4.0)) / std::log(4.0) == doctest::Approx(5.0).epsilon(1e-9));
	CHECK(reduced(1000.0) < 1e-14);
}

TEST_CASE("measured: a porosity-4 frit passes its chart's dry air, and a suction flask's pump draws 400 L an hour (Stage 773)") {
	// ROBU's dry-air chart (Durchflussraten 12/2010 Rev. A, p. 2), porosity 4: some 19 L/min through a 30 mm disc at
	// 850 mbar across it, read to the chart's own grid (its diagrams "only of approximate value": 15 %); BRAND's water jet
	// pump, approx. 400 L/h of air against the atmosphere
	const lab::glass::Vessel *g = lab::glass::find("filter_crucible", 30);
	REQUIRE(g != nullptr);
	const double disc_cm2 = 3.14159265358979323846 * 1.5 * 1.5;
	CHECK(g->frit_air_l_min_cm2_bar * disc_cm2 * 0.85 == doctest::Approx(19.0).epsilon(0.15));
	CHECK(g->pump_l_min * 60.0 == doctest::Approx(400.0).epsilon(0.01));
	// the crucible's own frit passes several times what the pump draws: the pump sets the flow
	CHECK(g->frit_air_l_min_cm2_bar * g->frit_area * g->suction_bar > 3.0 * g->pump_l_min);
}
