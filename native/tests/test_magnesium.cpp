// Magnesium burned in air (GAME_SPEC §7, Stage 111): the surface law driven by a gas (its partial pressure, its
// diffusion to the grains); magnesium's oxidation held to Wu et al.'s mass gain at 500 C, the hydroxide's
// dehydroxylation to Trittschack et al.'s DTG peaks; the nitride where the oxygen runs out; every element and the
// energy kept.
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/optics.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <utility>
#include <vector>

using namespace chem;

namespace {

Amount mol(double n) {
	return Amount{ static_cast<int64_t>(std::llround(n / MOL_PER_QUANTUM)) };
}

const Reaction &shipped(int r) {
	return builtin_reactions()[static_cast<size_t>(r)];
}

double mol_of(const World &w, CellId c, SpeciesId s) {
	return static_cast<double>(w.snapshot_cell(c).amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM;
}

// N equal spheres of n mol of a solid: their area, m^2
double area_of(SpeciesId s, double n, int64_t particles) {
	const double v = builtin_species().species(s).molar_volume;
	return 4.835975862049409 * std::cbrt(static_cast<double>(particles)) * std::pow(n * v, 2.0 / 3.0);
}

// a rigid cell of `ml` holding `mg` mol of magnesium as `grains` grains in a gas of `o2` and `n2` shares, held at
// `kelvin` by a reservoir, joined to an open air that keeps its gas (its exchange `exchange`, m)
struct Crucible {
	World world;
	CellId cell, air;
};
Crucible crucible(double mg, int64_t grains, double o2, double n2, double kelvin, double ml = 30.0, double exchange = 0.0) {
	World::Builder b(builtin_species());
	const CellId hot = b.add_reservoir("furnace", kelvin);
	const CellId room = b.add_reservoir("room", 293.15);
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::oxygen, mol(0.21 * 1000.0)).set_amount(air, builtin::nitrogen, mol(0.79 * 1000.0)).set_temperature(air, 293.15);
	b.add_edge(air, room, PHASES_NONE, 1000.0);
	const CellId cell = b.add_rigid_cell("crucible", ml * 1e-6);
	const double n = P_ATMOSPHERE * ml * 1e-6 / (GAS_CONSTANT * kelvin);
	b.set_amount(cell, builtin::magnesium, mol(mg));
	b.set_particles(cell, builtin::magnesium, grains);
	if (o2 > 0.0) {
		b.set_amount(cell, builtin::oxygen, mol(o2 * n));
	}
	if (n2 > 0.0) {
		b.set_amount(cell, builtin::nitrogen, mol(n2 * n));
	}
	b.set_temperature(cell, kelvin);
	b.add_edge(cell, hot, PHASES_NONE, 50.0);
	Edge mouth;
	mouth.a = cell;
	mouth.b = air;
	mouth.phases = PHASES_GAS;
	mouth.exchange = exchange;
	b.add_edge_as(mouth);
	std::string why;
	auto w = b.build(&why);
	REQUIRE_MESSAGE(w.has_value(), why);
	return Crucible{ std::move(*w), cell, air };
}

} // namespace

TEST_CASE("measured: magnesium oxidises in air at 500 C as Wu et al.'s bulk magnesium gained, 5.49 mg/cm^2 of oxygen in 22 h (Stage 111)") {
	// (Wu et al. 2022, Corros. Sci. 195, Table 3: pure Mg at 500 C in air, dm = 9.43e-3 t^2.06 mg/cm^2, t in h; its mean
	// over their 22 h: the law's rate is linear in time; Ea 148 kJ/mol, Nie, Schoenitz and Dreizin 2016)
	const Kinetics &k = shipped(builtin::reaction::magnesium_oxidation).kinetics();
	REQUIRE(k.law == Kinetics::Law::Surface);
	CHECK(k.activation == doctest::Approx(148.0e3));
	// a lump of 0.2 mol (its area hardly moves: 0.3 % of it oxidised), its crucible open to the room's air
	Crucible c = crucible(0.2, 1, 0.21, 0.79, 773.15, 30.0, 1.0);
	const double area = area_of(builtin::magnesium, 0.2, 1);
	Simulation sim(std::move(c.world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_step_seconds(60.0);
	for (int i = 0; i < 22 * 60; ++i) {
		sim.step();
	}
	const double oxide = mol_of(sim.world(), c.cell, builtin::magnesium_oxide);
	const double gained = oxide * 15.999 * 1000.0 / (area * 1e4); // mg of oxygen per cm^2
	MESSAGE(oxide << " mol of oxide on " << area * 1e4 << " cm^2: " << gained << " mg/cm^2 of oxygen (Wu: 5.494)");
	CHECK(gained == doctest::Approx(9.43e-3 * std::pow(22.0, 2.06)).epsilon(0.03));
}

TEST_CASE("measured: magnesium hydroxide's dehydroxylation peaks where Trittschack et al.'s DTG did at each heating rate, 1 to 32 K/min (Stage 111)") {
	// (Trittschack, Grobety and Brodard 2014, Phys. Chem. Minerals 41, Table 2: brucite under N2; the law fitted by
	// Kissinger's method to their peaks, 145.5 kJ/mol, as Butt et al.'s 146 isothermal)
	const Kinetics &k = shipped(builtin::reaction::magnesium_hydroxide_dehydroxylation).kinetics();
	REQUIRE(k.law == Kinetics::Law::FirstOrder);
	const double beta[] = { 1, 2, 4, 8, 12, 16, 32 }, peak[] = { 340.2, 353.1, 367.9, 383.4, 393.0, 399.0, 418.8 };
	for (int i = 0; i < 7; ++i) {
		// first order, heated from 300 K at beta: where it goes fastest
		double t = 300.0, done = 0.0, fastest = 0.0, at = 0.0;
		const double dt = 0.05, rise = beta[i] / 60.0;
		while (done < 0.999 && t < 1000.0) {
			const double rate = k.prefactor * std::exp(-k.activation / (GAS_CONSTANT * t)) * (1.0 - done);
			if (rate > fastest) {
				fastest = rate;
				at = t;
			}
			done += rate * dt;
			t += rise * dt;
		}
		MESSAGE(beta[i] << " K/min: peaks at " << at - 273.15 << " C (theirs " << peak[i] << ")");
		CHECK(at - 273.15 == doctest::Approx(peak[i]).epsilon(3.0 / peak[i]));
	}
}

TEST_CASE("magnesium in air: its oxygen taken, not its nitrogen; its nitride where the oxygen has run out; neither in nitrogen-free air's place, at a surface driven by a gas (Stage 111)") {
	// in air at 700 C, an open crucible: oxide, and under 1 % of the product as nitride (Moser et al.: pure MgO by XRD)
	{
		Crucible c = crucible(0.01, 60, 0.21, 0.79, 973.15, 30.0, 1.0);
		Simulation sim(std::move(c.world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
		sim.set_step_seconds(1.0);
		for (int i = 0; i < 600; ++i) {
			sim.step();
		}
		const double oxide = mol_of(sim.world(), c.cell, builtin::magnesium_oxide), nitride = mol_of(sim.world(), c.cell, builtin::magnesium_nitride);
		MESSAGE("open, 700 C, ten minutes: " << oxide << " mol of oxide, " << nitride << " of nitride; " << mol_of(sim.world(), c.cell, builtin::magnesium) << " of magnesium left");
		CHECK(oxide > 0.0);
		CHECK(3.0 * nitride < 0.01 * (oxide + 3.0 * nitride));
	}
	// shut, its oxygen gone: the nitride forms
	{
		Crucible c = crucible(0.01, 60, 0.0, 1.0, 973.15);
		Simulation sim(std::move(c.world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
		sim.set_step_seconds(1.0);
		for (int i = 0; i < 600; ++i) {
			sim.step();
		}
		const double nitride = mol_of(sim.world(), c.cell, builtin::magnesium_nitride);
		MESSAGE("in nitrogen alone, 700 C, ten minutes: " << nitride << " mol of nitride");
		CHECK(nitride > 0.0);
		// (what it takes of the gas draws the room's air in through its mouth: a little oxide from that air's oxygen)
		CHECK(mol_of(sim.world(), c.cell, builtin::magnesium_oxide) < nitride);
	}
	// the surface law's gas driver: its rate the law's at the partial pressure, and its transport the gas's diffusion
	{
		Crucible c = crucible(0.01, 60, 0.21, 0.79, 773.15);
		const CellState &state = c.world.snapshot_cell(c.cell);
		const Reaction &r = shipped(builtin::reaction::magnesium_oxidation);
		const SurfaceSteps steps = surface_steps(builtin_species(), state, r, 773.15, 1.0e5, 0.0, nullptr, P_ATMOSPHERE);
		const double expected = r.kinetics().prefactor * std::exp(-r.kinetics().activation / (GAS_CONSTANT * 773.15)) * 0.21 * P_ATMOSPHERE / P_STANDARD * (1.0 - std::exp(-1.0e5 / (GAS_CONSTANT * 773.15)));
		CHECK(steps.surface == doctest::Approx(expected).epsilon(1e-3));
		CHECK(steps.transported);
		const double d = particle_diameter(builtin_species(), state, builtin::magnesium);
		const double transport = 2.0 * gas_diffusion(builtin_species(), builtin::oxygen, 773.15) / d * 0.21 * P_ATMOSPHERE / (GAS_CONSTANT * 773.15);
		CHECK(steps.transport == doctest::Approx(transport).epsilon(1e-3));
	}
}

TEST_CASE("magnesium burned: every element and the energy kept on every step; water turns its nitride to hydroxide and ammonia, and heat the hydroxide to oxide (Stage 111)") {
	Crucible c = crucible(0.01, 60, 0.21, 0.79, 1073.15, 30.0, 0.01);
	Simulation sim(std::move(c.world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(true);
	sim.set_step_seconds(0.5);
	for (int i = 0; i < 240; ++i) {
		const StepTrace trace = sim.step();
		REQUIRE(check_all(builtin_species(), trace, sim.equilibria()).empty());
	}
	MESSAGE("at 800 C, two minutes, its lid near shut: " << mol_of(sim.world(), c.cell, builtin::magnesium_oxide) << " mol of oxide, " << mol_of(sim.world(), c.cell, builtin::magnesium_nitride)
									<< " of nitride, " << mol_of(sim.world(), c.cell, builtin::magnesium) << " of magnesium left");
	CHECK(mol_of(sim.world(), c.cell, builtin::magnesium_oxide) > 0.0);
	// the nitride in hot water: hydroxide and ammonia
	{
		World::Builder b(builtin_species());
		const CellId hot = b.add_reservoir("bath", 343.15);
		const CellId cell = b.add_cell("dish");
		b.set_amount(cell, builtin::magnesium_nitride, mol(0.001));
		// as a burning makes it: grains of its 10 um
		const double grain = 3.14159265358979323846 / 6.0 * std::pow(10e-6, 3.0);
		b.set_particles(cell, builtin::magnesium_nitride, std::llround(0.001 * builtin_species().species(builtin::magnesium_nitride).molar_volume / grain));
		b.set_amount(cell, builtin::water, mol(0.5));
		b.set_temperature(cell, 343.15);
		b.add_edge(cell, hot, PHASES_NONE, 10.0);
		std::string why;
		auto w = b.build(&why);
		REQUIRE_MESSAGE(w.has_value(), why);
		Simulation wet(std::move(*w), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
		wet.set_step_seconds(1.0);
		for (int i = 0; i < 600; ++i) {
			wet.step();
		}
		const double left = mol_of(wet.world(), cell, builtin::magnesium_nitride), hydroxide = mol_of(wet.world(), cell, builtin::magnesium_hydroxide);
		MESSAGE("in water at 70 C, ten minutes: " << left << " mol of nitride left, " << hydroxide << " of hydroxide");
		CHECK(left < 0.0001);
		CHECK(hydroxide > 0.0027);
	}
}

TEST_CASE("measured: magnesium oxide and nitride are NIST-JANAF's and CODATA's, aluminium and lead the CRC's specific heats and CODATA's entropies (Stage 111)") {
	// (MgO: CODATA's formation and entropy, Cp from JANAF's Shomate fit at 298.15 K; Mg3N2: JANAF; Al and Pb: the CRC
	// Handbook's heat capacity at 25 C, CODATA's entropy; densities the X-ray density of periclase (Hazen 1976's a 4.211 A)
	// and the CRC's)
	const SpeciesTable &t = builtin_species();
	struct Row {
		SpeciesId id;
		double hf_kj, s0, cp, density;
	};
	const Row rows[] = {
		{ builtin::magnesium_oxide, -601.6, 26.95, 37.02, 3.585 },
		{ builtin::magnesium_nitride, -461.08, 87.86, 104.53, 2.71 },
		{ builtin::aluminium, 0.0, 28.3, 24.2, 2.70 },
		{ builtin::lead, 0.0, 64.8, 26.65, 11.34 },
	};
	for (const Row &r : rows) {
		const SpeciesDef &d = t.species(r.id);
		CHECK(d.hf == doctest::Approx(r.hf_kj * 1000.0));
		CHECK(d.s0 == doctest::Approx(r.s0));
		CHECK(d.cp == doctest::Approx(r.cp));
		const double grams_per_mol = static_cast<double>(t.molar_mass_ug(r.id)) * 1e-6;
		CHECK(grams_per_mol / (d.molar_volume * 1e6) == doctest::Approx(r.density).epsilon(1e-3));
	}
	// the heat a lump of each gives between 100 C and 25 C, per gram: what experiment 21 finds, against the CRC's 25 C
	// values (constant heat capacities: GAME_SPEC §4.1; the mean over 25 to 100 C some 1 to 3 % higher, Open)
	CHECK(t.species(builtin::aluminium).cp / 26.9815 == doctest::Approx(0.8969).epsilon(1e-3));
	CHECK(t.species(builtin::lead).cp / 207.2 == doctest::Approx(0.1286).epsilon(1e-3));
}

TEST_CASE("measured: aluminium and lead reflect their measured n + k by Fresnel: aluminium bright, lead a dull grey (Stage 111)") {
	// (McPeak et al. 2015's aluminium, 550 nm a measured point: n 0.789405353, k 5.851936501; Mathewson and Myers 1971's
	// lead, about 0.66 at 550 nm between their points)
	const auto fresnel = [](double n, double k) { return ((n - 1.0) * (n - 1.0) + k * k) / ((n + 1.0) * (n + 1.0) + k * k); };
	const auto at = [](SpeciesId s, int nm) { return optics::spectrum(s)[static_cast<size_t>(nm - 380)]; };
	CHECK(at(builtin::aluminium, 550) == doctest::Approx(fresnel(0.789405353, 5.851936501)).epsilon(1e-6));
	CHECK(at(builtin::aluminium, 550) == doctest::Approx(0.916).epsilon(0.005));
	CHECK(at(builtin::lead, 550) == doctest::Approx(0.66).epsilon(0.02));
}

TEST_CASE("measured: magnesium's vapour is JANAF's, and spreads as Aref'ev et al. measured it in argon, scaled to nitrogen (Stage 1356)") {
	const SpeciesDef &metal = builtin_species().species(builtin::magnesium), &gas = builtin_species().species(builtin::magnesium_vapour);
	// NIST-JANAF Mg-005 at 298.15 K: dfG 112.522 kJ/mol
	CHECK(gas.hf - metal.hf - T0 * (gas.s0 - metal.s0) == doctest::Approx(112522.0).scale(0.0).epsilon(0.001));
	// P D = 15.7 N/s (T / 1030)^1.73 in argon; cadmium's nitrogen over argon 7.8 / 6.8
	for (const double kelvin : { 950.0, 1030.0, 1150.0 }) {
		CAPTURE(kelvin);
		CHECK(gas_diffusion(builtin_species(), builtin::magnesium_vapour, kelvin) == doctest::Approx(15.7 / 101325.0 * std::pow(kelvin / 1030.0, 1.73) * 7.8 / 6.8).scale(0.0).epsilon(0.01));
	}
}

TEST_CASE("measured, known wrong: magnesium's vapour pressure against Alcock, Itkin and Horrigan's 5 % (Stage 1356)") {
	// the limit is the source's own, 5 %; past it is listed as known wrong, never a wider limit: the metal's heat capacity is constant
	const SpeciesDef &metal = builtin_species().species(builtin::magnesium), &gas = builtin_species().species(builtin::magnesium_vapour);
	const std::pair<double, double> known_wrong[] = { { 600.0, 1.069 }, { 700.0, 1.086 }, { 800.0, 1.105 }, { 900.0, 1.125 } };
	for (const auto &[t, off] : known_wrong) {
		const double dcp = gas.cp - metal.cp, dh = gas.hf - metal.hf + dcp * (t - T0), ds = gas.s0 - metal.s0 + dcp * std::log(t / T0);
		const double ours = P_STANDARD * std::exp(-(dh - t * ds) / (GAS_CONSTANT * t)), theirs = 101325.0 * std::pow(10.0, 8.489 - 7813.0 / t - 0.8253 * std::log10(t));
		MESSAGE("known wrong (magnesium_vapour_pressure): " << ours / theirs << " of Alcock's at " << t << " K, where 5 % is the limit");
		CHECK(ours / theirs == doctest::Approx(off).scale(0.0).epsilon(0.002));
	}
}
