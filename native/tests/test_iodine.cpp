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

TEST_CASE("measured: iodine vapour absorbs as Saiz-Lopez et al. measured, in the green most, its 1 nm means near 900 L/mol/cm at 530 to 545 nm (Stage 382)") {
	REQUIRE(optics::kind(builtin::iodine_vapour) == optics::Kind::Absorb);
	const optics::Spectrum &e = optics::spectrum(builtin::iodine_vapour);
	const auto at = [&](int nm) { return e[static_cast<size_t>(nm - 380)]; };
	// their 4.24e-18 cm2 at the band head (533.0 nm) is 1109 L/mol/cm; a nanometre's mean holds the bands and the gaps
	// between them: 911 at 533, the largest 925 at 544
	CHECK(at(533) == doctest::Approx(911.0).scale(0.0).epsilon(0.005));
	const auto most = std::max_element(e.begin(), e.end());
	CHECK(380 + (most - e.begin()) >= 530);
	CHECK(380 + (most - e.begin()) <= 550);
	CHECK(*most < 1109.0 * 1.12);
	CHECK(*most > 1109.0 * 0.8);
	// violet: green taken, blue and red let through
	CHECK(at(450) < 0.1 * at(533));
	CHECK(at(650) < 0.06 * at(533));
	CHECK(at(780) == 0.0);
	// the crystals reflect, darkly
	REQUIRE(optics::kind(builtin::iodine) == optics::Kind::Reflect);
	for (const double r : optics::spectrum(builtin::iodine)) {
		CHECK(r < 0.12);
	}
}

TEST_CASE("iodine: crystals sealed with air sublime until the gas holds the table's vapour pressure, and cool doing it (Stage 382)") {
	for (const double kelvin : { 298.15, 333.15 }) {
		CAPTURE(kelvin);
		World::Builder b(builtin_species());
		const CellId cell = b.add_cell("cell");
		b.set_amount(cell, builtin::iodine, mol(0.01)).set_amount(cell, builtin::glass, mol(1.0));
		add_air(b, cell, 0.01);
		b.set_temperature(cell, kelvin);
		Simulation sim(build(b), shipped());
		sim.set_checking(true);
		const Totals genesis = totals(builtin_species(), sim.world().snapshot());
		const StepTrace trace = sim.step();
		const double t = temperature(sim.world(), cell);
		CHECK(t < kelvin); // its heat of sublimation, from the cell
		CHECK(sim.world().amount(cell, builtin::iodine).mol() > 0.0);
		CHECK(iodine_fraction(sim.world(), cell) * P_ATMOSPHERE == doctest::Approx(table_sublimation(t)).scale(0.0).epsilon(1e-6));
		CHECK(entropy_change(builtin_species(), trace) > 0.0);
		CHECK(totals(builtin_species(), sim.world().snapshot()) == genesis);
		// D3: at its balance nothing moves
		const Snapshot rest = sim.world().snapshot();
		for (int i = 0; i < 100; ++i) {
			REQUIRE(sim.step().ledger.empty());
		}
		CHECK(sim.world().snapshot() == rest);
	}
}

TEST_CASE("iodine: its vapour past saturation deposits crystals and warms the cell; a little in a warm cell all sublimes (Stage 382)") {
	{
		World::Builder b(builtin_species());
		const CellId cell = b.add_cell("cell");
		// 0.5 % of the gas at 25 C: twelve times its vapour pressure
		b.set_amount(cell, builtin::iodine_vapour, mol(0.005)).set_amount(cell, builtin::glass, mol(1.0));
		add_air(b, cell, 0.995);
		b.set_temperature(cell, 298.15);
		Simulation sim(build(b), shipped());
		sim.set_checking(true);
		sim.step();
		const double t = temperature(sim.world(), cell);
		CHECK(t > 298.15);
		CHECK(sim.world().amount(cell, builtin::iodine).mol() > 0.004);
		CHECK(iodine_fraction(sim.world(), cell) * P_ATMOSPHERE == doctest::Approx(table_sublimation(t)).scale(0.0).epsilon(1e-6));
	}
	{
		World::Builder b(builtin_species());
		const CellId cell = b.add_cell("cell");
		// a milligram in a litre of air at 60 C: under its vapour pressure, so it all goes
		b.set_amount(cell, builtin::iodine, mol(1e-3 / 253.809)).set_amount(cell, builtin::glass, mol(1.0));
		add_air(b, cell, 0.0366);
		b.set_temperature(cell, 333.15);
		Simulation sim(build(b), shipped());
		sim.set_checking(true);
		sim.step();
		CHECK(sim.world().amount(cell, builtin::iodine).quanta == 0);
		CHECK(iodine_fraction(sim.world(), cell) * P_ATMOSPHERE < table_sublimation(temperature(sim.world(), cell)));
		CHECK(sim.step().ledger.empty());
	}
}
