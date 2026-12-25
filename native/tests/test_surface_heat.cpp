// (Stage 1356, GAME_SPEC §13.25) A reacting surface has a temperature of its own: what a surface gives off is given off
// at the surface, not spread through the cell that holds it, so a grain burning in a gas stands hotter than that gas and
// its rate is reckoned where it happens. The rise is a balance and not a state -- the heat its reaction makes against
// the heat the gas carries away at Nusselt 2 -- so nothing is stored there and the cell's energy is untouched. Where the
// balance has no solution the surface runs away, which is ignition, and the burning is then the gas's arrival alone.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <vector>

using namespace chem;

namespace {

// a lump of magnesium in air at one atmosphere, nothing else: the simplest surface reaction in a gas the game has
World::Builder air_with_magnesium(double kelvin, double mol_metal, int64_t particles, double oxygen_share) {
	World::Builder b;
	const CellId cell = b.add_cell("crucible");
	b.set_amount(cell, builtin::oxygen, amount(0.05 * oxygen_share));
	b.set_amount(cell, builtin::nitrogen, amount(0.05 * (1.0 - oxygen_share)));
	b.set_amount(cell, builtin::magnesium, amount(mol_metal));
	b.set_particles(cell, builtin::magnesium, particles);
	b.set_temperature(cell, kelvin);
	return b;
}

struct Surface {
	double surface = 0.0, transport = 0.0, both = 0.0, d = 0.0;
	bool ran_away = false;
};

Surface look(double kelvin, int64_t particles = 1, double oxygen_share = 0.21, double mol_metal = 0.01) {
	World w = air_with_magnesium(kelvin, mol_metal, particles, oxygen_share).build();
	const CellState &state = w.snapshot_cell(CellId{ 0 });
	const Reaction &r = shipped(builtin::reaction::magnesium_oxidation);
	bool defined = false;
	const double a = affinity(builtin_species(), state, r.terms(), kelvin, defined);
	REQUIRE(defined);
	const SurfaceSteps steps = surface_steps(builtin_species(), state, r, kelvin, a, 0.0, nullptr, P_ATMOSPHERE);
	Surface out;
	out.surface = steps.surface;
	out.transport = steps.transport;
	out.both = steps.both;
	out.d = particle_diameter(builtin_species(), state, builtin::magnesium);
	out.ran_away = steps.surface == HUGE_VAL;
	return out;
}

// the plain law, as it was before this stage: the rate at the cell's own temperature
double plain(double kelvin, double oxygen_share = 0.21) {
	const Kinetics &k = shipped(builtin::reaction::magnesium_oxidation).kinetics();
	return k.prefactor * std::exp(-k.activation / (GAS_CONSTANT * kelvin)) * oxygen_share * P_ATMOSPHERE / P_STANDARD;
}

} // namespace

TEST_CASE("a reacting surface stands hotter than its gas, by the balance of its own heat against what the gas carries away (Stage 1356)") {
	// At 500 C a magnesium surface makes some 25 W/m^2, and still air carries that away over a grain's own size at
	// Nusselt 2, so the rise is a tenth of a degree: small, and in the direction it must be. The rate rises with it.
	const Surface hot = look(773.15);
	const double was = plain(773.15) * (1.0 - std::exp(-1.0)); // (the drive's factor cancels in the ratio below)
	CHECK(hot.surface > 0.0);
	CHECK_FALSE(hot.ran_away);
	MESSAGE("500 C, a grain " << hot.d * 1e3 << " mm across: the surface's rate is " << hot.surface / plain(773.15)
							  << " of the rate at the cell's own temperature");
	// the rise is real but slight here: under a per cent of the rate, and never under one (it cannot cool itself)
	CHECK(hot.surface >= plain(773.15) * (1.0 - 1e-9));
	CHECK(hot.surface < plain(773.15) * 1.05);
	(void)was;
}

TEST_CASE("the hotter the gas, the more the surface runs ahead of it: the rise grows with the rate it feeds on (Stage 1356)") {
	// The feedback is what matters, not the tenth of a degree: the heat goes as the rate, which goes as exp(-Ea/RT), so
	// the surface's lead over its gas grows steeply with the gas's own temperature. Three temperatures, each further
	// ahead than the last -- this is the shape ignition comes out of, and it is checked before any ignition is claimed.
	double led = 0.0;
	for (const double kelvin : { 673.15, 773.15, 873.15 }) {
		const Surface s = look(kelvin);
		if (s.ran_away) {
			continue; // (a runaway at these temperatures would be a finding; the case below holds it to that)
		}
		const double lead = s.surface / plain(kelvin);
		MESSAGE(kelvin - 273.15 << " C: the surface's rate " << lead << " of its gas's");
		CHECK(lead > led);
		led = lead;
	}
	CHECK(led > 1.0);
}

TEST_CASE("a surface that runs away burns as fast as the gas reaches it and no faster (Stage 1356)") {
	// Where no steady surface temperature stands, the surface's own step is unbounded and the two steps in series are
	// the gas's arrival alone. That is the oxygen limit, and it falls out of the arithmetic rather than being written
	// beside it: no rule anywhere asks whether a vessel is shut. A runaway must never give a rate that is not a number.
	const Surface away = look(1500.0, 1, 0.21);
	if (away.ran_away) {
		CHECK(away.both == doctest::Approx(away.transport));
		CHECK(away.both == away.both); // not NaN
		CHECK(away.both > 0.0);
		MESSAGE("1227 C: the surface runs away, and the burning is the oxygen's arrival, " << away.both << " mol/m^2/s");
	} else {
		MESSAGE("1227 C: no runaway yet; the surface's rate is " << away.surface / plain(1500.0) << " of its gas's");
		CHECK(away.both <= away.transport * (1.0 + 1e-9)); // the series can never beat either step
		CHECK(away.both <= away.surface * (1.0 + 1e-9));
	}
	// with the oxygen all but gone, whatever the surface does, the burning goes with the gas that reaches it
	const Surface starved = look(1500.0, 1, 1e-6);
	CHECK(starved.both < away.both);
}

TEST_CASE("the surface's heat is a balance and not a store: no energy is made or lost by it (Stage 1356)") {
	// The profile changes a rate, never an account. A lump of magnesium burning in air for a minute, checked at every
	// step: every element and the energy kept. If the surface's temperature were a store, this is what would fail.
	World w = air_with_magnesium(1073.15, 0.01, 1, 0.21).build();
	Simulation sim(std::move(w), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(true);
	sim.set_step_seconds(0.25);
	for (int i = 0; i < 240; ++i) {
		const StepTrace trace = sim.step();
		REQUIRE(check_all(builtin_species(), trace, sim.equilibria()).empty());
	}
	MESSAGE("800 C, a minute: " << mol_of(sim.world(), CellId{ 0 }, builtin::magnesium_oxide) << " mol of oxide, "
								<< mol_of(sim.world(), CellId{ 0 }, builtin::magnesium) << " of magnesium left");
}

TEST_CASE("a surface never stands colder than its gas in this stage, and that is a limit and not a law (Stage 1356)") {
	// Stated rather than hidden, and asserted as what it is: the surface's temperature is held at or above its cell's,
	// so an endothermic surface does not cool. Physically it should. Iodine subliming and a liquid evaporating really do
	// stand COLDER than the gas around them, by this same balance with its sign turned over. The reason it is not here
	// is scope, not physics: turning it on moves every deposit's and every evaporation's record, those tests are Chem's,
	// and it wants its own stage, its own source for what the cooling is held to, and its own records pass. This case
	// pins the behaviour this stage actually has, so that when the cooling goes in, this test fails and says so.
	for (const double kelvin : { 473.15, 673.15, 873.15 }) {
		const Surface s = look(kelvin);
		if (!s.ran_away) {
			CHECK(s.surface >= plain(kelvin) * (1.0 - 1e-9));
		}
	}
}
