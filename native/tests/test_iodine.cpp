// Iodine (GAME_SPEC §8 Iodine, Stage 382): its crystals and its violet vapour, sublimation the equilibrium law;
// the data against its sources (docs/DATA_SOURCES.md, "Iodine (Stage 382)").
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/optics.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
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

const SpeciesDef &crystal() {
	return builtin_species().species(builtin::iodine);
}
const SpeciesDef &vapour() {
	return builtin_species().species(builtin::iodine_vapour);
}

// the vapour pressure over the crystals the table implies, Pa: where the two have one chemical potential
double table_sublimation(double t) {
	const double dh = (vapour().hf - crystal().hf) + (vapour().cp - crystal().cp) * (t - T0);
	const double ds = (vapour().s0 - crystal().s0) + (vapour().cp - crystal().cp) * std::log(t / T0);
	return P_STANDARD * std::exp(-(dh - t * ds) / (GAS_CONSTANT * t));
}

// the iodine's share of a cell's gas
double iodine_fraction(const World &world, CellId cell) {
	double gas = 0.0;
	for (int s = 0; s < world.species().species_count(); ++s) {
		if (world.species().species(SpeciesId{ s }).phase == Phase::Gas) {
			gas += world.amount(cell, SpeciesId{ s }).mol();
		}
	}
	return gas > 0.0 ? world.amount(cell, builtin::iodine_vapour).mol() / gas : 0.0;
}

void add_air(World::Builder &b, CellId cell, double n) {
	b.set_amount(cell, builtin::nitrogen, mol(0.79 * n)).set_amount(cell, builtin::oxygen, mol(0.21 * n));
}

} // namespace

TEST_CASE("measured: iodine's vapour pressure over its crystals is JANAF's and the CRC's, 41 Pa at 25 C; its vapour diffuses in air as Takahashi measured; its crystals as dense as the CRC's (Stage 382)") {
	// the CRC Handbook's density of iodine's crystals, 4.933 g/cm3
	const SpeciesDef &crystal = builtin_species().species(builtin::iodine);
	REQUIRE(crystal.molar_volume > 0.0);
	CHECK(static_cast<double>(builtin_species().molar_mass_ug(builtin::iodine)) * 1e-9 / crystal.molar_volume == doctest::Approx(4933.0).scale(0.0).epsilon(1e-4));
	// NIST-JANAF I-027's dfG of I2(g) over I2(cr), the reference state: p = 1 bar e^(-dfG / RT)
	for (const auto &[kelvin, dfg] : { std::pair{ 298.15, 19325.0 }, std::pair{ 300.0, 19058.0 }, std::pair{ 350.0, 11910.0 } }) {
		CAPTURE(kelvin);
		CHECK(table_sublimation(kelvin) == doctest::Approx(P_STANDARD * std::exp(-dfg / (GAS_CONSTANT * kelvin))).scale(0.0).epsilon(0.005));
	}
	// the CRC Handbook's vapour pressure of iodine (solid): 1 mmHg at 38.7 C, 10 mmHg at 73.2 C (its rounding: a few %)
	CHECK(table_sublimation(273.15 + 38.7) / 133.322 == doctest::Approx(1.0).scale(0.0).epsilon(0.08));
	CHECK(table_sublimation(273.15 + 73.2) / 133.322 == doctest::Approx(10.0).scale(0.0).epsilon(0.03));
	// at the melting point (JANAF's 386.75 K) the triple point's 12.07 kPa
	CHECK(table_sublimation(386.75) == doctest::Approx(12070.0).scale(0.0).epsilon(0.03));
	MESSAGE("iodine over its crystals: " << table_sublimation(298.15) << " Pa at 25 C, " << table_sublimation(333.15) << " Pa at 60 C");
	// Takahashi 1966: about 0.08 cm2/s in air at room temperature
	CHECK(gas_diffusion(builtin_species(), builtin::iodine_vapour, 298.15) == doctest::Approx(0.08e-4).scale(0.0).epsilon(0.005));
	CHECK(gas_diffusion(builtin_species(), builtin::iodine_vapour, 333.15) > gas_diffusion(builtin_species(), builtin::iodine_vapour, 298.15));
}

TEST_CASE("measured: iodine vapour absorbs the green most, as Spietz et al. and Saiz-Lopez et al. measured it, its fine bands smoothed (Stage 382, 520)") {
	REQUIRE(optics::kind(builtin::iodine_vapour) == optics::Kind::Absorb);
	const optics::Spectrum &e = optics::spectrum(builtin::iodine_vapour);
	const auto at = [&](int nm) { return e[static_cast<size_t>(nm - 380)]; };
	// Spietz et al. 2006: 2.186e-18 cm2 at 500 nm, where no fine band is
	CHECK(at(500) * 1000.0 * std::log(10.0) / 6.02214076e23 == doctest::Approx(2.186e-18).scale(0.0).epsilon(0.04));
	// Saiz-Lopez et al. 2004's nanometre's means there and at 550 nm: 601 and 615 L/mol/cm
	CHECK(at(500) == doctest::Approx(601.0).scale(0.0).epsilon(0.03));
	CHECK(at(550) == doctest::Approx(615.0).scale(0.0).epsilon(0.06));
	// (at the bands' heads, 533 and 544 nm, theirs reach 911 and 925: the smooth curve runs under them)
	CHECK(at(533) == doctest::Approx(734.4).scale(0.0).epsilon(0.001));
	const auto most = std::max_element(e.begin(), e.end());
	CHECK(380 + (most - e.begin()) >= 515);
	CHECK(380 + (most - e.begin()) <= 535);
	// violet: green taken, blue and red let through
	CHECK(at(450) < 0.12 * at(533));
	CHECK(at(650) < 0.06 * at(533));
	CHECK(at(780) < 0.02 * at(533));
	// the crystals reflect, darkly
	REQUIRE(optics::kind(builtin::iodine) == optics::Kind::Reflect);
	for (const double r : optics::spectrum(builtin::iodine)) {
		CHECK(r < 0.12);
	}
}

namespace {

// a cell of crystals (`crystals` of them) and air at a temperature, glass to hold its heat
Simulation sealed(double iodine_mol, int64_t crystals, double vapour_mol, double air_mol, double kelvin) {
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("cell");
	if (iodine_mol > 0.0) {
		b.set_amount(cell, builtin::iodine, mol(iodine_mol)).set_particles(cell, builtin::iodine, crystals);
	}
	if (vapour_mol > 0.0) {
		b.set_amount(cell, builtin::iodine_vapour, mol(vapour_mol));
	}
	b.set_amount(cell, builtin::glass, mol(1.0));
	add_air(b, cell, air_mol);
	b.set_temperature(cell, kelvin);
	Simulation sim(build(b), shipped());
	sim.set_checking(true);
	sim.set_step_seconds(0.25);
	return sim;
}

} // namespace

TEST_CASE("iodine: crystals sealed with air sublime as fast as their vapour spreads from them through the air (Maxwell's law: a sphere in still gas, Sh 2), until the gas holds the table's vapour pressure; they cool doing it (Stage 382)") {
	for (const double kelvin : { 298.15, 333.15 }) {
		CAPTURE(kelvin);
		Simulation sim = sealed(0.01, 20, 0.0, 0.01, kelvin);
		const CellId cell{ 0 };
		const Totals genesis = totals(builtin_species(), sim.world().snapshot());
		// its first step from none: each crystal gives off 2 pi d D c_sat a second (its surface's own step some five
		// thousand times faster, in series)
		const double d = particle_diameter(builtin_species(), sim.world().snapshot_cell(cell), builtin::iodine);
		const double each = 2.0 * 3.14159265358979 * d * gas_diffusion(builtin_species(), builtin::iodine_vapour, kelvin) * table_sublimation(kelvin) / (GAS_CONSTANT * kelvin);
		const StepTrace first = sim.step();
		const double sublimed = 0.01 - sim.world().amount(cell, builtin::iodine).mol();
		MESSAGE("at " << kelvin << " K: crystals of " << d * 1000.0 << " mm, " << sublimed / sim.step_seconds() * 253.809e6 << " ug/s at first (Maxwell's " << 20.0 * each * 253.809e6 << ")");
		CHECK(sublimed / sim.step_seconds() == doctest::Approx(20.0 * each).scale(0.0).epsilon(0.02));
		CHECK(entropy_change(builtin_species(), first) > 0.0);
		// ten minutes on: at its vapour pressure, the cell cooler by its heat of sublimation
		double half = -1.0;
		for (int i = 0; i < 2400; ++i) {
			sim.step();
			if (half < 0.0 && iodine_fraction(sim.world(), cell) * P_ATMOSPHERE > 0.5 * table_sublimation(temperature(sim.world(), cell))) {
				half = (i + 2) * sim.step_seconds();
			}
		}
		const double t = temperature(sim.world(), cell);
		MESSAGE("half its vapour pressure in " << half << " s; after ten minutes " << iodine_fraction(sim.world(), cell) * P_ATMOSPHERE << " Pa at " << t << " K (the table's " << table_sublimation(t) << ")");
		CHECK(half > 5.0); // (not at once)
		CHECK(t < kelvin);
		CHECK(sim.world().amount(cell, builtin::iodine).mol() > 0.0);
		CHECK(iodine_fraction(sim.world(), cell) * P_ATMOSPHERE == doctest::Approx(table_sublimation(t)).scale(0.0).epsilon(1e-3));
		CHECK(totals(builtin_species(), sim.world().snapshot()) == genesis);
		// D3: at its balance, all but nothing moves
		const double held = sim.world().amount(cell, builtin::iodine_vapour).mol();
		for (int i = 0; i < 100; ++i) {
			sim.step();
		}
		CHECK(std::fabs(sim.world().amount(cell, builtin::iodine_vapour).mol() - held) < 1e-4 * held);
	}
}

TEST_CASE("iodine: its vapour past saturation deposits on crystals there and warms the cell, and with none it condenses only to its liquid's vapour pressure, a mist (a surface to grow on: no crystal forms in the gas); a little in a warm cell all sublimes (Stage 382, 572)") {
	// 0.5 % of the gas at 25 C (1.2 L), twelve times its vapour pressure, over 20 crystals: at first each takes 2 pi d D
	// (c - c_sat) a second; in an hour most of the excess is on them, the cell warmed by its heat
	{
		Simulation sim = sealed(0.001, 20, 2.5e-4, 0.04975, 298.15);
		const CellId cell{ 0 };
		const double d = particle_diameter(builtin_species(), sim.world().snapshot_cell(cell), builtin::iodine);
		const double c = 0.005 * P_ATMOSPHERE / (GAS_CONSTANT * 298.15), c_sat = table_sublimation(298.15) / (GAS_CONSTANT * 298.15);
		const double each = 2.0 * 3.14159265358979 * d * gas_diffusion(builtin_species(), builtin::iodine_vapour, 298.15) * (c - c_sat);
		sim.step();
		const double grown = sim.world().amount(cell, builtin::iodine).mol() - 0.001;
		CHECK(grown / sim.step_seconds() == doctest::Approx(20.0 * each).scale(0.0).epsilon(0.03));
		for (int i = 0; i < 4 * 3600; ++i) {
			sim.step();
		}
		const double t = temperature(sim.world(), cell);
		MESSAGE("supersaturated over 20 crystals: " << grown / sim.step_seconds() * 253.809e6 << " ug/s at first (Maxwell's " << 20.0 * each * 253.809e6 << "); after an hour " << iodine_fraction(sim.world(), cell) * P_ATMOSPHERE << " Pa at " << t << " K (the table's " << table_sublimation(t) << "), " << sim.world().amount(cell, builtin::iodine).mol() * 1e3 << " mmol of crystals");
		CHECK(t > 298.15);
		CHECK(sim.world().amount(cell, builtin::iodine).mol() > 0.001 + 0.8 * (2.5e-4 - 0.05 * table_sublimation(298.15) / P_ATMOSPHERE));
		CHECK(iodine_fraction(sim.world(), cell) * P_ATMOSPHERE < 2.0 * table_sublimation(t));
	}
	// (Stage 572) with none, its liquid's: the vapour over the liquid's vapour pressure condenses as a liquid would, to a mist of
	// iodine held under its melting point (as every vapour over its liquid's pressure does: the liquid's change is an equilibrium),
	// not to the crystals' lower pressure, which need a surface
	{
		// (the mist, 88 K under its melting point, then freezes in its time, Stage 567's pace: crystals, and the crystals' pressure)
		Simulation sim = sealed(0.0, 0, 0.005, 0.995, 298.15);
		const CellId cell{ 0 };
		const SpeciesDef &l = builtin_species().species(builtin::iodine_l), &c = builtin_species().species(builtin::iodine);
		const auto liquid_pa = [&](double t) {
			const auto gibbs = [&](const SpeciesDef &d) { return d.hf + d.cp * (t - T0) - t * (d.s0 + d.cp * std::log(t / T0)); };
			return table_sublimation(t) * std::exp((gibbs(l) - gibbs(c)) / (GAS_CONSTANT * t));
		};
		bool held = false; // at the liquid's pressure, a mist with no crystal yet
		double most_over = 0.0; // the most the vapour stood over the liquid's pressure once it was held there
		for (int i = 0; i < 240; ++i) {
			sim.step();
			const double t = temperature(sim.world(), cell), pa = iodine_fraction(sim.world(), cell) * P_ATMOSPHERE, liquid = liquid_pa(t);
			const double mist = sim.world().amount(cell, builtin::iodine_l).mol(), crystals = sim.world().amount(cell, builtin::iodine).mol();
			if (!held && mist > 0.0 && crystals < 0.01 * mist && std::fabs(pa / liquid - 1.0) < 0.02) {
				held = true;
				MESSAGE("with no crystals, after " << i + 1 << " steps: " << pa << " Pa at " << t << " K, the liquid's " << liquid << " Pa, " << mist * 1e3 << " mmol of mist");
			}
			most_over = held ? std::max(most_over, pa / liquid - 1.0) : most_over;
		}
		const double t = temperature(sim.world(), cell);
		MESSAGE("after 240 steps: " << iodine_fraction(sim.world(), cell) * P_ATMOSPHERE << " Pa at " << t << " K, " << sim.world().amount(cell, builtin::iodine_l).mol() * 1e3 << " mmol of mist, " << sim.world().amount(cell, builtin::iodine).mol() * 1e3 << " mmol of crystals");
		CHECK(held);
		CHECK(most_over < 0.02); // (never past the liquid's again, once there)
		CHECK(iodine_fraction(sim.world(), cell) * P_ATMOSPHERE < 1.02 * liquid_pa(t));
	}
	// a milligram in a litre of air at 60 C: under its vapour pressure, so it all goes, in its time
	{
		Simulation sim = sealed(1e-3 / 253.809, 1, 0.0, 0.0366, 333.15);
		const CellId cell{ 0 };
		for (int i = 0; i < 4800 && sim.world().amount(cell, builtin::iodine).quanta > 0; ++i) {
			sim.step();
		}
		CHECK(sim.world().amount(cell, builtin::iodine).quanta == 0);
		CHECK(iodine_fraction(sim.world(), cell) * P_ATMOSPHERE < table_sublimation(temperature(sim.world(), cell)));
	}
}

TEST_CASE("measured: iodine in an oil is violet: Benesi and Hildebrand's band at heptane's 520 nm, 910 L/mol cm, sixty nanometres redder than in water, the green and yellow taken, red and blue left (Stage 572)") {
	using namespace builtin;
	const auto at = [](SpeciesId s, int nm) { return optics::spectrum(s)[static_cast<size_t>(nm - 380)]; };
	CHECK(at(iodine_l, 520) == doctest::Approx(910.0).epsilon(0.01));
	int peak = 380, water_peak = 380;
	for (int nm = 380; nm <= 780; ++nm) {
		peak = at(iodine_l, nm) > at(iodine_l, peak) ? nm : peak;
		water_peak = at(iodine_aq, nm) > at(iodine_aq, water_peak) ? nm : water_peak;
	}
	CHECK(peak >= 518);
	CHECK(peak <= 522);
	CHECK(peak - water_peak >= 50);
	// their curve's half heights (CCl4's 473.5 and 561.4 nm, moved by 3): the blue under 450 nm and the red past 620 nm let through
	CHECK(at(iodine_l, 476) == doctest::Approx(0.5 * 910.0).epsilon(0.05));
	CHECK(at(iodine_l, 564) == doctest::Approx(0.5 * 910.0).epsilon(0.05));
	CHECK(at(iodine_l, 440) < 0.1 * 910.0);
	CHECK(at(iodine_l, 640) < 0.05 * 910.0);
}

TEST_CASE("measured: starch with iodine is blue: Baldwin's band, 43,000 L/mol cm at its peak by 628 nm, half height at 524 and 753 nm, Swanson's 0.36 of it at 480 nm; the red and orange taken, the blue left (Stage 572)") {
	using namespace builtin;
	const auto at = [](SpeciesId s, int nm) { return optics::spectrum(s)[static_cast<size_t>(nm - 380)]; };
	int peak = 380;
	for (int nm = 380; nm <= 780; ++nm) {
		peak = at(starch_iodine_aq, nm) > at(starch_iodine_aq, peak) ? nm : peak;
	}
	MESSAGE("peak " << at(starch_iodine_aq, peak) << " at " << peak << " nm");
	CHECK(at(starch_iodine_aq, peak) == doctest::Approx(43000.0).scale(0.0).epsilon(0.01));
	CHECK(peak >= 615);
	CHECK(peak <= 635);
	CHECK(at(starch_iodine_aq, 524) == doctest::Approx(21500.0).scale(0.0).epsilon(0.05));
	CHECK(at(starch_iodine_aq, 753) == doctest::Approx(21500.0).scale(0.0).epsilon(0.05));
	// Swanson 1948, the iodine blank taken off: 0.357 of the peak at 480 nm (Baldwin's 0.363)
	CHECK(at(starch_iodine_aq, 480) / at(starch_iodine_aq, peak) == doctest::Approx(0.36).scale(0.0).epsilon(0.03));
	// fifty times iodine's own colour in water at its peak; the blue end let through
	CHECK(at(starch_iodine_aq, peak) > 30.0 * at(iodine_aq, 460));
	CHECK(at(starch_iodine_aq, 440) < 0.3 * at(starch_iodine_aq, peak));
	CHECK(optics::spectrum(starch_aq)[200] == 0.0); // (starch alone is colourless)
}
