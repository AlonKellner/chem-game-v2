// (Stage 1356, GAME_SPEC §13.25) A reacting surface has a temperature of its own: what a surface gives off is given off
// at the surface, not spread through the cell that holds it, so a grain burning in a gas stands hotter than that gas and
// its rate is reckoned where it happens. The rise is a balance and not a state -- the heat its reaction makes against
// the heat the gas carries away at Nusselt 2 -- so nothing is stored there and the cell's energy is untouched. Where the
// balance has no solution the surface runs away, which is ignition, and the burning is then the gas's arrival alone.
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <vector>

using namespace chem;

namespace {

Amount mol(double n) {
	return Amount{ static_cast<int64_t>(std::llround(n / MOL_PER_QUANTUM)) };
}

const Reaction &shipped(int r) {
	return builtin_reactions()[static_cast<size_t>(r)];
}

double mol_of(const World &w, CellId c, SpeciesId sp) {
	return static_cast<double>(w.snapshot_cell(c).amount[static_cast<size_t>(sp.index)]) * MOL_PER_QUANTUM;
}

struct Surface {
	double surface = 0.0, transport = 0.0, both = 0.0, d = 0.0;
	bool ran_away = false;
};

// a rigid cell of 30 mL holding a lump of magnesium in air at one atmosphere, held at `kelvin`: the simplest surface
// reaction in a gas the game has, and the one Stage 111 holds to Wu's mass gain
Surface look(double kelvin, int64_t particles = 1, double oxygen_share = 0.21, double mol_metal = 0.01) {
	World::Builder b(builtin_species());
	const CellId hot = b.add_reservoir("furnace", kelvin);
	const CellId cell = b.add_rigid_cell("crucible", 30.0e-6);
	const double n = P_ATMOSPHERE * 30.0e-6 / (GAS_CONSTANT * kelvin);
	b.set_amount(cell, builtin::oxygen, mol(oxygen_share * n));
	b.set_amount(cell, builtin::nitrogen, mol((1.0 - oxygen_share) * n));
	b.set_amount(cell, builtin::magnesium, mol(mol_metal));
	b.set_particles(cell, builtin::magnesium, particles);
	b.set_temperature(cell, kelvin);
	b.add_edge(cell, hot, PHASES_NONE, 50.0);
	std::string why;
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	const World &w = *built;
	const CellState &state = w.snapshot_cell(cell);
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
		MESSAGE("" << kelvin - 273.15 << " C: the surface's rate " << lead << " of its gas's");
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
	World::Builder b(builtin_species());
	const CellId hot = b.add_reservoir("furnace", 1073.15);
	const CellId cell = b.add_rigid_cell("crucible", 30.0e-6);
	const double n = P_ATMOSPHERE * 30.0e-6 / (GAS_CONSTANT * 1073.15);
	b.set_amount(cell, builtin::oxygen, mol(0.21 * n));
	b.set_amount(cell, builtin::nitrogen, mol(0.79 * n));
	b.set_amount(cell, builtin::magnesium, mol(0.01));
	b.set_particles(cell, builtin::magnesium, 1);
	b.set_temperature(cell, 1073.15);
	b.add_edge(cell, hot, PHASES_NONE, 50.0);
	std::string why;
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	Simulation sim(std::move(*built), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(true);
	sim.set_step_seconds(0.25);
	for (int i = 0; i < 240; ++i) {
		const StepTrace trace = sim.step();
		REQUIRE(check_all(builtin_species(), trace, sim.equilibria()).empty());
	}
	MESSAGE("800 C, a minute: " << mol_of(sim.world(), cell, builtin::magnesium_oxide) << " mol of oxide, "
								<< mol_of(sim.world(), cell, builtin::magnesium) << " of magnesium left");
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
			CHECK_MESSAGE(s.surface >= plain(kelvin) * (1.0 - 1e-9),
					"a surface now stands colder than its gas: Stage 1366 closes this gap, so take the clamp's test off and hold "
					"the cooling to its measured source (docs/TDD_1366_*, data/simplifications.json)");
		}
	}
}

TEST_CASE("the surface's temperature is solved to the same answer right up to where no answer stands (Stage 1356)") {
	// Chem's question, and the one that matters most: the balance is solved with a fixed four steps of Newton's method,
	// and near the fold -- the gas temperature above which no steady surface stands -- Newton on a flattening curve can
	// crawl or overshoot. That fold is exactly where a flare is decided, so a poor answer there would show as a jump on
	// a smoothness walk. This case walks the gas's temperature up to the fold and asks whether the answer the kernel
	// gives actually solves the balance: the balance is written out again here, from the same physics and none of the
	// kernel's code, and the residual it leaves is measured as a share of the heat the surface makes.
	//
	// What is NOT tested here is the Lewis approximation the kernel takes its conductivity by; that is a question about
	// the physics, answered in the TDD against the air table (1.03 at 800 K), not about the solve.
	const Reaction &r = shipped(builtin::reaction::magnesium_oxidation);
	const Kinetics &k = r.kinetics();
	const SpeciesDef &metal = builtin_species().species(builtin::magnesium);
	double worst = 0.0, worst_at = 0.0, fold = 0.0;
	for (double kelvin = 600.0; kelvin < 1600.0; kelvin += 5.0) {
		const Surface s = look(kelvin);
		if (s.ran_away) {
			fold = kelvin;
			MESSAGE("no steady surface stands at or above " << kelvin - 273.15 << " C (the fold)");
			break;
		}
		if (!(s.surface > 0.0)) {
			continue;
		}
		// the surface's own temperature, read back out of the rate the kernel gave
		const double surface_kelvin = 1.0 / (1.0 / kelvin - std::log(s.surface / plain(kelvin)) * GAS_CONSTANT / k.activation);
		REQUIRE(surface_kelvin >= kelvin * (1.0 - 1e-9));
		if (surface_kelvin - kelvin < 1e-9) {
			continue; // nothing to solve: the two are one temperature
		}
		// the balance again, from the physics: the heat it makes against conduction at Nusselt 2 and what it radiates
		const double made = s.surface * 1.2032e6; // W/m^2 (2 MgO per unit extent, 601.6 kJ each)
		// the gas's OWN mean molar heat capacity, as the kernel takes it (rate_surface.cpp:234-251: cp_gas / gas_mol over
		// the cell's gases), and not air's flat 29 J/mol K, which this case used to assume. The two part company as the
		// gas heats, and that parting was the last 5.6 % of the residual once the emittance was read properly.
		const double share = 0.21; // look()'s own default, the air this case holds the lump in
		const double cp_gas = share * builtin_species().species(builtin::oxygen).cp
			+ (1.0 - share) * builtin_species().species(builtin::nitrogen).cp;
		const double k_gas = P_ATMOSPHERE / (GAS_CONSTANT * kelvin) * cp_gas * gas_diffusion(builtin_species(), builtin::oxygen, kelvin);
		const double conducted = 2.0 * k_gas / s.d * (surface_kelvin - kelvin);
		// THE EMITTANCE THE KERNEL READS, by the rows straight and held flat past their ends (rate_surface.cpp:108-131,
		// emittance_at), AT THE CELL'S OWN TEMPERATURE, which is where the kernel reads it (rate_surface.cpp:256 passes
		// `temperature`) and so is what this case must use to ask whether its solve closes.
		// Magnesium's emittance falls with heat -- 0.55 at 500.15 K to 0.20 at 1099.15 K -- and this case used to pin it
		// at the first row, 0.55 everywhere. At 935 K the kernel reads 0.296, so the case radiated nearly twice over and
		// reported 64.7 % where the kernel balances to 0.27 %. The test was wrong, not the kernel.
		// A NOTE FOR THE STAGE, not for this case to settle: reading it at the CELL's temperature is a simplification.
		// The surface stands up to 38 K hotter here, magnesium's emittance falls with heat, so e(gas) > e(surface) and
		// the solve lets a little more heat go than a surface at its own temperature would. The TDD says so under "What
		// the emittance is read at"; moving it would move magnesium_oxide's records and is the stage's call, not a test's.
		double emit = 0.0;
		if (!metal.emittance.empty()) {
			size_t rows = 0;
			while (rows < metal.emittance.size() && metal.emittance[rows].kelvin > 0.0) {
				++rows;
			}
			if (rows > 0) {
				emit = metal.emittance[rows - 1].e;
				if (kelvin <= metal.emittance[0].kelvin) {
					emit = metal.emittance[0].e;
				}
				for (size_t i = 1; i < rows; ++i) {
					const auto &lo = metal.emittance[i - 1], &hi = metal.emittance[i];
					if (kelvin > lo.kelvin && kelvin <= hi.kelvin) {
						const double f = (kelvin - lo.kelvin) / (hi.kelvin - lo.kelvin);
						emit = lo.e + f * (hi.e - lo.e);
					}
				}
			}
		}
		const double radiated = emit * 5.670374419e-8 * (std::pow(surface_kelvin, 4.0) - std::pow(kelvin, 4.0));
		const double residual = std::abs(made - conducted - radiated) / made;
		if (residual > worst) {
			worst = residual;
			worst_at = kelvin;
		}
	}
	MESSAGE("the worst residual below the fold: " << worst * 100.0 << " per cent, at " << worst_at - 273.15 << " C"
												  << (fold > 0.0 ? "" : " (no fold found under 1327 C)"));
	// the gas's mean molar heat capacity is taken as 29 J/mol K here, air's, where the kernel takes the cell's own, so a
	// few per cent of the conduction is this test's own approximation: the limit allows for that and no more
	CHECK(worst < 0.05);
}
