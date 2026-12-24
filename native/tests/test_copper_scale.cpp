// (Stage 1168, GAME_SPEC §7 Scale) Copper turning black in air through its own coat, held to Zhu, Mimura, Lim, Isshiki and
// Jiang 2006 (Metall. Mater. Trans. A 37A, 1231) and to Wang and Cho 2009 (ISIJ Int. 49, 1926)
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <vector>

using namespace chem;

namespace {

constexpr double METAL = 0.01, CU = 63.546, O = 15.999; // mol; g/mol

Amount mol(double n) {
	return Amount{ static_cast<int64_t>(std::llround(n / MOL_PER_QUANTUM)) };
}
double volume_cm3() { return METAL * CU / 8.96; }
int64_t grains_of(double um) { return static_cast<int64_t>(std::llround(volume_cm3() / (3.14159265358979 / 6.0 * std::pow(um * 1e-4, 3.0)))); }

struct Furnace {
	std::unique_ptr<Simulation> sim;
	CellId cell;
	double share() const { return static_cast<double>(sim->world().amount(cell, builtin::copper_oxide).quanta) / static_cast<double>(mol(METAL).quanta); }
};

// copper grains `um` across in `oxygen` mol of oxygen and `nitrogen` of nitrogen, held at `celsius`
Furnace furnace(double celsius, double um, double oxygen, double nitrogen, double seconds) {
	World::Builder b(builtin_species());
	Furnace out;
	out.cell = b.add_cell("tube");
	b.set_amount(out.cell, builtin::copper, mol(METAL)).set_particles(out.cell, builtin::copper, grains_of(um)).set_temperature(out.cell, celsius + 273.15);
	if (oxygen > 0.0) {
		b.set_amount(out.cell, builtin::oxygen, mol(oxygen));
	}
	if (nitrogen > 0.0) {
		b.set_amount(out.cell, builtin::nitrogen, mol(nitrogen));
	}
	const CellId bath = b.add_reservoir("bath", celsius + 273.15);
	b.add_edge(out.cell, bath, PHASES_NONE, 1000.0);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_step_seconds(seconds);
	return out;
}
void run(Furnace &t, int steps) {
	for (int i = 0; i < steps; ++i) {
		const Violations v = check_all(builtin_species(), t.sim->step(), t.sim->equilibria());
		REQUIRE_MESSAGE(v.empty(), v.front());
	}
}

} // namespace

TEST_CASE("measured: copper's coat takes up oxygen at Zhu and others' parabolic constants, 500 to 900 C, and Wang and Cho's (Stage 1168)") {
	// grains so wide (4 mm) that a thin coat is flat; (oxygen taken a cm^2)^2 over the time, g^2/(cm^4 s), against 99.99 %
	// copper's points in their figure 3 (0.1 MPa of oxygen) and, where they went, Wang and Cho's in a fifth of an atmosphere
	const struct {
		double celsius, zhu, wang; // 0: none
	} rows[] = { { 500, 1.3e-10, 1.25e-10 }, { 600, 5.9e-10, 6.1e-10 }, { 700, 3.2e-9, 2.33e-9 }, { 800, 1.1e-8, 0 }, { 900, 2.6e-8, 0 } };
	const double um = 4000.0, area = 6.0 * volume_cm3() / (um * 1e-4); // cm^2
	for (const auto &r : rows) {
		Furnace t = furnace(r.celsius, um, 1.0, 0.0, 60.0);
		run(t, 60);
		const double gain = t.share() * METAL * O / area, kp = gain * gain / 3600.0;
		MESSAGE(r.celsius << " C: " << kp << " against " << r.zhu << " and " << r.wang);
		CHECK(kp / r.zhu > 1.0 / 1.6);
		CHECK(kp / r.zhu < 1.6);
		if (r.wang > 0.0) {
			CHECK(kp / r.wang > 1.0 / 1.6);
			CHECK(kp / r.wang < 1.6);
		}
	}
}

TEST_CASE("copper's scale: fine powder turns through, a thick piece is only coated; the same in long steps as in short ones; none without oxygen, none in the cold (Stage 1168)") {
	Furnace fine = furnace(800, 20, 1.0, 0.0, 10.0), thick = furnace(800, 2000, 1.0, 0.0, 10.0);
	run(fine, 60);
	run(thick, 60);
	MESSAGE("ten minutes at 800 C: 20 um " << fine.share() << ", 2 mm " << thick.share());
	CHECK(fine.share() == doctest::Approx(1.0));
	CHECK(thick.share() < 0.05);
	CHECK(thick.share() > 0.005);
	Furnace few = furnace(800, 100, 1.0, 0.0, 300.0), many = furnace(800, 100, 1.0, 0.0, 1.0);
	run(few, 2);
	run(many, 600);
	MESSAGE("100 um: " << few.share() << " in two steps, " << many.share() << " in 600");
	CHECK(few.share() == doctest::Approx(many.share()).epsilon(0.02));
	Furnace alone = furnace(800, 20, 0.0, 1.0, 60.0), cold = furnace(20, 20, 1.0, 0.0, 60.0);
	run(alone, 60);
	run(cold, 60);
	MESSAGE("an hour in nitrogen at 800 C " << alone.share() << "; in oxygen at 20 C " << cold.share());
	CHECK(alone.share() == 0.0);
	CHECK(cold.share() < 1e-6);
}
