// A protein in a spun column (GAME_SPEC §6 "A front kept inside a layer", Stage 546; T-SEP-10): horse oxyhaemoglobin in an
// analytical cell, a sector of 2.5 degrees and 12 mm, against what its sources measured
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <vector>

using namespace chem;

namespace {

constexpr double PI = 3.14159265358979323846, T20 = 293.15;
constexpr double MENISCUS = 0.060, FOOT = 0.072; // m from the axis
constexpr double BREADTH = 2.5 * PI / 180.0 * 0.012; // a sector's angle by the cell's depth: its cross-section a metre of radius

struct Cell {
	CellId top;
	std::unique_ptr<Simulation> sim;
	double height = FOOT - MENISCUS;
	CellId layer() const { return CellId{ top.index + 1 }; }
	// (its liquid rises into the column's top cell)
	double at(double radius) { return sim->profile(top, builtin::haemoglobin, FOOT - radius); }
};

Cell cell(double g_per_l, double meniscus = MENISCUS) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	Cell out;
	out.height = FOOT - meniscus;
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, Amount{ 600000000 }).set_amount(air, builtin::oxygen, Amount{ 160000000 }).set_temperature(air, T20);
	const double m3 = 0.5 * BREADTH * (FOOT * FOOT - meniscus * meniscus);
	out.top = b.add_rigid_cell("cell", 1.02 * m3);
	b.add_edge(out.top, air, PHASES_GAS);
	b.set_amount(out.top, builtin::glass, Amount{ 20000000000 }).set_temperature(out.top, T20);
	CellId over = out.top;
	for (int i = 0; i < 4; ++i) {
		const CellId layer = b.add_layer_cell("layer " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		over = layer;
	}
	b.set_column(out.top, BREADTH * 0.5 * (FOOT + meniscus));
	// its shape: the volume under each height over the foot, the sector narrowing toward the axis
	std::vector<double> shape;
	const double rise = 1e-4;
	for (int i = 0; i <= 130; ++i) {
		const double r = FOOT - rise * i;
		shape.push_back(0.5 * BREADTH * (FOOT * FOOT - r * r));
	}
	b.set_column_shape(out.top, rise, shape);
	const double litres = m3 * 1000.0;
	b.set_amount(out.layer(), builtin::water, Amount{ std::llround(litres * 998.2 / 18.015 * 1e12) })
			.set_amount(out.layer(), builtin::haemoglobin, Amount{ std::llround(g_per_l * litres / 64641.0 * 1e12) })
			.set_temperature(out.layer(), T20);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>{});
	return out;
}

} // namespace

TEST_CASE("measured: haemoglobin falls in a spun column at Squire and Himmel's sedimentation, and spreads at their diffusion (Stage 546)") {
	const double w = 60000.0 * 2.0 * PI / 60.0, w2 = w * w;
	for (const double step : { 10.0, 300.0 }) {
		CAPTURE(step);
		Cell c = cell(0.3);
		REQUIRE(c.sim->world().set_field(c.top, w2 * MENISCUS, w2) == Refusal::None);
		c.sim->set_step_seconds(step);
		const auto where = [&](double part) { // the radius at which it passes `part` of its plateau, ahead of the front
			const double plateau = c.at(FOOT - 0.0015);
			double r = MENISCUS;
			while (r < FOOT && c.at(r) < part * plateau) {
				r += 1e-5;
			}
			return r;
		};
		double at[2] = {}, wide[2] = {}, t = 0.0;
		for (int k = 0; k < 2; ++k) {
			for (; t < 2400.0 * (k + 1) - 1e-6; t += step) {
				const StepTrace trace = c.sim->step();
				const Violations v = check_all(builtin_species(), trace, {});
				REQUIRE_MESSAGE(v.empty(), v.front());
			}
			at[k] = where(0.5);
			wide[k] = (where(0.75) - where(0.25)) / (2.0 * 0.67448975);
		}
		const double s = std::log(at[1] / at[0]) / (w2 * 2400.0), k = 2.0 * s * w2;
		const double d = (wide[1] * wide[1] * std::exp(-k * 4800.0) - wide[0] * wide[0] * std::exp(-k * 2400.0)) * k / (2.0 * (std::exp(-k * 2400.0) - std::exp(-k * 4800.0)));
		MESSAGE("step " << step << " s: s " << s * 1e13 << " S, D " << d * 1e11 << "e-11 m2/s");
		// s = M D (1 - v rho) / RT, Svedberg's: from their D and v, 4.0 S; they measured 4.22 (their own 5.2 % between the two)
		CHECK(s * 1e13 == doctest::Approx(4.22).epsilon(0.06));
		CHECK(d * 1e11 == doctest::Approx(6.02).epsilon(0.05));
	}
}

TEST_CASE("measured: haemoglobin spun to rest weighs its molar mass by ln c against r^2 (Stage 546)") {
	const double w = 12000.0 * 2.0 * PI / 60.0, w2 = w * w;
	Cell c = cell(0.3, 0.069);
	REQUIRE(c.sim->world().set_field(c.top, w2 * 0.069, w2) == Refusal::None);
	c.sim->set_step_seconds(1800.0);
	for (int i = 0; i < 96; ++i) { // two days
		const StepTrace trace = c.sim->step();
		const Violations v = check_all(builtin_species(), trace, {});
		REQUIRE_MESSAGE(v.empty(), v.front());
	}
	const double r1 = 0.0692, r2 = 0.0718, slope = std::log(c.at(r2) / c.at(r1)) / (r2 * r2 - r1 * r1);
	const double mass = 2.0 * GAS_CONSTANT * T20 * slope / (w2 * (1.0 - 0.750e-3 * 998.2));
	MESSAGE("M " << mass * 1000.0 << " g/mol");
	CHECK(mass * 1000.0 == doctest::Approx(64610.0).epsilon(0.01)); // (Squire and Himmel's, by its composition)
}
