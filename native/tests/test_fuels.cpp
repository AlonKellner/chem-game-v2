// Fuels (GAME_SPEC §7, §8, Stage 565): propane and butane, liquid in a cartridge and gas over it, methanol and
// propan-2-ol for the spirit burner; each held to its sources at the sources' own conditions (docs/DATA_SOURCES.md,
// "Fuels (Stage 565)").
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace chem;

namespace {

const SpeciesTable &table() {
	return builtin_species();
}

Amount mol(double n) {
	return Amount{ static_cast<int64_t>(std::llround(n / MOL_PER_QUANTUM)) };
}

// a liquid at T with a trace of its vapour in nitrogen: the vapour's partial pressure in equilibrium with it (Pa), from
// the vaporisation's affinity there, A = RT ln(p* / p) (test_liquids.cpp's, for one liquid)
double vapour_pressure(SpeciesId liquid, SpeciesId vapour, double kelvin) {
	World::Builder b(table());
	const CellId cell = b.add_cell("flask");
	b.set_amount(cell, liquid, mol(1.0));
	b.set_amount(cell, vapour, mol(1e-4));
	b.set_amount(cell, builtin::nitrogen, mol(1.0));
	b.set_temperature(cell, kelvin);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	const Term terms[] = { { liquid, -1 }, { vapour, 1 } };
	bool defined = false;
	const double a = affinity(table(), world->snapshot_cell(cell), terms, kelvin, defined);
	REQUIRE(defined);
	return 1e-4 / (1.0 + 1e-4) * P_ATMOSPHERE * std::exp(a / (GAS_CONSTANT * kelvin));
}

double antoine(double a, double b, double c, double kelvin) {
	return 1e5 * std::pow(10.0, a - b / (kelvin + c));
}

double hf(SpeciesId s) {
	return table().species(s).hf / 1000.0; // kJ/mol
}

const Reaction &reaction(int id) {
	return builtin_reactions()[static_cast<size_t>(id)];
}

} // namespace

TEST_CASE("measured: the fuels' vapour pressures are NIST's Antoine rows, a cartridge's from -20 C to 60 C, the alcohols' to their boiling points (Stage 565)") {
	struct Row {
		double low, high, a, b, c;
	};
	struct Fuel {
		SpeciesId liquid, vapour;
		std::vector<Row> rows;
		double low, high, within;
	};
	// NIST WebBook's rows: propane Rips 1963 and Helgeson and Sage 1967; butane Aston and Messerly 1940 and Das, Reed et
	// al. 1973; methanol Ambrose and Sprake 1970; propan-2-ol Biddiscombe, Collerson et al. 1963. A constant heat
	// capacity and an ideal vapour bend the curve a little away from them over 80 K: within 2 %
	const Fuel fuels[] = {
		{ builtin::propane, builtin::propane_vapour, { { 230.6, 277.6, 3.98292, 819.296, -24.417 }, { 277.6, 360.8, 4.53678, 1149.36, 24.906 } }, 253.15, 333.15, 0.02 },
		{ builtin::butane, builtin::butane_vapour, { { 195.11, 272.7, 3.85002, 909.65, -36.146 }, { 272.7, 425.0, 4.35576, 1175.581, -2.071 } }, 253.15, 333.15, 0.015 },
		{ builtin::methanol, builtin::methanol_vapour, { { 288.1, 356.83, 5.20409, 1581.341, -33.50 } }, 288.1, 337.8, 0.002 },
		{ builtin::isopropanol, builtin::isopropanol_vapour, { { 329.92, 362.41, 4.8610, 1357.427, -75.814 } }, 329.92, 355.5, 0.002 },
	};
	for (const Fuel &f : fuels) {
		double worst = 0.0;
		for (int i = 0; i <= 16; ++i) {
			const double t = f.low + (f.high - f.low) * i / 16.0;
			const Row &r = *std::find_if(f.rows.begin(), f.rows.end(), [t](const Row &x) { return t <= x.high + 1e-9; });
			worst = std::max(worst, std::fabs(vapour_pressure(f.liquid, f.vapour, t) / antoine(r.a, r.b, r.c, t) - 1.0));
		}
		MESSAGE(table().species(f.liquid).id << ": within " << 100.0 * worst << " % of its rows");
		CHECK(worst < f.within);
	}
	// what a cartridge stands at (NIST WebBook's fluid tables, saturated): butane 1.33 bar at 280 K, 2.43 at 298.15 K;
	// propane 5.82 and 9.52
	CHECK(vapour_pressure(builtin::butane, builtin::butane_vapour, 280.0) == doctest::Approx(1.3282e5).epsilon(0.02));
	CHECK(vapour_pressure(builtin::butane, builtin::butane_vapour, 298.15) == doctest::Approx(2.4329e5).epsilon(0.02));
	CHECK(vapour_pressure(builtin::propane, builtin::propane_vapour, 280.0) == doctest::Approx(5.8168e5).epsilon(0.02));
	CHECK(vapour_pressure(builtin::propane, builtin::propane_vapour, 298.15) == doctest::Approx(9.5207e5).epsilon(0.02));
}

TEST_CASE("measured: each fuel burns for its measured heat, its liquids weigh as measured (Stage 565)") {
	// NIST WebBook's heats of combustion at 298.15 K, to liquid water: propane's and butane's gas (Pittam and Pilcher
	// 1972), methanol's and propan-2-ol's liquid (Chao and Rossini 1965); less 44.0 kJ for each mole of water left as
	// steam. The vapours' rows are fitted to their vapour pressures (the liquids held), so the gases' heats are within
	// 0.2 %
	const double co2 = hf(builtin::carbon_dioxide), steam = hf(builtin::steam), water = 44.0;
	CHECK(-(3.0 * co2 + 4.0 * steam - hf(builtin::propane_vapour)) == doctest::Approx(2219.2 - 4.0 * water).epsilon(0.002));
	CHECK(-(4.0 * co2 + 5.0 * steam - hf(builtin::butane_vapour)) == doctest::Approx(2877.5 - 5.0 * water).epsilon(0.002));
	CHECK(-(co2 + 2.0 * steam - hf(builtin::methanol)) == doctest::Approx(725.7 - 2.0 * water).epsilon(0.001));
	CHECK(-(3.0 * co2 + 4.0 * steam - hf(builtin::isopropanol)) == doctest::Approx(2006.9 - 4.0 * water).epsilon(0.001));
	// each liquid's density at 25 C: NIST WebBook's fluid tables (saturated), propan-2-ol Alaoui, Montero and Bazile
	// 2012 at 0.1 MPa between 293.15 and 303.15 K
	struct Density {
		SpeciesId liquid;
		double kg_m3;
	};
	for (const Density &d : { Density{ builtin::propane, 492.36 }, Density{ builtin::butane, 572.83 }, Density{ builtin::methanol, 786.24 },
				 Density{ builtin::isopropanol, 780.8 } }) {
		const SpeciesDef &def = table().species(d.liquid);
		const double grams = static_cast<double>(table().molar_mass_ug(d.liquid)) * 1e-6;
		CHECK(grams * 1e-3 / molar_volume_at(table(), def, 298.15) == doctest::Approx(d.kg_m3).epsilon(0.001));
	}
}

TEST_CASE("measured: the fuels' vapours diffuse in air as Tang et al. 2015 evaluate them, propane's and butane's by NIST TN 2279's fits in nitrogen (Stage 565)") {
	// at 298 K, 1 atm: NIST TN 2279's "Air" rows, Tang et al.'s (their Torr cm2/s over 760)
	CHECK(gas_diffusion(table(), builtin::propane_vapour, 298.15) == doctest::Approx(0.114e-4).epsilon(0.005));
	CHECK(gas_diffusion(table(), builtin::butane_vapour, 298.15) == doctest::Approx(0.099e-4).epsilon(0.005));
	CHECK(gas_diffusion(table(), builtin::methanol_vapour, 298.15) == doctest::Approx(0.166e-4).epsilon(0.005));
	CHECK(gas_diffusion(table(), builtin::isopropanol_vapour, 298.15) == doctest::Approx(0.104e-4).epsilon(0.005));
	// propane's and butane's rise with T as their fits in nitrogen do (McGivern and Manion's, 300 to 723 K): ln D = A +
	// B / T + C ln T, the ratio at 600 K to 298.15 K
	const auto ratio = [](double b, double c) { return std::exp(b / 600.0 + c * std::log(600.0) - b / 298.15 - c * std::log(298.15)); };
	CHECK(gas_diffusion(table(), builtin::propane_vapour, 600.0) / gas_diffusion(table(), builtin::propane_vapour, 298.15) == doctest::Approx(ratio(-131.167, 1.442)).epsilon(1e-3));
	CHECK(gas_diffusion(table(), builtin::butane_vapour, 600.0) / gas_diffusion(table(), builtin::butane_vapour, 298.15) == doctest::Approx(ratio(-96.357, 1.526)).epsilon(1e-3));
	// propan-2-ol's T^1.75 against its measurements in air (Tang et al.'s appendix, Torr cm2/s): Gilliland 1934's 92 at
	// 332 K
	CHECK(gas_diffusion(table(), builtin::isopropanol_vapour, 332.0) == doctest::Approx(92.0 / 760.0 * 1e-4).epsilon(0.06));
}

TEST_CASE("measured: propane and methanol burn at Westbrook and Dryer's one-step rates (Stage 565)") {
	// their units: cm, mol, s; Ea 30.0 kcal/mol (as a CFD reference reprints them in kmol and m: A over 1000^0.75)
	const Kinetics &p = reaction(builtin::reaction::propane_combustion).kinetics();
	REQUIRE(p.law == Kinetics::Law::Gas);
	CHECK(p.prefactor == doctest::Approx(4.836e9 * std::pow(1000.0, 0.75)).epsilon(1e-3));
	CHECK(p.activation == doctest::Approx(30.0 * 4184.0).epsilon(1e-4));
	// methanol's equation is written for two moles (2 CH4O + 3 O2: whole coefficients), so its rate, of the equation,
	// is half theirs, of the fuel
	const Kinetics &m = reaction(builtin::reaction::methanol_combustion).kinetics();
	REQUIRE(m.law == Kinetics::Law::Gas);
	CHECK(2.0 * m.prefactor == doctest::Approx(1.8e10 * std::pow(1000.0, 0.75)).epsilon(1e-3));
	CHECK(m.activation == doctest::Approx(30.0 * 4184.0).epsilon(1e-4));
	// ethanol's, already the game's (Stage 108), from the same reprint: 8.44e9 kmol-m units, 1.5e12 in theirs
	CHECK(reaction(builtin::reaction::ethanol_combustion).kinetics().prefactor == doctest::Approx(8.44e9 * std::pow(1000.0, 0.75)).epsilon(1e-3));
}

TEST_CASE("fuels: a hot mixture of each fuel and air burns out in a step, keeping every element and the energy (Stage 565)") {
	struct Fuel {
		SpeciesId gas;
		double o2; // per mole burned
	};
	for (const Fuel &f : { Fuel{ builtin::propane_vapour, 5.0 }, Fuel{ builtin::butane_vapour, 6.5 }, Fuel{ builtin::methanol_vapour, 1.5 }, Fuel{ builtin::isopropanol_vapour, 4.5 } }) {
		const double fuel = 0.005, air = f.o2 * fuel / 0.21;
		World::Builder b(table());
		const CellId cell = b.add_cell("flame");
		b.set_amount(cell, f.gas, mol(fuel));
		b.set_amount(cell, builtin::oxygen, mol(0.21 * air));
		b.set_amount(cell, builtin::nitrogen, mol(0.79 * air));
		b.set_temperature(cell, 1500.0);
		std::string why;
		auto w = b.build(&why);
		REQUIRE_MESSAGE(w.has_value(), why);
		Simulation sim(std::move(*w), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
		sim.set_checking(true);
		const StepTrace trace = sim.step();
		CHECK(check_all(table(), trace, sim.equilibria()).empty());
		const double left = static_cast<double>(sim.world().snapshot_cell(cell).amount[static_cast<size_t>(f.gas.index)]) * MOL_PER_QUANTUM;
		MESSAGE(table().species(f.gas).id << ": " << left << " mol of " << fuel << " left after a step at 1500 K");
		CHECK(left < 1e-3 * fuel);
	}
}
