// (Stage 1177, GAME_SPEC §7) Pink rock salt: a trace of iron oxide shut in its crystals, kept in water full of salt and set
// free as fine specks where the crystals dissolve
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

Amount mol(double n) {
	return Amount{ static_cast<int64_t>(std::llround(n / MOL_PER_QUANTUM)) };
}
double molar_g(SpeciesId s) { return static_cast<double>(builtin_species().molar_mass_ug(s)) / 1e6; }

struct Glass {
	std::unique_ptr<Simulation> sim;
	CellId cell;
	double g(SpeciesId s) const { return static_cast<double>(sim->world().amount(cell, s).quanta) * MOL_PER_QUANTUM * molar_g(s); }
};

// 6 g of pink salt in millimetre grains, `white` g of table salt's grains and its ions `dissolved` g, in 50 g of water at 20 C
Glass glass(double white, double dissolved) {
	World::Builder b(builtin_species());
	Glass out;
	out.cell = b.add_cell("flask");
	const double pink = 6.0;
	b.set_amount(out.cell, builtin::water, mol(50.0 / 18.015)).set_temperature(out.cell, 293.15);
	b.set_amount(out.cell, builtin::pink_rock_salt, mol(pink / molar_g(builtin::pink_rock_salt))).set_particles(out.cell, builtin::pink_rock_salt, 5280);
	if (white > 0.0) {
		b.set_amount(out.cell, builtin::sodium_chloride, mol(white / 58.44)).set_particles(out.cell, builtin::sodium_chloride, 20000);
	}
	if (dissolved > 0.0) {
		b.set_amount(out.cell, builtin::sodium_ion, mol(dissolved / 58.44)).set_amount(out.cell, builtin::chloride_ion, mol(dissolved / 58.44));
	}
	const CellId bath = b.add_reservoir("bath", 293.15);
	b.add_edge(out.cell, bath, PHASES_NONE, 1.0);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_step_seconds(1.0);
	return out;
}
void run(Glass &t, int steps) {
	for (int i = 0; i < steps; ++i) {
		const Violations v = check_all(builtin_species(), t.sim->step(), t.sim->equilibria());
		REQUIRE_MESSAGE(v.empty(), v.front());
	}
}

} // namespace

TEST_CASE("pink rock salt: water with room takes the salt and leaves the iron oxide as fine specks; full salt water leaves the crystals whole (Stage 1177)") {
	Glass washed = glass(0.0, 0.0);
	const double held = 6.0 * molar_g(builtin::hematite) / molar_g(builtin::pink_rock_salt);
	run(washed, 7200);
	const int64_t specks = washed.sim->world().particles(washed.cell, builtin::hematite);
	MESSAGE("in water, two hours: " << washed.g(builtin::pink_rock_salt) << " g left, " << washed.g(builtin::hematite) << " g of iron oxide in " << specks << " grains");
	CHECK(washed.g(builtin::pink_rock_salt) < 0.01);
	CHECK(washed.g(builtin::hematite) == doctest::Approx(held).epsilon(0.01));
	CHECK(specks > 100000000); // (1.4 mg in specks of 1 um)

	// table salt stirred in till some is left over, two hours before
	Glass full = glass(3.0, 17.95);
	run(full, 7200);
	MESSAGE("in full salt water, two hours: " << full.g(builtin::pink_rock_salt) << " g left, " << full.g(builtin::sodium_chloride) << " g of white salt, " << full.g(builtin::hematite) << " g of iron oxide");
	CHECK(full.g(builtin::pink_rock_salt) == doctest::Approx(6.0).epsilon(0.02));
}
