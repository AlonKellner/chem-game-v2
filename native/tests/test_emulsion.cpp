// Drops of one liquid in another (GAME_SPEC §6 "Drops", Stage 560): the laws against the batches and the tensions they are
// taken from (docs/DATA_SOURCES.md "Drops of one liquid in another"), at their conditions.
#include "chem/builtin_ids.hpp"
#include "chem/conduit.hpp"
#include "chem/emulsion.hpp"
#include "chem/thermo.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <vector>

using namespace chem;

namespace {

// Jeelani and Hartland 1998's decane in paraffin oil, in water (Mousavi et al. 2024, table 1 and figure 8a)
constexpr emulsion::Pair DECANE{ 837.3, 996.0, 1.26e-3, 1.0e-3, 52.4e-3 };
struct Run {
	double height, drop, share, meets_s, front_mm_s;
};
constexpr Run RUNS[] = { { 0.457, 847e-6, 0.3, 100, 0 }, { 0.686, 847e-6, 0.3, 140, 0 }, { 0.915, 847e-6, 0.3, 185, 8.0 },
	{ 0.915, 847e-6, 0.4, 245, 4.7 }, { 0.915, 680e-6, 0.5, 275, 1.9 }, { 0.915, 710e-6, 0.6, 305, 1.55 } };

// how long a batch takes to part, s, stepped by `dt`
double parts_in(const emulsion::Pair &pair, double height, double drop, double share, double dt, bool rising = true) {
	emulsion::Batch b;
	b.area_m2 = 1e-3;
	(rising ? b.light_m3 : b.dense_m3) = height * b.area_m2 * share;
	(rising ? b.dense_m3 : b.light_m3) = height * b.area_m2 * (1.0 - share);
	b.drop_m = drop;
	b.share = share;
	b.rising = rising;
	for (double t = dt; t < 1e5; t += dt) {
		const emulsion::Parted p = emulsion::part(pair, b, dt);
		if (p.done) {
			return t;
		}
		b.light_m3 -= p.light_m3;
		b.dense_m3 -= p.dense_m3;
		b.grown_m = p.grown_m;
	}
	return -1.0;
}

} // namespace

TEST_CASE("measured: a batch of oil drops in water parts in the time Jeelani and Hartland's did, six of them (Stage 560)") {
	double off = 0.0;
	for (const Run &r : RUNS) {
		const double t = parts_in(DECANE, r.height, r.drop, r.share, 0.5);
		INFO(r.height, " m, ", r.share, " oil: ", t, " s, measured ", r.meets_s);
		CHECK(std::fabs(std::log(t / r.meets_s)) < 0.20);
		off += std::log(t / r.meets_s) * std::log(t / r.meets_s);
		if (r.front_mm_s > 0.0) {
			const double front = 1e3 * emulsion::front_m_s(DECANE, r.drop, r.share, true);
			INFO("its front ", front, " mm/s, measured ", r.front_mm_s);
			CHECK(std::fabs(std::log(front / r.front_mm_s)) < 0.30);
		}
	}
	CHECK(std::sqrt(off / 6.0) < 0.12);
}

TEST_CASE("an emulsion parts in the same time by long steps as by short ones (Stage 560)") {
	for (const Run &r : { RUNS[2], RUNS[5] }) {
		const double fine = parts_in(DECANE, r.height, r.drop, r.share, 0.05);
		for (const double dt : { 1.0, 5.0, 20.0 }) {
			CHECK(std::fabs(parts_in(DECANE, r.height, r.drop, r.share, dt) - fine) < dt + 0.02 * fine);
		}
		CHECK(parts_in(DECANE, r.height, r.drop, r.share, 5e4) == doctest::Approx(5e4)); // (in one)
	}
}

TEST_CASE("an emulsion parts the faster the wider its drops, the shallower it stands and the stronger its field, and water's drops fall in oil (Stage 560)") {
	const double at = parts_in(DECANE, 0.1, 500e-6, 0.3, 0.05);
	CHECK(parts_in(DECANE, 0.1, 250e-6, 0.3, 0.05) > 1.2 * at); // (their merging holds it up: Leleu's cell parted in the same time at 650 and 800 a minute)
	CHECK(parts_in(DECANE, 0.2, 500e-6, 0.3, 0.05) > 1.2 * at);
	emulsion::Pair spun = DECANE;
	spun.field *= 1000.0;
	CHECK(parts_in(spun, 0.1, 500e-6, 0.3, 0.001) < 0.1 * at);
	const double falling = parts_in(DECANE, 0.1, 500e-6, 0.3, 0.05, false);
	CHECK(falling > 0.0);
	CHECK(falling < 10.0 * at);
	// a speck of a drop rises as Stokes has it (times the pair's own 0.65), a wide swarm of none hindered little
	const double d = 5e-6;
	CHECK(emulsion::front_m_s(DECANE, d, 1e-6, true) == doctest::Approx(0.65 * STANDARD_GRAVITY * 158.7 * d * d / (18.0 * 1e-3) * (3.0 * 2.26 / (2.0 + 3.0 * 1.26))).epsilon(0.02));
}

TEST_CASE("drops are broken to Hinze's size by the power put in, the same over one step as over many (Stage 560)") {
	const double hard = emulsion::broken_m(DECANE, 10.0, true);
	CHECK(hard == doctest::Approx(0.725 * std::pow(52.4e-3 / 996.0, 0.6) * std::pow(10.0, -0.4)));
	CHECK(hard > 5e-4);
	CHECK(hard < 1e-3);
	// measured: Leleu's cell, 650 to 800 a minute: 0.82, 0.77, 0.81 of the size (the power as the speed's cube)
	const double ratio = emulsion::broken_m(DECANE, std::pow(800.0 / 650.0, 3.0), true) / emulsion::broken_m(DECANE, 1.0, true);
	CHECK(std::fabs(ratio - 0.80) < 0.04);
	double d = 0.0;
	for (int i = 0; i < 100; ++i) {
		d = emulsion::stirred_m(DECANE, d, 10.0, 1e-4, 0.1, true);
	}
	CHECK(d == doctest::Approx(emulsion::stirred_m(DECANE, 0.0, 10.0, 1e-4, 10.0, true)).epsilon(1e-9));
	CHECK(d > hard);
	CHECK(d < 1.5 * hard); // (ten seconds of a hand's shake nearly does it)
	CHECK(emulsion::stirred_m(DECANE, d, 1.0, 1e-4, 10.0, true) == d); // a gentler one breaks none
}

TEST_CASE("measured: the tension between an alkane and water is Fowkes' law's within 4 mN/m at sixteen points; cyclohexane's and dodecane's, mercury's against water (Stage 560)") {
	// doi 10.1016/j.fluid.2014.06.018 (NIST ThermoML); the alkanes' own tensions Mulero, Cachadina and Parra's, N/m
	struct Alkane {
		double tc, a[3], n[3];
	};
	const Alkane hexane{ 507.82, { 0.210952, -0.158485, 0.0 }, { 1.0962, 1.05893, 1.0 } }, heptane{ 540.13, { 0.07765, -0.02599, 0.0 }, { 1.319, 1.6, 1.0 } },
			octane{ 569.32, { 0.34338, -0.50634, 0.2238 }, { 1.6607, 1.9632, 2.3547 } }, nonane{ 594.55, { 0.05388, 0.0, 0.0 }, { 1.262, 1.0, 1.0 } };
	struct Point {
		const Alkane &oil;
		double kelvin, mn_m;
	};
	const double water_part = builtin_species().solution().water_dispersion;
	CHECK(water_part == doctest::Approx(21.8e-3));
	double off = 0.0;
	const Point points[] = { { hexane, 298.15, 50.0 }, { hexane, 302.15, 49.7 }, { hexane, 315.65, 48.5 }, { hexane, 322.15, 47.9 }, { heptane, 298.15, 50.6 },
		{ heptane, 304.15, 50.1 }, { heptane, 314.15, 49.3 }, { heptane, 324.65, 48.4 }, { octane, 312.65, 50.5 }, { octane, 323.65, 49.7 }, { octane, 330.65, 48.8 },
		{ octane, 333.15, 48.0 }, { nonane, 303.15, 50.9 }, { nonane, 313.15, 50.0 }, { nonane, 324.15, 49.2 }, { nonane, 333.65, 48.4 } };
	for (const Point &p : points) {
		double own = 0.0;
		for (int i = 0; i < 3; ++i) {
			own += p.oil.a[i] * std::pow(1.0 - p.kelvin / p.oil.tc, p.oil.n[i]);
		}
		const double between = 1e3 * emulsion::tension_between(surface_tension(p.kelvin), water_part, own, own);
		INFO(p.kelvin, " K: ", between, " mN/m, measured ", p.mn_m);
		CHECK(std::fabs(between - p.mn_m) < 4.0);
		off += (between - p.mn_m) / 16.0;
	}
	CHECK(std::fabs(off) < 2.0);
	// the game's own pairs, from what a cell holds
	const auto cell = [](SpeciesId s) {
		CellState c;
		c.amount.assign(static_cast<size_t>(builtin_species().species_count()), 0);
		c.amount[static_cast<size_t>(s.index)] = 1000000000000;
		return c;
	};
	const auto between = [&](SpeciesId a, SpeciesId b, double kelvin) { return 1e3 * tension_between(builtin_species(), cell(a), cell(b), kelvin); };
	CHECK(std::fabs(between(builtin::cyclohexane, builtin::water, 298.15) - 49.5) < 2.0); // (47.9 +- 1.3 and 51.0 measured)
	CHECK(std::fabs(between(builtin::water, builtin::dodecane, 296.15) - 52.0) < 2.0);
	CHECK(std::fabs(between(builtin::mercury, builtin::water, 293.15) - 415.0) < 2.0);
}
