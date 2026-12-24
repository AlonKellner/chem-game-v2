// (Stage 780, GAME_SPEC §6) Each gas its own viscosity, a mixture's by Wilke's rule, and what a narrow opening
// passes of each: docs/DATA_SOURCES.md, "Gases' own viscosities (Stage 780)".
#include "chem/conduit.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace chem;

namespace {

SpeciesId gas(const char *id) {
	const SpeciesId s = builtin_species().find(id);
	REQUIRE(builtin_species().has(s));
	return s;
}

double molar_kg(SpeciesId s) {
	return static_cast<double>(builtin_species().molar_mass_ug(s)) * 1e-9;
}

std::vector<SpeciesAmount> mixture(std::initializer_list<std::pair<const char *, double>> moles) {
	std::vector<SpeciesAmount> out;
	for (const auto &[id, mol] : moles) {
		out.push_back(SpeciesAmount{ gas(id), Amount{ static_cast<int64_t>(mol / MOL_PER_QUANTUM) } });
	}
	return out;
}

} // namespace

TEST_CASE("measured: each gas's viscosity is the NIST WebBook's (Stage 780)") {
	// the WebBook's (Thermophysical Properties of Fluid Systems), uPa s at 300 K (a row) and between rows at 325 and
	// 475 K, along the isobars of data/species.json
	const struct {
		const char *id;
		double at300, at325, at475;
	} rows[] = {
		{ "hydrogen", 8.9385, 9.4474, 12.292 },
		{ "helium", 19.930, 21.053, 27.368 },
		{ "nitrogen", 17.890, 19.022, 25.135 },
		{ "oxygen", 20.652, 22.010, 29.367 },
		{ "carbon_dioxide", 15.003, 16.191, 22.884 },
		{ "methane", 11.136, 11.930, 16.247 },
		{ "ammonia", 10.181, 11.091, 16.786 },
		{ "steam", 9.7682, 10.603, 16.314 },
		{ "propane_vapour", 8.1772, 8.8398, 12.645 },
		{ "butane_vapour", 7.4533, 8.0594, 11.612 },
		{ "methanol_vapour", 9.7142, 10.531, 15.573 },
		{ "cyclohexane_vapour", 7.0574, 7.5587, 10.676 },
		{ "dodecane_vapour", 4.4122, 4.8157, 7.2525 },
	};
	for (const auto &row : rows) {
		CAPTURE(row.id);
		const SpeciesId s = gas(row.id);
		CHECK(species_gas_viscosity(builtin_species(), s, 300.0) == doctest::Approx(row.at300 * 1e-6).epsilon(0.01));
		CHECK(species_gas_viscosity(builtin_species(), s, 325.0) == doctest::Approx(row.at325 * 1e-6).epsilon(0.01));
		CHECK(species_gas_viscosity(builtin_species(), s, 475.0) == doctest::Approx(row.at475 * 1e-6).epsilon(0.01));
	}
	// beyond its rows, on along its end rows' power of T: steam's first row is 300 K, the WebBook's 273.16 K at 0.1 kPa
	// 8.9477 uPa s (the power read 1.1 % under it)
	CHECK(species_gas_viscosity(builtin_species(), gas("steam"), 273.16) == doctest::Approx(8.9477e-6).epsilon(0.02));
	// a gas with none read, air's; no gas, none
	CHECK(species_gas_viscosity(builtin_species(), gas("ethanol_vapour"), 300.0) == gas_viscosity(builtin_species(), 300.0));
	CHECK(species_gas_viscosity(builtin_species(), builtin_species().find("water"), 300.0) == 0.0);
}

TEST_CASE("measured: helium is NIST-JANAF's (Stage 780)") {
	const SpeciesDef &he = builtin_species().species(gas("helium"));
	CHECK(he.phase == Phase::Gas);
	CHECK(he.hf == 0.0);
	CHECK(he.cp == doctest::Approx(20.786).epsilon(1e-9));
	CHECK(he.s0 == doctest::Approx(126.153).epsilon(1e-9));
	CHECK(molar_kg(gas("helium")) == doctest::Approx(4.0026e-3).epsilon(1e-9));
}

TEST_CASE("measured: Wilke's rule is helium and argon's within 2 %, air's within 1 %; hydrogen and nitrogen's over (Stage 780)") {
	// Brokaw 1968 (NASA TN D-4496), Table I, each against the source's own pure gases (1e-7 Pa s): helium-argon at
	// 293.15 K (Iwasaki and Kestin 1963), its rise over both pure gases
	const double he_ar[][2] = { { 0.199, 226.94 }, { 0.371, 230.88 }, { 0.634, 231.58 }, { 0.807, 225.25 }, { 0.863, 220.28 }, { 0.942, 209.07 } };
	for (const auto &row : he_ar) {
		CAPTURE(row[0]);
		const double x[] = { row[0], 1.0 - row[0] }, mu[] = { 196.05, 222.56 }, mass[] = { 4.0026, 39.948 };
		CHECK(wilke_viscosity(x, mu, mass) == doctest::Approx(row[1]).epsilon(0.02));
	}
	// hydrogen-nitrogen at 292.15 K (Trautz and Baumann 1929): Wilke's rule overstates a mixture rich in hydrogen
	// (docs/DATA_SOURCES.md), up to 8 %; printed, held under 9 %
	const double h2_n2[][2] = { { 0.2021, 170.3 }, { 0.5053, 159.8 }, { 0.6672, 147.2 }, { 0.8077, 130.5 } };
	for (const auto &row : h2_n2) {
		CAPTURE(row[0]);
		const double x[] = { row[0], 1.0 - row[0] }, mu[] = { 87.4, 173.9 }, mass[] = { 2.016, 28.014 };
		const double w = wilke_viscosity(x, mu, mass);
		MESSAGE("hydrogen " << row[0] << ": Wilke's " << w << ", measured " << row[1] << " (" << 100.0 * (w / row[1] - 1.0) << " %)");
		CHECK(w > row[1]);
		CHECK(w < 1.09 * row[1]);
	}
	// one gas: its own; none: nought
	const double one[] = { 2.0 }, mu1[] = { 17.0 }, m1[] = { 28.0 };
	CHECK(wilke_viscosity(one, mu1, m1) == doctest::Approx(17.0).epsilon(1e-12));
	CHECK(wilke_viscosity({}, {}, {}) == 0.0);
	// the room's air as the table's gases (79 % N2, 21 % O2) at 300 K: Lemmon and Jacobsen's 18.54 uPa s
	CHECK(gas_viscosity_of(builtin_species(), mixture({ { "nitrogen", 0.79 }, { "oxygen", 0.21 } }), 300.0) == doctest::Approx(18.54e-6).epsilon(0.01));
	// a cell's gases alone: what else it holds is left out
	std::vector<SpeciesAmount> wet = mixture({ { "nitrogen", 1.0 } });
	wet.push_back(SpeciesAmount{ builtin_species().find("water"), Amount{ 1000000000000 } });
	CHECK(gas_viscosity_of(builtin_species(), wet, 300.0) == species_gas_viscosity(builtin_species(), gas("nitrogen"), 300.0));
}

TEST_CASE("conduit: an orifice passes hydrogen, air and carbon dioxide each at its own viscosity (Stage 780)") {
	// (GAME_SPEC §6, Flow between vessels) a 0.087 mm bore 0.10 mm long, Bunsen's effusion: the same drop drives each
	// gas; Graham's law would have the volume rates as sqrt(M_air / M); a gas's own viscosity sets its Reynolds number,
	// and so how far its rate falls short of the inviscid one. Printed (part 3 holds them to Buckingham and Edwards 1920)
	Conduit orifice;
	orifice.pieces[0] = Piece{ 0.087e-3, 0.10e-3 };
	orifice.count = 1;
	const double kelvin = 293.15, to = 101325.0;
	struct Gas {
		const char *name;
		std::vector<SpeciesAmount> amounts;
		double molar = 0.0, gamma = 0.0, mu = 0.0;
	};
	std::vector<Gas> gases = { { "hydrogen", mixture({ { "hydrogen", 1.0 } }) }, { "air", mixture({ { "nitrogen", 0.79 }, { "oxygen", 0.21 } }) },
		{ "carbon dioxide", mixture({ { "carbon_dioxide", 1.0 } }) } };
	for (Gas &g : gases) {
		double mol = 0.0, kg = 0.0, cp = 0.0;
		for (const SpeciesAmount &a : g.amounts) {
			const double n = static_cast<double>(a.amount.quanta) * MOL_PER_QUANTUM;
			mol += n;
			kg += n * molar_kg(a.species);
			cp += n * builtin_species().species(a.species).cp;
		}
		g.molar = kg / mol;
		cp /= mol;
		g.gamma = cp / (cp - GAS_CONSTANT);
		g.mu = gas_viscosity_of(builtin_species(), g.amounts, kelvin);
	}
	const Gas &air = gases[1];
	for (const double drop : { 1000.0, 10000.0, 50000.0 }) {
		const double from = to + drop;
		std::vector<double> q;
		for (const Gas &g : gases) {
			const double rho = g.molar * from / (GAS_CONSTANT * kelvin), m = gas_rate(orifice, from, to, kelvin, g.molar, g.gamma, g.mu);
			q.push_back(m / rho);
			const double reynolds = m * orifice.pieces[0].bore / (3.14159265358979323846 / 4.0 * orifice.pieces[0].bore * orifice.pieces[0].bore * g.mu);
			MESSAGE("" << drop / 1000.0 << " kPa, " << std::string(g.name) << ": mu " << g.mu * 1e6 << " uPa s, M " << g.molar * 1e3 << " g/mol, " << q.back() * 1e6 * 60.0 << " mL/min, Re "
								   << reynolds);
			CHECK(m > 0.0);
		}
		for (size_t i = 0; i < gases.size(); ++i) {
			MESSAGE("" << drop / 1000.0 << " kPa, " << std::string(gases[i].name) << " over air: " << q[i] / q[1] << ", Graham's sqrt(M_air / M) " << std::sqrt(air.molar / gases[i].molar));
		}
	}
}
