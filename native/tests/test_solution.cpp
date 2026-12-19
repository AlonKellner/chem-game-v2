// Solutions and crystals (GAME_SPEC §9): dissolved species, the surface rate
// law, nucleation and particle counts, the pentahydrate and its dehydration.
#include "chem/builtin_ids.hpp"
#include "tables.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <thread>
#include <utility>
#include <vector>

using namespace chem;

namespace {

Amount mol(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a;
}

double temperature(const World &world, CellId cell) {
	double kelvin = 0.0;
	REQUIRE(world.temperature(cell, kelvin));
	return kelvin;
}

World build(World::Builder &b) {
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	return std::move(*world);
}

std::vector<Reaction> shipped() {
	return std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end());
}

const Reaction &reaction(int index) {
	return builtin_reactions()[static_cast<size_t>(index)];
}

// mol of a dissolved species per kg of the cell's water
double molality(const World &world, CellId cell, SpeciesId solute) {
	return testing::formula_mol(builtin_species(), world.snapshot_cell(cell), solute) / (world.amount(cell, builtin::water).mol() * 0.018015);
}

// the acid's hydrogen a state holds (Stage 63): free and in the bisulfate, less what water's ionisation and copper's
// hydrolysis account for (H+ + HSO4- - OH- - CuOH+), by the balance of protons
double acid_hydrogen(const CellState &c) {
	const auto n = [&](SpeciesId s) { return static_cast<double>(c.amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM; };
	return n(builtin::hydrogen_ion) + n(builtin::hydrogen_sulfate_ion) - n(builtin::hydroxide_ion) - n(builtin::copper_hydroxide_ion);
}

// a species' moles; a retired formula unit's as its ions make whole (Stage 63)
double held(const World &world, CellId cell, SpeciesId s) {
	return testing::formula_mol(builtin_species(), world.snapshot_cell(cell), s);
}

// the crystallisation with a fast surface, to reach equilibrium quickly (stirred hard too: GAME_SPEC §7's transport)
Reaction fast_crystallisation() {
	std::string why;
	auto r = Reaction::make(builtin_species(), "crystallisation", reaction(builtin::reaction::pentahydrate_crystallization).terms(), &why,
			surface(builtin::copper_sulfate_pentahydrate, 10.0, 0.0, SpeciesId{}, 1e9, 3.0));
	REQUIRE_MESSAGE(r.has_value(), why);
	return *r;
}

// a beaker of solution with an excess of crystals, held at a temperature
struct Saturated {
	CellId cell;
	Simulation sim;
};
Saturated saturated(double kelvin, double dissolved) {
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("beaker");
	const CellId bath = b.add_reservoir("bath", kelvin);
	b.add_edge(cell, bath, PHASES_NONE, 500.0);
	b.set_amount(cell, builtin::water, mol(100.0 / 18.015)).set_amount(cell, builtin::copper_sulfate_pentahydrate, mol(1.0));
	b.set_particles(cell, builtin::copper_sulfate_pentahydrate, 1000000);
	if (dissolved > 0.0) {
		b.set_amount(cell, builtin::copper_sulfate_aq, mol(dissolved));
	}
	b.set_amount(cell, builtin::glass, mol(1.0)).set_temperature(cell, kelvin);
	World world = build(b);
	REQUIRE(world.set_stirring(cell, 1.0) == Refusal::None); // stirred hard (Stage 57: 10 W/kg; until then a mixing of 1000)
	Simulation sim(std::move(world), { fast_crystallisation() });
	sim.set_checking(true);
	return Saturated{ cell, std::move(sim) };
}

} // namespace

TEST_CASE("solution: the data oracle: saturated copper sulfate against the handbook's solubility (Stage 19)") {
	// K1. g of CuSO4 per 100 g of water (CRC Handbook, mass % converted), from
	// an excess of the pentahydrate dissolving. The dissolved salt's enthalpy,
	// entropy and heat capacity were fitted to the points from 0 to 90 C
	// (docs/DATA_SOURCES.md): three numbers for eleven points; 100 C is beyond
	// the fit, where the pentahydrate is metastable.
	const struct {
		double celsius, grams;
	} handbook[] = { { 0.0, 14.16 }, { 10.0, 16.82 }, { 20.0, 20.05 }, { 25.0, 21.95 }, { 30.0, 23.92 }, { 40.0, 28.53 }, { 50.0, 34.05 },
		{ 60.0, 40.45 }, { 70.0, 47.93 }, { 80.0, 56.99 }, { 90.0, 67.50 }, { 100.0, 76.99 } };
	for (const auto &row : handbook) {
		Saturated s = saturated(row.celsius + 273.15, 0.0);
		for (int step = 0; step < 60 * 600; ++step) {
			s.sim.step();
		}
		const double grams = molality(s.sim.world(), s.cell, builtin::copper_sulfate_aq) * 159.602 / 10.0;
		CAPTURE(row.celsius);
		CHECK(grams == doctest::Approx(row.grams).epsilon(0.03));
		CHECK(std::abs(temperature(s.sim.world(), s.cell) - (row.celsius + 273.15)) < 1e-6);
		// D3: saturated, nothing moves
		const Snapshot rest = s.sim.world().snapshot();
		for (int step = 0; step < 2000; ++step) {
			REQUIRE(s.sim.step().ledger.empty());
		}
		CHECK(s.sim.world().snapshot() == rest);
	}
}

TEST_CASE("solution: saturation is the same from above and from below (Stage 6)") {
	Saturated under = saturated(293.15, 0.0);
	Saturated over = saturated(293.15, 0.36); // 3.6 mol/kg, nearly three times saturation
	for (int step = 0; step < 60 * 600; ++step) {
		under.sim.step();
		over.sim.step();
	}
	const double from_below = molality(under.sim.world(), under.cell, builtin::copper_sulfate_aq);
	const double from_above = molality(over.sim.world(), over.cell, builtin::copper_sulfate_aq);
	CHECK(from_above == doctest::Approx(from_below).epsilon(1e-9));
	CHECK(over.sim.world().amount(over.cell, builtin::copper_sulfate_pentahydrate).mol() > 1.0); // it crystallised
	CHECK(under.sim.world().amount(under.cell, builtin::copper_sulfate_pentahydrate).mol() < 1.0); // it dissolved
}

TEST_CASE("solution: dissolving the pentahydrate cools the solution (Stage 6)") {
	// adiabatic: the heat of solution comes out of the water (Stage 341: +7.39 kJ/mol to infinite dilution, the fit's;
	// and its heat of dilution back to 0.47 mol/kg)
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("beaker");
	b.set_amount(cell, builtin::water, mol(100.0 / 18.015)).set_amount(cell, builtin::copper_sulfate_pentahydrate, mol(0.05));
	b.set_particles(cell, builtin::copper_sulfate_pentahydrate, 100000).set_temperature(cell, 298.15);
	World world = build(b);
	REQUIRE(world.set_stirring(cell, 1.0) == Refusal::None); // stirred hard (Stage 57: 10 W/kg; until then a mixing of 1000)
	Simulation sim(std::move(world), { fast_crystallisation() });
	sim.set_checking(true);
	const Totals genesis = totals(builtin_species(), sim.world().snapshot());
	for (int step = 0; step < 6000; ++step) {
		sim.step();
	}
	CHECK(sim.world().amount(cell, builtin::copper_sulfate_pentahydrate).quanta == 0); // all of it: 0.47 mol/kg is under saturation
	CHECK(sim.world().particles(cell, builtin::copper_sulfate_pentahydrate) == 0); // X1
	CHECK(held(sim.world(), cell, builtin::copper_sulfate_aq) == doctest::Approx(0.05).epsilon(1e-12));
	// 0.05 mol * its heat of solution at infinite dilution, and (Stage 341) the solution's excess heat, its heat of
	// dilution from there, over the solution's heat capacity (its excess's with it)
	const double heat = -843165.0 + 5.0 * -285830.0 - -2279700.0;
	CHECK(heat == doctest::Approx(7385.0));
	const CellState after = sim.world().snapshot_cell(cell);
	const MatterSums sums = matter_sums(builtin_species(), after);
	const double capacity = thermal_state(builtin_species(), after).heat_capacity;
	MESSAGE("the excess's heat at 0.47 mol/kg: " << sums.excess / 0.05 << " J per mol of the salt; the water cools " << 298.15 - temperature(sim.world(), cell) << " K");
	CHECK(sums.excess > 0.0); // (a 2:2 salt's dilution gives out heat: L_phi above nought)
	CHECK(298.15 - temperature(sim.world(), cell) == doctest::Approx((0.05 * heat + sums.excess) / capacity).epsilon(0.01));
	CHECK(totals(builtin_species(), sim.world().snapshot()) == genesis);
}

TEST_CASE("solution: a neutral solute lowers water's vapour pressure, so the solution boils hotter (Stage 6)") {
	// K1: a neutral solute (one particle of its own, no ions) is ideal-dilute
	const SpeciesTable &t = testing::with_neutral_solute();
	const SpeciesId urea = t.find("urea_aq");
	CellState cell{ std::vector<int64_t>(static_cast<size_t>(t.species_count()), 0), 0, {} };
	const auto at = [&](SpeciesId s) -> SparseCounts::Ref { return cell.amount[static_cast<size_t>(s.index)]; };
	at(builtin::water) = mol(1.0 / 0.018015).quanta; // a kilogram
	CHECK(activity(t, cell, builtin::water) == 1.0);
	at(urea) = mol(1.0).quanta;
	CHECK(activity(t, cell, urea) == doctest::Approx(1.0).epsilon(1e-9)); // one molal
	CHECK(molality(t, cell, urea) == doctest::Approx(1.0).epsilon(1e-9));
	CHECK(activity(t, cell, builtin::water) == doctest::Approx(std::exp(-0.018015)).epsilon(1e-9));
	// the vaporisation's affinity at the pure water's boiling point is now negative
	at(builtin::steam) = 1000000;
	bool defined = false;
	const auto vaporise = reaction(builtin::reaction::water_vaporization).terms();
	double lo = 373.0, hi = 376.0; // where a one-molal solution boils into pure steam
	for (int i = 0; i < 60; ++i) {
		const double middle = 0.5 * (lo + hi);
		(affinity(t, cell, vaporise, middle, defined) < 0.0 ? lo : hi) = middle;
	}
	at(urea) = 0;
	double pure_lo = 373.0, pure_hi = 376.0;
	for (int i = 0; i < 60; ++i) {
		const double middle = 0.5 * (pure_lo + pure_hi);
		(affinity(t, cell, vaporise, middle, defined) < 0.0 ? pure_lo : pure_hi) = middle;
	}
	// the ebullioscopic constant of water, 0.512 K kg/mol
	CHECK(lo - pure_lo == doctest::Approx(0.512).epsilon(0.03));
}

TEST_CASE("solution: copper oxide dissolves in the acid, much faster warm, and hardly faster stirred (Stage 6; Stage 23: controlled at its surface)") {
	const auto time_to_dissolve = [](double kelvin, double stirring, double fraction) {
		World::Builder b(builtin_species());
		const CellId cell = b.add_cell("flask");
		const CellId bath = b.add_reservoir("bath", kelvin);
		b.add_edge(cell, bath, PHASES_NONE, 500.0);
		const double oxide = 3.597 / 79.545;
		b.set_amount(cell, builtin::copper_oxide, mol(oxide)).set_particles(cell, builtin::copper_oxide, 2500000);
		// (Stage 63) the acid at its bisulfate already, at the flask's temperature, as a stock bottle's is
		CellState acid(std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0));
		acid.amount[static_cast<size_t>(builtin::water.index)] = mol(96.2 / 18.015).quanta;
		put_amount(builtin_species(), acid, builtin::sulfuric_acid_aq, mol(0.1).quanta);
		acid = testing::settled(acid, kelvin);
		for (int k = 0; k < builtin_species().species_count(); ++k) {
			if (acid.amount[static_cast<size_t>(k)] > 0) {
				b.set_amount(cell, SpeciesId{ k }, Amount{ acid.amount[static_cast<size_t>(k)] });
			}
		}
		b.set_amount(cell, builtin::glass, mol(1.0)).set_temperature(cell, kelvin);
		World world = build(b);
		REQUIRE(world.set_stirring(cell, stirring) == Refusal::None); // (Stage 57: the stirring's watts, Sano's transport)
		Simulation sim(std::move(world), shipped());
		sim.set_checking(true);
		const Totals genesis = totals(builtin_species(), sim.world().snapshot());
		int step = 0;
		while (sim.world().amount(cell, builtin::copper_oxide).mol() > fraction * oxide && step < 60 * 7200) {
			sim.step();
			++step;
		}
		// what dissolved is in solution, mole for mole, and the acid paid for it: two hydrogen ions (free or held as
		// bisulfate, by the balance of protons) for each copper
		const double gone = oxide - sim.world().amount(cell, builtin::copper_oxide).mol();
		const CellState &now = sim.world().snapshot_cell(cell);
		CHECK(testing::element_mol(builtin_species(), now, "Cu", Phase::Aqueous) == doctest::Approx(gone).epsilon(1e-9));
		CHECK(acid_hydrogen(now) == doctest::Approx(0.2 - 2.0 * gone).epsilon(1e-9));
		CHECK(sim.world().energy(bath).quanta > 0); // exothermic: the bath took the heat
		CHECK(totals(builtin_species(), sim.world().snapshot()) == genesis);
		return step * STEP_SECONDS;
	};
	const double cold = time_to_dissolve(333.15, 0.0, 0.5);
	const double still = time_to_dissolve(353.15, 0.0, 0.5);
	const double stirred = time_to_dissolve(353.15, 0.1, 0.5); // 1 W/kg
	CHECK(still > 60.0); // a minute or more, even hot
	// Majima et al. 1980: the rate does not depend on agitation; the acid reaches the 8 um grains far faster than they use it
	CHECK(still / stirred == doctest::Approx(1.0).epsilon(0.03));
	CHECK(still / stirred >= 1.0);
	const Kinetics &law = reaction(builtin::reaction::copper_oxide_dissolution).kinetics();
	CHECK(cold / still == doctest::Approx(std::exp(law.activation / GAS_CONSTANT * (1.0 / 333.15 - 1.0 / 353.15))).epsilon(0.05)); // Arrhenius
	MESSAGE("half of the oxide gone: " << cold << " s at 60 C, " << still << " s at 80 C, " << stirred << " s stirred");
}

TEST_CASE("solution: with no acid left the oxide stops, and never runs backwards in pure water (Stage 6)") {
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("flask");
	b.set_amount(cell, builtin::copper_oxide, mol(0.05)).set_particles(cell, builtin::copper_oxide, 100000);
	b.set_amount(cell, builtin::water, mol(5.0)).set_amount(cell, builtin::sulfuric_acid_aq, mol(0.01)).set_temperature(cell, 350.0);
	Simulation sim(build(b), shipped());
	sim.set_checking(true);
	for (int step = 0; step < 60 * 3600; ++step) {
		sim.step();
	}
	// the acid is the limiting reagent: all but a trace of it is used
	CHECK(acid_hydrogen(sim.world().snapshot_cell(cell)) < 2e-4);
	CHECK(sim.world().amount(cell, builtin::copper_oxide).mol() == doctest::Approx(0.04).epsilon(0.01));
	CHECK(sim.world().particles(cell, builtin::copper_oxide) == 100000); // the grains shrank, none vanished
}

TEST_CASE("solution: slow cooling grows fewer, larger crystals than fast cooling, if only a little (Stage 6; Stage 23)") {
	// the same hot solution, 3 mol/kg, taken to 20 C through a weak and a strong link. With measured nucleation
	// (Stage 23) crystals start rarely and keep starting for hours, while the salt diffuses to the few there are:
	// fast cooling's head start in supersaturation gives only some more of them. Twelve hours, at quarter-second
	// steps (the counts are the same at the game's step), for the whole crop. (Stage 509: each nucleus grows from its own
	// size, so the salt stays in solution longer and both start more: 414 and 452, where one mean size gave 375 and 421;
	// 422 and 458 with sixty-four sizes kept)
	const auto cool = [](double conductance, int64_t &count, double &diameter, double &crop) {
		World::Builder b(builtin_species());
		const CellId cell = b.add_cell("flask");
		const CellId room = b.add_reservoir("room", 293.15);
		b.add_edge(cell, room, PHASES_NONE, conductance);
		b.set_amount(cell, builtin::water, mol(20.0 / 18.015)).set_amount(cell, builtin::copper_sulfate_aq, mol(0.06));
		b.set_amount(cell, builtin::glass, mol(1.5)).set_temperature(cell, 363.15);
		Simulation sim(build(b), shipped());
		sim.set_step_seconds(0.25);
		sim.set_checking(true);
		const Totals genesis = totals(builtin_species(), sim.world().snapshot());
		for (int step = 0; step < 4 * 12 * 3600; ++step) {
			sim.step();
		}
		count = sim.world().particles(cell, builtin::copper_sulfate_pentahydrate);
		diameter = particle_diameter(builtin_species(), sim.world().snapshot_cell(cell), builtin::copper_sulfate_pentahydrate);
		crop = sim.world().amount(cell, builtin::copper_sulfate_pentahydrate).mol();
		CHECK(std::abs(temperature(sim.world(), cell) - 293.15) < 0.2);
		CHECK(totals(builtin_species(), sim.world().snapshot()) == genesis);
	};
	int64_t slow_count = 0, fast_count = 0;
	double slow_size = 0.0, fast_size = 0.0, slow_crop = 0.0, fast_crop = 0.0;
	cool(0.15, slow_count, slow_size, slow_crop); // a time constant of 17 minutes
	cool(5.0, fast_count, fast_size, fast_crop); // of 25 seconds
	CHECK(slow_count > 0);
	CHECK(fast_count > 1.05 * static_cast<double>(slow_count));
	CHECK(slow_size > 1.015 * fast_size);
	CHECK(slow_crop == doctest::Approx(fast_crop).epsilon(0.01)); // the same amount comes out: the same equilibrium
	MESSAGE("slow: " << slow_count << " crystals of " << slow_size * 1e6 << " um; fast: " << fast_count << " of " << fast_size * 1e6 << " um; crop " << slow_crop * 249.677 << " g");
}

TEST_CASE("solution: a nucleation rate is borne by the trapezoid: long steps start nearer the crystals short ones start than each step's first rate alone (Stage 585)") {
	// copper hydroxide in strong base warmed from 20 C by a hot bath: its cuprate's black copper oxide (ammine's step 5)
	// nucleates fast, then slower as the cuprate goes (its rate falling by a third a second at its fastest). Its crystals counted after a minute at steps of 0.01 s (the
	// truth), at steps of 1 s (the trapezoid, close_rates) and at steps of 1 s with no rate measured (the guide's rate
	// limit nought: no step read again as it ended, each step bearing its nucleation rate as it began)
	const auto crystals = [](double h, bool measured) {
		World::Builder b(builtin_species());
		const CellId cell = b.add_cell("beaker");
		const CellId bath = b.add_reservoir("bath", 353.15);
		b.add_edge(cell, bath, PHASES_NONE, 2.0);
		b.set_amount(cell, builtin::water, mol(50.0 / 18.015)).set_amount(cell, builtin::sodium_hydroxide_aq, mol(0.2));
		b.set_amount(cell, builtin::copper_hydroxide, mol(0.01)).set_particles(cell, builtin::copper_hydroxide, 1000000);
		b.set_amount(cell, builtin::glass, mol(1.5)).set_temperature(cell, 293.15);
		Simulation sim(build(b), shipped());
		sim.set_step_seconds(h);
		Simulation::GuideLimits limits;
		limits.rate = measured ? limits.rate : 0.0;
		sim.set_guide_limits(limits);
		const auto steps = static_cast<int>(60.0 / h + 0.5);
		for (int step = 0; step < steps; ++step) {
			sim.step();
		}
		return static_cast<double>(sim.world().particles(cell, builtin::copper_oxide));
	};
	const double truth = crystals(0.01, true), trapezoid = crystals(1.0, true), first = crystals(1.0, false);
	MESSAGE("crystals in a minute: " << truth << " at 0.01 s; at 1 s " << trapezoid << " by the trapezoid, " << first << " by each step's first rate");
	// (1.317e12 at 0.01 s; at 1 s 1.361e12, 3.4 % over, by the trapezoid, and 1.405e12, 6.7 %, by the first rate: what
	// is left is not the nuclei's integration (at 0.25 s 1.5 % and 2.1 %), docs/TDD_585_NUCLEI_BY_THE_TRAPEZOID.md)
	CHECK(truth > 1e12);
	CHECK(std::abs(trapezoid - truth) < 0.6 * std::abs(first - truth));
	CHECK(std::abs(trapezoid - truth) < 0.05 * truth);
}

TEST_CASE("solution: overheated crystals lose their water step by step, to the white anhydrous salt (Stage 19)") {
	// dry crystals in a flask open to the air, held hot for twenty minutes:
	// at 150 C the first four waters go (the monohydrate), at 300 C the last
	const auto heat = [](double kelvin, double mol_of[4]) {
		World::Builder b(builtin_species());
		const CellId flask = b.add_rigid_cell("flask", 250e-6);
		const CellId air = b.add_cell("air");
		const CellId hot = b.add_reservoir("hot", kelvin);
		b.add_edge(flask, air, PHASES_GAS);
		b.add_edge(flask, hot, PHASES_NONE, 5.0);
		b.set_amount(flask, builtin::copper_sulfate_pentahydrate, mol(0.02)).set_particles(flask, builtin::copper_sulfate_pentahydrate, 5000);
		b.set_amount(flask, builtin::glass, mol(1.5));
		b.set_amount(flask, builtin::nitrogen, mol(P_ATMOSPHERE * 248e-6 / (GAS_CONSTANT * 293.15)));
		b.set_temperature(flask, 293.15);
		b.set_amount(air, builtin::nitrogen, mol(100.0)).set_temperature(air, 293.15);
		Simulation sim(build(b), shipped());
		sim.set_checking(true);
		const Totals genesis = totals(builtin_species(), sim.world().snapshot());
		for (int step = 0; step < 60 * 1200; ++step) {
			sim.step();
		}
		const SpeciesId forms[] = { builtin::copper_sulfate_pentahydrate, builtin::copper_sulfate_trihydrate, builtin::copper_sulfate_monohydrate,
			builtin::copper_sulfate };
		for (int i = 0; i < 4; ++i) {
			mol_of[i] = sim.world().amount(flask, forms[i]).mol();
			// a solid made from a solid keeps its grains
			CHECK(sim.world().particles(flask, forms[i]) == (mol_of[i] > 0.0 ? 5000 : 0));
		}
		CHECK(totals(builtin_species(), sim.world().snapshot()) == genesis);
	};
	double warm[4] = {}, hot[4] = {};
	heat(423.15, warm);
	CHECK(warm[0] < 0.0002); // the pentahydrate is gone
	CHECK(warm[2] > 0.015); // most is the monohydrate
	heat(573.15, hot);
	CHECK(hot[3] > 0.0198); // over 99% anhydrous
	MESSAGE("at 150 C: " << warm[0] << ", " << warm[1] << ", " << warm[2] << ", " << warm[3] << " mol of the 5, 3, 1 and 0 hydrates; at 300 C " << hot[3]
						 << " mol anhydrous");
}

namespace {

// a kilogram of water holding m mol/kg of the salt and `acid` of the acid
CellState solution_of(double m, double acid) {
	CellState cell{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0, {} };
	cell.amount[static_cast<size_t>(builtin::water.index)] = mol(1.0 / 0.018015).quanta;
	if (m > 0.0) {
		put_amount(builtin_species(), cell, builtin::copper_sulfate_aq, mol(m).quanta);
	}
	if (acid > 0.0) {
		put_amount(builtin_species(), cell, builtin::sulfuric_acid_aq, mol(acid).quanta);
	}
	return cell;
}

// where a hydrate's crystallisation stops: its saturation, mol/kg, by bisection
// on the sign of its affinity (positive: supersaturated)
double saturation(int crystallisation, double kelvin, double acid) {
	double lo = 0.05, hi = 8.0;
	for (int i = 0; i < 60; ++i) {
		const double middle = 0.5 * (lo + hi);
		bool defined = false;
		// (Stage 63) with acid, at its bisulfate: what the acid does to the salt is through it
		const CellState cell = acid > 0.0 ? testing::settled(solution_of(middle, acid), kelvin) : solution_of(middle, acid);
		const double a = affinity(builtin_species(), cell, reaction(crystallisation).terms(), kelvin, defined);
		REQUIRE(defined);
		(a > 0.0 ? hi : lo) = middle;
	}
	return 0.5 * (lo + hi);
}

} // namespace

TEST_CASE("solution: the data oracle: copper sulfate and the acid as electrolytes (Stage 19)") {
	const SpeciesTable &t = builtin_species();
	// K1: CuSO4's mean activity coefficient at saturation, 25 C: 0.0369 and
	// 0.0360 measured at 1.413 mol/kg; a = (m gamma)^2
	const double salt = std::sqrt(activity(t, solution_of(1.413, 0.0), builtin::copper_sulfate_aq)) / 1.413;
	CHECK(salt == doctest::Approx(0.0369).epsilon(0.04));
	CHECK(salt == doctest::Approx(0.0360).epsilon(0.04));
	// a 2-2 salt is far from ideal: a tenth of a mole per kg already has gamma 0.15
	CHECK(std::sqrt(activity(t, solution_of(0.1, 0.0), builtin::copper_sulfate_aq)) / 0.1 == doctest::Approx(0.150).epsilon(0.03));
	// the CRC's mean activity coefficients at 0.2, 0.5 and 1.0 mol/kg (low confidence in their unit; docs/DATA_SOURCES.md)
	for (const auto [m, gamma] : { std::pair{ 0.2, 0.104 }, std::pair{ 0.5, 0.062 }, std::pair{ 1.0, 0.042 } }) {
		CAPTURE(m);
		CHECK(std::sqrt(activity(t, solution_of(m, 0.0), builtin::copper_sulfate_aq)) / m == doctest::Approx(gamma).epsilon(0.03));
	}
	// K1: the acid against Staples (1981): its osmotic coefficient (from the
	// water's activity, three particles) and mean activity coefficient
	// (a = (2m)^2 m gamma^3), at 25 C: its osmotic coefficient within 2% to 5 mol/kg, its mean activity coefficient
	// within 1.5% to 3 mol/kg and 3.5% at 5 (Stage 129: settled at the temperature; insulated, the bisulfate's own heat had
	// cooled it, 16 K at 5 mol/kg, and Stage 128 had read 10.5% there). (Stage 321) With the mixing terms, the bisulfate's
	// and the sulfate's unsymmetrical mixing (E-theta) takes its mean activity coefficient 2.5 to 3.2% low to 3 mol/kg and
	// 4.1% at 5: pitzer.dat's acid as it is, its pairs and its mixing one set (docs/DATA_SOURCES.md, Mixed electrolytes);
	// a theta and psi of the bisulfate and sulfate fitted to Staples took K2SO4 and CuSO4 in the acid 0.1 to 0.2 off
	const struct {
		double m, gamma, phi, gamma_within;
	} staples[] = { { 0.5, 0.1463, 0.6760, 0.035 }, { 1.0, 0.1247, 0.7255, 0.035 }, { 2.0, 0.1195, 0.8400, 0.035 }, { 3.0, 0.1337, 0.9897, 0.035 }, { 5.0, 0.1973, 1.3090, 0.045 } };
	for (const auto &row : staples) {
		CAPTURE(row.m);
		const CellState cell = testing::settled(solution_of(0.0, row.m), 298.15); // its bisulfate (Stage 63)
		const double phi = -std::log(activity(t, cell, builtin::water)) / (3.0 * row.m * 0.018015);
		const double gamma = std::cbrt(activity(t, cell, builtin::sulfuric_acid_aq) / 4.0) / row.m;
		CHECK(phi == doctest::Approx(row.phi).epsilon(0.02));
		CHECK(gamma == doctest::Approx(row.gamma).epsilon(row.gamma_within));
	}
	CHECK(activity(t, testing::settled(solution_of(0.0, 1.0), 298.15), builtin::water) == doctest::Approx(0.96155).epsilon(0.001));
}

TEST_CASE("solution: stable at every strength: the water's activity falls as water leaves, to 400 mol/kg (Stage 19)") {
	// A solution boiled nearly dry passes any strength. Were the water's activity
	// to rise again as water left, evaporating would drive itself and the fast
	// equilibrium would have no last quantum (P1). CuSO4's published C^phi did
	// that beyond 65 mol/kg; it is left out (docs/DATA_SOURCES.md).
	const SpeciesTable &t = builtin_species();
	for (const double share : { 0.0, 0.1, 0.5, 1.0 }) { // of the solute that is acid
		CAPTURE(share);
		double last = 1e300;
		for (double m = 0.1; m < 400.0; m *= 1.05) {
			CellState cell{ std::vector<int64_t>(static_cast<size_t>(t.species_count()), 0), 0, {} };
			cell.amount[static_cast<size_t>(builtin::water.index)] = mol(1.0 / (0.018015 * m)).quanta; // one mol of solute in 1/m kg
			if (share < 1.0) {
				put_amount(builtin_species(), cell, builtin::copper_sulfate_aq, mol(1.0 - share).quanta);
			}
			if (share > 0.0) {
				put_amount(builtin_species(), cell, builtin::sulfuric_acid_aq, mol(share).quanta);
			}
			// the evaporation's affinity carries ln a of the water, finite where a underflows
			cell.amount[static_cast<size_t>(builtin::steam.index)] = mol(1.0).quanta;
			bool defined = false;
			const double a = affinity(t, cell, reaction(builtin::reaction::water_vaporization).terms(), 373.15, defined);
			REQUIRE(defined);
			CAPTURE(m);
			REQUIRE(a < last);
			last = a;
		}
	}
}

TEST_CASE("solution: every activity is the derivative of one Gibbs energy (Gibbs-Duhem) (Stage 19)") {
	// G_mix / RT = sum of n_i ln a_i. Its change along a reaction must be the
	// reaction's sum of nu_i ln a_i, or the entropy is not a function of state
	// (§4.6). Checked by central differences in a mixed salt and acid solution.
	const SpeciesTable &t = builtin_species();
	const auto mixing = [&](const CellState &cell) {
		double g = 0.0;
		for (int k = 0; k < t.species_count(); ++k) { // (Stage 63: the solution's ions, each a species)
			const SpeciesId s{ k };
			const SpeciesDef &def = t.species(s);
			const int64_t n = cell.amount[static_cast<size_t>(k)];
			if (def.phase == Phase::Liquid || def.phase == Phase::Aqueous) {
				g += n > 0 ? static_cast<double>(n) * MOL_PER_QUANTUM * std::log(activity(t, cell, s)) : 0.0; // n ln a -> 0 as n -> 0
			}
		}
		return g;
	};
	for (const double m : { 0.3, 1.4, 4.5, 9.0 }) {
		for (const double acid : { 0.0, 0.5, 3.0 }) {
			CAPTURE(m);
			CAPTURE(acid);
			const CellState base = solution_of(m, acid);
			for (const int r : { builtin::reaction::pentahydrate_crystallization, builtin::reaction::water_vaporization,
					 builtin::reaction::copper_oxide_dissolution }) {
				const double step = 1e-5; // mol of extent
				CellState plus = base, minus = base;
				double expected = 0.0;
				for (const Term &term : reaction(r).terms()) {
					const SpeciesDef &def = t.species(term.species);
					if (def.phase != Phase::Liquid && def.phase != Phase::Aqueous) {
						continue; // solids and gases are not in the solution
					}
					const auto q = static_cast<int64_t>(step / MOL_PER_QUANTUM) * term.nu;
					plus.amount[static_cast<size_t>(term.species.index)] += q;
					minus.amount[static_cast<size_t>(term.species.index)] -= q;
					if (base.amount[static_cast<size_t>(term.species.index)] > 0) {
						expected += term.nu * std::log(activity(t, base, term.species));
					}
				}
				if (acid == 0.0 && r == builtin::reaction::copper_oxide_dissolution) {
					continue; // no acid to take
				}
				CHECK((mixing(plus) - mixing(minus)) / (2.0 * step) == doctest::Approx(expected).epsilon(1e-6));
			}
		}
	}
}

TEST_CASE("solution: the data oracle: the pentahydrate gives way to the trihydrate under its solution near 96 C (Stage 19)") {
	// K1: where the two are saturated at the same molality. Miles and Menzies
	// (1937) measured it at 369.05 K, 95.9 C.
	using namespace builtin::reaction;
	double lo = 355.0, hi = 380.0;
	CHECK(saturation(pentahydrate_crystallization, lo, 0.0) < saturation(trihydrate_crystallization, lo, 0.0));
	CHECK(saturation(pentahydrate_crystallization, hi, 0.0) > saturation(trihydrate_crystallization, hi, 0.0));
	for (int i = 0; i < 40; ++i) {
		const double middle = 0.5 * (lo + hi);
		(saturation(pentahydrate_crystallization, middle, 0.0) < saturation(trihydrate_crystallization, middle, 0.0) ? lo : hi) = middle;
	}
	CHECK(std::abs(lo - 369.05) < 3.0);
	// at room temperature the pentahydrate is the least soluble, so the stable
	// form; the monohydrate and the anhydrous salt are far more soluble
	const double room = 298.15;
	CHECK(saturation(pentahydrate_crystallization, room, 0.0) < saturation(trihydrate_crystallization, room, 0.0));
	CHECK(saturation(trihydrate_crystallization, room, 0.0) < saturation(monohydrate_crystallization, room, 0.0));
	MESSAGE("the transition: " << lo - 273.15 << " C (measured 95.9)");
}

TEST_CASE("solution: the acid lowers the salt's solubility: the common-ion effect (Stage 19)") {
	// K1: both carry sulfate. (Stage 63: the acid at its bisulfate, which alone would raise the salt's solubility, twice
	// over at 1 mol/kg; copper's interaction with the bisulfate calibrated, docs/DATA_SOURCES.md: until Stage 321 to
	// Holler and Peffer's 0.54 of it with about 1 mol/kg of acid at 15 C, on an unclear basis; since, with the mixing
	// terms, to Linke's three authors at 25 C, about 0.75 at 1 mol/kg: test_mixed_electrolytes.cpp)
	using namespace builtin::reaction;
	const double water = saturation(pentahydrate_crystallization, 288.15, 0.0);
	double last = water;
	for (const double acid : { 0.25, 0.5, 1.0, 2.0 }) {
		const double m = saturation(pentahydrate_crystallization, 288.15, acid);
		CHECK(m < last);
		last = m;
	}
	const double ratio = saturation(pentahydrate_crystallization, 288.15, 1.0) / water;
	MESSAGE("15 C: " << water << " mol/kg in water, " << ratio << " of it with 1 mol/kg of acid");
}

TEST_CASE("solution: boiled down, crystals start once well past saturation, near 7 g of water; boiled dry and heated on, the salt turns white (Stage 19; Stage 23)") {
	// the demo's copper, 0.0452 mol of CuSO4 in 50 g of water, in a flask over
	// a flame, its steam leaving to the room's air
	World::Builder b(builtin_species());
	const CellId flask = b.add_rigid_cell("flask", 250e-6);
	const CellId air = b.add_cell("air");
	const CellId flame = b.add_reservoir("flame", 700.0);
	b.add_edge(flask, air, PHASES_GAS);
	b.add_edge(flask, flame, PHASES_NONE, 0.3);
	b.set_amount(flask, builtin::water, mol(50.0 / 18.015)).set_amount(flask, builtin::copper_sulfate_aq, mol(0.0452));
	b.set_amount(flask, builtin::glass, mol(100.0 / 60.083));
	b.set_amount(flask, builtin::nitrogen, mol(P_ATMOSPHERE * 200e-6 / (GAS_CONSTANT * 293.15)));
	b.set_temperature(flask, 293.15);
	b.set_amount(air, builtin::nitrogen, mol(1000.0)).set_temperature(air, 293.15);
	Simulation sim(build(b), shipped());
	sim.set_checking(true);
	const Totals genesis = totals(builtin_species(), sim.world().snapshot());
	const SpeciesId forms[] = { builtin::copper_sulfate_pentahydrate, builtin::copper_sulfate_trihydrate, builtin::copper_sulfate_monohydrate,
		builtin::copper_sulfate };
	double first = -1.0; // g of water when the first crystal appears
	int step = 0;
	for (; step < 60 * 3600; ++step) {
		sim.step();
		if (first < 0.0) {
			for (const SpeciesId f : forms) {
				first = sim.world().amount(flask, f).quanta > 0 ? sim.world().amount(flask, builtin::water).mol() * 18.015 : first;
			}
		}
		if (sim.world().amount(flask, builtin::copper_sulfate).mol() > 0.0451) {
			break;
		}
	}
	// saturated near 100 C at 9.4 g of water (77 g of CuSO4 per 100 g); measured nucleation needs it well past that
	CHECK(first > 6.0);
	CHECK(first < 9.0);
	// white: the anhydrous salt; but for the copper boiling made black oxide of (Stage 63: hot copper sulfate hydrolyses,
	// its hydroxide coming out and turning to oxide, the acid held as bisulfate, a few percent; no basic sulfate:
	// GAME_SPEC §20) and the trace of ions the last water holds, past the activity model's range
	CHECK(sim.world().amount(flask, builtin::copper_sulfate).mol() > 0.96 * 0.0452);
	CHECK(totals(builtin_species(), sim.world().snapshot()) == genesis);
	MESSAGE("crystals start with " << first << " g of water; all anhydrous after " << step / 60 << " s at "
								   << temperature(sim.world(), flask) - 273.15 << " C");
}

TEST_CASE("solution: crystals in ordinary room air keep their water (Stage 6)") {
	// 20 C, air at half its saturation with water vapour, a day
	World::Builder b(builtin_species());
	const CellId dish = b.add_cell("dish");
	const CellId room = b.add_reservoir("room", 293.15);
	b.add_edge(dish, room, PHASES_NONE, 1.0);
	b.set_amount(dish, builtin::copper_sulfate_pentahydrate, mol(0.02)).set_amount(dish, builtin::nitrogen, mol(1.0)).set_amount(dish, builtin::steam, mol(0.0115));
	b.set_temperature(dish, 293.15);
	Simulation sim(build(b), shipped());
	sim.set_checking(true);
	sim.set_step_seconds(60.0);
	for (int step = 0; step < 1440; ++step) {
		sim.step();
	}
	CHECK(sim.world().amount(dish, builtin::copper_sulfate_pentahydrate).mol() > 0.01999);
}

TEST_CASE("solution: malformed surface laws, particle counts and stirring are refused (Stage 6)") {
	std::string why;
	const auto terms = reaction(builtin::reaction::pentahydrate_crystallization).terms();
	CHECK_FALSE(Reaction::make(builtin_species(), "r", terms, &why, surface(builtin::water, 1.0, 0.0))); // not a solid
	CHECK_FALSE(Reaction::make(builtin_species(), "r", terms, &why, surface(builtin::copper_oxide, 1.0, 0.0))); // not in the reaction
	CHECK_FALSE(Reaction::make(builtin_species(), "r", terms, &why, surface(builtin::copper_sulfate_pentahydrate, 0.0, 0.0)));
	CHECK_FALSE(Reaction::make(builtin_species(), "r", terms, &why, surface(builtin::copper_sulfate_pentahydrate, 1.0, 0.0, builtin::water))); // a driver that is not dissolved
	CHECK_FALSE(Reaction::make(builtin_species(), "r", terms, &why, surface(builtin::copper_sulfate_pentahydrate, 1.0, 0.0, SpeciesId{}, -1.0, 3.0)));
	CHECK(Reaction::make(builtin_species(), "r", terms, &why, surface(builtin::copper_sulfate_pentahydrate, 1.0, 0.0, builtin::copper_ion)).has_value());
	{
		World::Builder b(builtin_species()); // a dissolved species with nothing to be dissolved in
		const CellId c = b.add_cell("c");
		b.set_amount(c, builtin::copper_sulfate_aq, mol(0.1)).set_amount(c, builtin::glass, mol(1.0)).set_temperature(c, 300.0);
		CHECK_FALSE(b.build(&why));
		CHECK(why.find("no liquid") != std::string::npos);
	}
	{
		World::Builder b(builtin_species()); // particles of what is not there
		const CellId c = b.add_cell("c");
		b.set_amount(c, builtin::water, mol(1.0)).set_particles(c, builtin::copper_oxide, 5);
		CHECK_FALSE(b.build(&why));
	}
	{
		World::Builder b(builtin_species()); // particles of a liquid
		const CellId c = b.add_cell("c");
		b.set_amount(c, builtin::water, mol(1.0)).set_particles(c, builtin::water, 5);
		CHECK_FALSE(b.build(&why));
	}
	World::Builder b(builtin_species());
	const CellId c = b.add_cell("c");
	b.set_amount(c, builtin::copper_oxide, mol(1.0));
	World world = build(b);
	CHECK(world.particles(c, builtin::copper_oxide) == 1); // a lump, by default
	CHECK(world.set_particles(c, builtin::copper_oxide, 40) == Refusal::None);
	CHECK(world.set_particles(c, builtin::copper_oxide, 0) == Refusal::BadValue); // it is there
	CHECK(world.set_particles(c, builtin::malachite, 3) == Refusal::BadValue); // it is not
	CHECK(world.set_particles(c, builtin::water, 3) == Refusal::BadValue);
	CHECK(world.set_mixing(c, 3.0) == Refusal::None);
	CHECK(world.meta(c).mixing == 3.0);
	CHECK(world.set_mixing(c, -1.0) == Refusal::BadValue);
	CHECK(world.set_mixing(CellId{ 7 }, 1.0) == Refusal::UnknownCell);
}


TEST_CASE("solution: Debye and Hückel's slope with temperature, as the excess takes it, against Archer and Wang's (Stage 341)") {
	// Archer and Wang 1990 (J. Phys. Chem. Ref. Data 19, 371), Table 5, 0.1 MPa: A_phi, (kg/mol)^1/2, natural logarithm
	struct Row {
		double celsius, a_phi;
	};
	const Row rows[] = { { 0, 0.37642 }, { 10, 0.38207 }, { 20, 0.38819 }, { 25, 0.39148 }, { 30, 0.39492 }, { 40, 0.40228 }, { 50, 0.41028 },
		{ 60, 0.41892 }, { 70, 0.42819 }, { 80, 0.43810 }, { 90, 0.44866 }, { 100, 0.45989 } };
	const SpeciesTable &table = builtin_species();
	// at 25 °C, the data's own (Pitzer and Mayorga's 0.392, every pair fitted with it)
	CHECK(debye_huckel_slope(table, T0) == table.solution().a_phi);
	double before = 0.0;
	for (const Row &r : rows) {
		const double a = debye_huckel_slope(table, 273.15 + r.celsius);
		INFO(r.celsius, " °C: ", a, " against ", r.a_phi);
		// its slope and curve at 25 °C carried by u(T) and v(T): the excess's heat straight in T (GAME_SPEC §10)
		CHECK(std::abs(a / r.a_phi - 1.0) < 0.015);
		CHECK(a > before); // it rises with temperature
		before = a;
	}
}

TEST_CASE("solution: u and v, the excess's two functions of T, and a change fitted to them (Stage 341)") {
	// nought at 25 °C; u' 1, u'' 0, v' 0 and v'' 1 there (central differences)
	const double h = 0.01;
	CHECK(warm_u(298.15) == 0.0);
	CHECK(warm_v(298.15) == 0.0);
	CHECK((warm_u(298.15 + h) - warm_u(298.15 - h)) / (2.0 * h) == doctest::Approx(1.0).epsilon(1e-6));
	CHECK(std::abs(warm_u(298.15 + h) - 2.0 * warm_u(298.15) + warm_u(298.15 - h)) / (h * h) < 1e-4);
	CHECK(std::abs(warm_v(298.15 + h) - warm_v(298.15 - h)) / (2.0 * h) < 1e-6);
	CHECK((warm_v(298.15 + h) - 2.0 * warm_v(298.15) + warm_v(298.15 - h)) / (h * h) == doctest::Approx(1.0).epsilon(1e-4));
	// a change that is c_u u + c_v v is fitted to itself
	std::vector<std::pair<double, double>> exact;
	for (int c = 0; c <= 100; c += 10) {
		exact.emplace_back(273.15 + c, 3e-4 * warm_u(273.15 + c) - 2e-6 * warm_v(273.15 + c));
	}
	const Warm w = warm_fit(exact);
	CHECK(w[0] == doctest::Approx(3e-4).epsilon(1e-9));
	CHECK(w[1] == doctest::Approx(-2e-6).epsilon(1e-9));
}

TEST_CASE("solution: each parameter's change with temperature, as the excess takes it, against pitzer.dat's (Stage 341)") {
	// pitzer.dat's form, P(T) - P(Tr) = A1 (1/T - 1/Tr) + A2 ln(T/Tr) + A3 (T - Tr) + A4 (T^2 - Tr^2) + A5 (1/T^2 - 1/Tr^2),
	// against its fit to u and v over 0 to 100 °C: within 15 % of its own change over the range (the worst, 12 %: two
	// functions for pitzer.dat's five), or 1e-4
	int tempered = 0;
	const auto held = [&](const Tempered &t, const Warm &w) {
		if (t == Tempered{}) {
			CHECK(w == Warm{});
			return;
		}
		++tempered;
		double most = 0.0, off = 0.0;
		for (int c = 0; c <= 100; c += 5) {
			const double k = 273.15 + c, change = tempered_change(t, k);
			most = std::max(most, std::abs(change));
			off = std::max(off, std::abs(w[0] * warm_u(k) + w[1] * warm_v(k) - change));
		}
		INFO("off by ", off, " of a change of ", most);
		CHECK(off <= std::max(0.15 * most, 1e-4));
	};
	const SolutionDef &model = builtin_species().solution();
	for (const PairDef &p : model.pairs) {
		held(p.t_beta0, p.w_beta0);
		held(p.t_beta1, p.w_beta1);
		held(p.t_beta2, p.w_beta2);
		held(p.t_c_phi, p.w_c_phi);
	}
	for (const ThetaDef &t : model.thetas) {
		held(t.t, t.w);
	}
	for (const PsiDef &p : model.psis) {
		held(p.t, p.w);
	}
	CHECK(tempered > 40); // (pitzer.dat's sixteen pairs, Silvester and Pitzer's eleven, Höffler's copper sulfate)
}

namespace {

// (Stage 341) a kilogram of water and these amounts, mol, at a temperature: its energy what its enthalpy is there
CellState brine_at(std::initializer_list<std::pair<SpeciesId, double>> salts, double kelvin) {
	const SpeciesTable &t = builtin_species();
	CellState cell{ std::vector<int64_t>(static_cast<size_t>(t.species_count()), 0), 0, {} };
	cell.amount[static_cast<size_t>(builtin::water.index)] = mol(1.0 / 0.018015).quanta;
	for (const auto &[s, n] : salts) {
		put_amount(t, cell, s, mol(n).quanta);
	}
	bool ok = false;
	const double joule = enthalpy_at(t, cell, kelvin, ok);
	REQUIRE(ok);
	cell.energy = energy_from_joule(joule, ok).quanta;
	REQUIRE(ok);
	return cell;
}

double ln_activity_at(const CellState &state, SpeciesId s, double kelvin) {
	CellState cell = state;
	bool ok = false;
	cell.energy = energy_from_joule(enthalpy_at(builtin_species(), cell, kelvin, ok), ok).quanta;
	const CellMeta open{};
	return std::log(activity(builtin_species(), cell, s, &open));
}

} // namespace

TEST_CASE("solution: the excess's slope in T is each species' share of its heat, its curve too (Stage 341)") {
	// d ln a_i / dT at 25 °C (its ideal part holds) is d Lambda / d n_i, d2 ln a_i / dT2 d Kappa / d n_i: the excess's
	// heat and its partial molar heats one model (Gibbs-Duhem), E-theta (Na+ and Ca2+) with the rest
	const SpeciesTable &t = builtin_species();
	struct Case {
		const char *what;
		std::vector<std::pair<SpeciesId, double>> salts;
	};
	const Case cases[] = { { "NaCl 2 mol/kg", { { builtin::sodium_chloride_aq, 2.0 } } }, { "CuSO4 1 mol/kg", { { builtin::copper_sulfate_aq, 1.0 } } },
		{ "NaCl 1 and CaCl2 1 mol/kg", { { builtin::sodium_chloride_aq, 1.0 }, { builtin::calcium_chloride_aq, 1.0 } } } };
	for (const Case &c : cases) {
		CellState cell{ std::vector<int64_t>(static_cast<size_t>(t.species_count()), 0), 0, {} };
		cell.amount[static_cast<size_t>(builtin::water.index)] = mol(1.0 / 0.018015).quanta;
		for (const auto &[s, n] : c.salts) {
			put_amount(t, cell, s, mol(n).quanta);
		}
		const ExcessLayers at = excess_layers(t, cell);
		REQUIRE(at.lambda != 0.0);
		std::vector<SpeciesId> asked{ builtin::water };
		for (const auto &[s, n] : c.salts) {
			asked.push_back(s);
		}
		for (const SpeciesId s : asked) {
			const double dn = 1e-4;
			CellState more = cell, less = cell;
			const auto add = [&](CellState &to, double by) { // (a salt as its ions: put_amount)
				if (t.species(s).retired) {
					for (const auto &[ion, count] : t.as_species(s)) {
						to.amount[static_cast<size_t>(ion.index)] += mol(by).quanta * count;
					}
				} else {
					to.amount[static_cast<size_t>(s.index)] += mol(by).quanta;
				}
			};
			add(more, dn);
			add(less, -dn);
			const ExcessLayers up = excess_layers(t, more), down = excess_layers(t, less);
			const double share = (up.lambda - down.lambda) / (2.0 * dn), share_curve = (up.kappa - down.kappa) / (2.0 * dn);
			const double h = 0.05; // (at 0.5 K, v's third derivative puts the slope 4e-5 off)
			const double lo = ln_activity_at(cell, s, T0 - h), mid = ln_activity_at(cell, s, T0), hi = ln_activity_at(cell, s, T0 + h);
			const double slope = (hi - lo) / (2.0 * h), curve = (hi - 2.0 * mid + lo) / (h * h);
			INFO(c.what, ", species ", s.index, ": slope ", slope, " against ", share, "; curve ", curve, " against ", share_curve);
			CHECK(slope == doctest::Approx(share).epsilon(1e-5));
			CHECK(curve == doctest::Approx(share_curve).epsilon(1e-3));
		}
	}
}

TEST_CASE("solution: NaCl's mean activity coefficient from 0 to 100 °C, against pitzer.dat's own (Stage 341)") {
	// Pitzer's ln gamma_+- of a 1:1 salt (Pitzer and Mayorga 1973), b 1.2, alpha 2: A_phi from Archer and Wang's Table 5,
	// beta0, beta1 and C^phi at T by PHREEQC's pitzer.dat terms (data/solutions.json): the source's model at its own
	// temperatures. The game's excess holds their slope and curve at 25 °C (GAME_SPEC §10)
	const SolutionDef &model = builtin_species().solution();
	const PairDef *nacl = nullptr;
	for (const PairDef &p : model.pairs) {
		if (model.ions[static_cast<size_t>(p.cation)].charge == 1 && model.ions[static_cast<size_t>(p.anion)].charge == -1 && p.beta0 == 0.0765) {
			nacl = &p;
		}
	}
	REQUIRE(nacl != nullptr);
	const std::pair<double, double> a_phi[] = { { 0, 0.37642 }, { 10, 0.38207 }, { 20, 0.38819 }, { 25, 0.39148 }, { 30, 0.39492 }, { 40, 0.40228 },
		{ 50, 0.41028 }, { 60, 0.41892 }, { 70, 0.42819 }, { 80, 0.43810 }, { 90, 0.44866 }, { 100, 0.45989 } };
	double worst = 0.0;
	for (const double m : { 0.1, 1.0, 3.0, 6.0 }) {
		for (const auto &[celsius, a_table] : a_phi) {
			const double k = 273.15 + celsius;
			const double a = model.a_phi * a_table / 0.39148; // (held to the data's at 25 °C, as the game holds it)
			const double beta0 = nacl->beta0 + tempered_change(nacl->t_beta0, k), beta1 = nacl->beta1 + tempered_change(nacl->t_beta1, k), c_phi = nacl->c_phi + tempered_change(nacl->t_c_phi, k);
			const double s = std::sqrt(m), x = 2.0 * s;
			const double f = -a * (s / (1.0 + 1.2 * s) + 2.0 / 1.2 * std::log(1.0 + 1.2 * s));
			const double b_gamma = 2.0 * beta0 + 2.0 * beta1 / (x * x) * (1.0 - (1.0 + x - 0.5 * x * x) * std::exp(-x));
			const double expected = f + m * b_gamma + m * m * 1.5 * c_phi;
			const CellState cell = brine_at({ { builtin::sodium_chloride_aq, m } }, k);
			const double got = 0.5 * ln_activity_at(cell, builtin::sodium_chloride_aq, k) - std::log(m);
			INFO(m, " mol/kg at ", celsius, " °C: ln gamma ", got, " against ", expected);
			if (celsius == 25) {
				CHECK(got == doctest::Approx(expected).epsilon(1e-9));
			}
			// (the worst 0.012, 6 mol/kg at 0 °C: about 1 % in gamma, Pitzer and Mayorga's own at 6 mol/kg; the slope and
			// curve at 25 °C alone were 0.06 off at 100 °C)
			CHECK(std::abs(got - expected) < 0.015);
			worst = std::max(worst, std::abs(got - expected));
		}
	}
	MESSAGE("the most ln gamma is off: " << worst);
}

TEST_CASE("solution: a brine's excess heat is in its energy: built at 60 °C it reads 60 °C, its capacity C + J (Stage 341)") {
	const SpeciesTable &t = builtin_species();
	const CellMeta open{};
	for (const double m : { 0.5, 2.0, 5.0 }) {
		const CellState cell = brine_at({ { builtin::sodium_chloride_aq, m } }, 333.15);
		const Thermal th = thermal_state(t, cell, &open);
		REQUIRE(th.defined);
		CHECK(th.temperature == doctest::Approx(333.15).epsilon(1e-12));
		const MatterSums sums = matter_sums(t, cell);
		const ExcessLayers layers = excess_layers(t, cell);
		const double l = -GAS_CONSTANT * T0 * T0 * layers.lambda, j = -2.0 * GAS_CONSTANT * T0 * layers.lambda - GAS_CONSTANT * T0 * T0 * layers.kappa;
		INFO(m, " mol/kg: L ", l, " J, J ", j, " J/K");
		CHECK(sums.excess == doctest::Approx(l).epsilon(1e-12));
		CHECK(sums.excess_capacity == doctest::Approx(j).epsilon(1e-12));
		CHECK(l != 0.0);
		double plain = 0.0;
		for (size_t s = 0; s < cell.amount.size(); ++s) {
			plain += static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * t.species(SpeciesId{ static_cast<int32_t>(s) }).cp;
		}
		CHECK(th.heat_capacity == doctest::Approx(plain + j).epsilon(1e-12));
		CHECK(th.heat_capacity > 0.0);
	}
}

TEST_CASE("solution: a part of a brine carries its share of the excess: both parts keep their temperature (Stage 341)") {
	const SpeciesTable &t = builtin_species();
	const CellMeta open{};
	const CellState whole = brine_at({ { builtin::sodium_chloride_aq, 3.0 } }, 340.0);
	std::vector<SpeciesAmount> half;
	CellState left = whole;
	for (size_t s = 0; s < whole.amount.size(); ++s) {
		if (whole.amount[s] > 0) {
			const int64_t q = whole.amount[s] / 2;
			half.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
			left.amount[s] -= q;
		}
	}
	const Energy carried = enthalpy_carried(t, half, 340.0);
	left.energy -= carried.quanta;
	CellState moved{ std::vector<int64_t>(whole.amount.size(), 0), carried.quanta, {} };
	for (const SpeciesAmount &a : half) {
		moved.amount[static_cast<size_t>(a.species.index)] = a.amount.quanta;
	}
	CHECK(thermal_state(t, left, &open).temperature == doctest::Approx(340.0).epsilon(1e-9));
	CHECK(thermal_state(t, moved, &open).temperature == doctest::Approx(340.0).epsilon(1e-9));
}

TEST_CASE("solution: a brine's entropy holds its excess: dS/dT = (C + J) / T, and Gibbs's equation in its amounts (Stage 341)") {
	const SpeciesTable &t = builtin_species();
	const CellMeta open{};
	for (const double kelvin : { 285.0, 298.15, 350.0 }) {
		CellState cell = brine_at({ { builtin::sodium_chloride_aq, 2.0 }, { builtin::calcium_chloride_aq, 0.5 } }, kelvin);
		const Thermal th = thermal_state(t, cell, &open);
		const double h = 0.01;
		const double slope = (entropy(t, cell, kelvin + h, &open) - entropy(t, cell, kelvin - h, &open)) / (2.0 * h);
		INFO(kelvin, " K: dS/dT ", slope, " against C/T ", th.heat_capacity / kelvin);
		CHECK(slope == doctest::Approx(th.heat_capacity / kelvin).epsilon(1e-6));
		// at fixed T, dG = sum mu_i dn_i: G = H - T S moved by a little water is mu_water, h - T s + R T ln a
		const double dn = 1e-3;
		CellState more = cell;
		more.amount[static_cast<size_t>(builtin::water.index)] += mol(dn).quanta;
		bool ok = false;
		const double g0 = enthalpy_at(t, cell, kelvin, ok) - kelvin * entropy(t, cell, kelvin, &open);
		const double g1 = enthalpy_at(t, more, kelvin, ok) - kelvin * entropy(t, more, kelvin, &open);
		const SpeciesDef &w = t.species(builtin::water);
		const double mu = w.hf + w.cp * (kelvin - T0) - kelvin * (w.s0 + w.cp * std::log(kelvin / T0)) + GAS_CONSTANT * kelvin * std::log(activity(t, cell, builtin::water, &open));
		CHECK((g1 - g0) / dn == doctest::Approx(mu).epsilon(1e-7));
	}
}

TEST_CASE("solution: a probe's affinity at an extent is the moved state's, at the temperature its energy holds (Stage 341)") {
	// NaCl crystallising from a warm brine with CaCl2 (E-theta): the excess's heat moves with the extent, so the
	// temperature a probe works out is the one thermal_state gives the state it would leave
	const SpeciesTable &t = builtin_species();
	const CellMeta open{};
	const Reaction &r = reaction(builtin::reaction::sodium_chloride_crystallization);
	const CellState cell = brine_at({ { builtin::sodium_chloride_aq, 6.5 }, { builtin::calcium_chloride_aq, 0.5 } }, 345.0);
	const AffinityProbe probe(t, cell, r.terms(), &open);
	REQUIRE(probe.defined());
	for (const double extent : { 1e9, 1e11, 5e11 }) {
		double a = 0.0;
		REQUIRE(probe.at(extent, a));
		CellState moved = cell;
		for (const Term &term : r.terms()) {
			for (const auto &[s, count] : t.as_species(term.species)) {
				moved.amount[static_cast<size_t>(s.index)] += static_cast<int64_t>(term.nu) * static_cast<int64_t>(extent) * count;
			}
		}
		const Thermal th = thermal_state(t, moved, &open);
		REQUIRE(th.defined);
		bool defined = false;
		const double expected = affinity(t, moved, r.terms(), th.temperature, defined, &open);
		REQUIRE(defined);
		INFO(extent, " quanta: ", a, " against ", expected, " J/mol at ", th.temperature, " K");
		CHECK(a == doctest::Approx(expected).epsilon(1e-6));
	}
}

TEST_CASE("solution: every salt's brine keeps a positive heat capacity with its excess, to the range's edge and past it (Stage 341)") {
	// C + J > 0 wherever C > 0: a kilogram of water and each neutral salt the table dissolves, at ionic strengths 1, 6,
	// 20 (MOST_IONIC_STRENGTH) and 60 (a drying film), the layers past I 6 the temperature terms' edge's
	const SpeciesTable &t = builtin_species();
	const SolutionDef &model = t.solution();
	int salts = 0;
	double least = 1e300;
	for (int k = 0; k < t.species_count(); ++k) {
		const SpeciesDef &def = t.species(SpeciesId{ k });
		if (def.phase != Phase::Aqueous || def.charge != 0 || def.ions[0].count <= 0 || !def.has_thermo) {
			continue;
		}
		double ionic_per_mol = 0.0;
		for (const IonCount &ion : def.ions) {
			if (ion.count > 0) {
				const double z = static_cast<double>(model.ions[static_cast<size_t>(ion.ion)].charge);
				ionic_per_mol += 0.5 * static_cast<double>(ion.count) * z * z;
			}
		}
		if (!(ionic_per_mol > 0.0)) {
			continue;
		}
		++salts;
		for (const double ionic : { 1.0, 6.0, MOST_IONIC_STRENGTH, 3.0 * MOST_IONIC_STRENGTH }) {
			CellState cell{ std::vector<int64_t>(static_cast<size_t>(t.species_count()), 0), 0, {} };
			cell.amount[static_cast<size_t>(builtin::water.index)] = mol(1.0 / 0.018015).quanta;
			put_amount(t, cell, SpeciesId{ k }, mol(ionic / ionic_per_mol).quanta);
			const MatterSums sums = matter_sums(t, cell);
			REQUIRE(sums.known);
			INFO(def.id, " at I ", ionic, ": C ", sums.capacity - sums.excess_capacity, " J/K, J ", sums.excess_capacity, " J/K");
			const double own = sums.capacity - sums.excess_capacity;
			if (own > 0.0) { // (some salts' own Cp, strongly negative, takes a brine past saturation below nought before any excess)
				CHECK(sums.capacity > 0.0);
				least = std::min(least, sums.capacity / own);
			}
		}
	}
	CHECK(salts > 30);
	MESSAGE("the least share of a brine's own heat capacity kept with its excess: " << least);
}


TEST_CASE("solution: a mixture's excess is kept by its table and amounts alone: each table's and each cell's its own, asked in any order (Stage 383)") {
	const SpeciesTable &t = builtin_species();
	// a copy is a table of its own (it may be changed after, as an ideal solution's is): its serial is new
	const SpeciesTable copy = t;
	CHECK(copy.serial() != t.serial());
	CHECK(copy.serial() != 0);
	// a table with no pairs: the same species, another excess
	std::vector<ElementDef> elements;
	for (int e = 0; e < t.element_count(); ++e) {
		elements.push_back(t.element(e));
	}
	SolutionDef bare = t.solution();
	bare.pairs.clear();
	const auto plain = SpeciesTable::make(elements, std::vector<SpeciesDef>(t.all_species().begin(), t.all_species().end()), nullptr, bare);
	REQUIRE(plain.has_value());
	const CellState salt = brine_at({ { builtin::sodium_chloride_aq, 2.0 } }, 300.0), acid = brine_at({ { builtin::copper_sulfate_aq, 0.5 } }, 300.0);
	// each asked first alone, from a fresh thread (its memo empty), then all in turn on this one, again and again
	const auto alone = [](const SpeciesTable &table, const CellState &cell) {
		MatterSums out;
		std::thread([&] { out = matter_sums(table, cell); }).join();
		return out;
	};
	const MatterSums salt_t = alone(t, salt), acid_t = alone(t, acid), salt_plain = alone(*plain, salt);
	CHECK(salt_plain.excess != salt_t.excess);
	for (int round = 0; round < 3; ++round) {
		CHECK(matter_sums(t, salt).excess == salt_t.excess);
		CHECK(matter_sums(*plain, salt).excess == salt_plain.excess);
		CHECK(matter_sums(t, acid).excess == acid_t.excess);
		CHECK(matter_sums(t, acid).excess_capacity == acid_t.excess_capacity);
		bool ok = false;
		CHECK(enthalpy_at(t, salt, 310.0, ok) == enthalpy_at(t, salt, 310.0, ok));
	}
}
