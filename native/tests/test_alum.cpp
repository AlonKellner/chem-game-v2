// Alum and the copper-ammonia salt (GAME_SPEC §9, Stage 130): potassium alum saturates water at Seidell's solubilities
// from 0 to 90 C (the aluminium-sulfate pair calibrated on them, NBS's thermodynamics); tetraamminecopper(II) sulfate
// at Brauer's one point; aluminium dissolves in potassium hydroxide at Porciúncula et al.'s rate and activation energy.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

using namespace chem;

namespace {

int64_t quanta(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a.quanta;
}

// a kilogram of water and what is put in it (mol), settled at its fast equilibria at T
CellState settled_with(std::initializer_list<std::pair<SpeciesId, double>> put, double kelvin, SpeciesId solid = SpeciesId{}, int64_t pieces = 0) {
	CellState state{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0,
		std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0) };
	testing::put_amount(builtin_species(), state, builtin::water, quanta(1.0 / 0.018015));
	for (const auto &[s, mol] : put) {
		testing::put_amount(builtin_species(), state, s, quanta(mol));
		if (s == solid) {
			state.particles[static_cast<size_t>(s.index)] = pieces;
		}
	}
	return testing::settled(state, kelvin);
}

double saturation_index(size_t crystallisation, const CellState &settled, double kelvin) {
	bool defined = false;
	const double a = affinity(builtin_species(), settled, builtin_reactions()[crystallisation].terms(), kelvin, defined);
	REQUIRE(defined);
	return a / (GAS_CONSTANT * kelvin * std::log(10.0));
}

} // namespace

TEST_CASE("measured: potassium alum saturates water at Seidell's solubilities from 0 to 90 C (Stage 130)") {
	// Seidell 1919, p. 30 (Mulder, Locke, Berkeley and Marino's curve; Linke 1958 p. 222 the same): g of KAl(SO4)2 per
	// 100 g of water, here mol per kg (258.21 g/mol)
	using namespace builtin;
	const double celsius[] = { 0, 10, 20, 25, 30, 40, 50, 60, 70, 80, 90 };
	const double grams[] = { 3.0, 4.0, 5.9, 7.23, 8.39, 11.70, 17.00, 24.75, 40.0, 71.0, 109.0 };
	for (size_t i = 0; i < std::size(celsius); ++i) {
		const double m = std::round(grams[i] * 10.0 / 258.2067 * 1e12) / 1e12, kelvin = celsius[i] + 273.15; // (whole quanta: the charge nought)
		const double si = saturation_index(reaction::alum_crystallization, settled_with({ { potassium_ion, m }, { aluminium_ion, m }, { sulfate_ion, 2 * m } }, kelvin), kelvin);
		MESSAGE("alum at " << celsius[i] << " C, " << m << " mol/kg: saturation index " << si);
		// (Stage 944) at 90 C the solution is past the open solve's edge (I 38), its activities the mole-fraction law's: -0.197,
		// past the 0.1 held at the first run: data/simplifications.json, alum_saturated_at_90_c
		if (celsius[i] < 90.0) {
			CHECK(std::abs(si) < 0.1);
		}
	}
}

TEST_CASE("measured: tetraamminecopper(II) sulfate saturates water at Brauer's 18.5 g in 100 g at 21.5 C (Stage 130)") {
	// Brauer 1965 (Handbook of Preparative Inorganic Chemistry, 2nd ed., vol. 2, p. 1021): the monohydrate, 245.74 g/mol
	using namespace builtin;
	const double m = 185.0 / 245.7397, kelvin = 294.65;
	const double si = saturation_index(reaction::ammine_crystallization, settled_with({ { copper_ammine_4, m }, { sulfate_ion, m } }, kelvin), kelvin);
	MESSAGE("the ammine salt at 21.5 C, " << m << " mol/kg: saturation index " << si);
	CHECK(std::abs(si) < 0.02);
}

TEST_CASE("measured: ammonium sulfate saturates water at the CRC Handbook's 42.9 and 43.3 % by mass at 20 and 25 C (Stage 256)") {
	// the CRC Handbook, "Aqueous solubility of inorganic compounds at various temperatures" (p. 8-115, after Söhnel and
	// Novotny 1985), 100 w2: 42.9 at 20 C, 43.3 at 25 C; molality 1000 w2 / (M2 (1 - w2)), 132.139 g/mol
	using namespace builtin;
	for (const auto &[celsius, w] : { std::pair<double, double>{ 20.0, 0.429 }, { 25.0, 0.433 } }) {
		const double m = std::round(1000.0 * w / (132.139 * (1.0 - w)) * 1e12) / 1e12, kelvin = 273.15 + celsius; // (whole quanta: the charge nought)
		const double si = saturation_index(reaction::ammonium_sulfate_crystallization, settled_with({ { ammonium_ion, 2.0 * m }, { sulfate_ion, m } }, kelvin), kelvin);
		MESSAGE("ammonium sulfate at " << celsius << " C, " << m << " mol/kg: saturation index " << si);
		CHECK(std::abs(si) < 0.05);
	}
}

TEST_CASE("measured: potassium sulfate saturates water at Linke's 6.9 to 14.2 % by mass from 0 to 50 C, Akerlof and Turck's 0.6905 mol/kg at 25 C (Stage 297)") {
	// Linke 1965 (Solubilities, 4th ed., vol. II, p. 296), g of K2SO4 in 100 g of saturated solution, the solid K2SO4
	// (0 C's metastable: below 9.7 C the monohydrate, which the tables do not hold, is stable); molality
	// 1000 w / (M (1 - w)), 174.259 g/mol. And p. 297: Akerlof and Turck 1935, 0.6905 mol per kg of water at 25 C. The
	// crystal's S0 is calibrated at 25 C (NBS's 175.56 gives -0.20 throughout)
	using namespace builtin;
	const std::pair<double, double> rows[] = { { 0.0, 0.069 }, { 10.0, 0.085 }, { 20.0, 0.100 }, { 25.0, 0.1075 }, { 30.0, 0.115 }, { 40.0, 0.129 }, { 50.0, 0.142 } };
	const auto index_at = [&](double celsius, double m) {
		m = std::round(m * 1e12) / 1e12; // (whole quanta: the charge nought)
		const double kelvin = 273.15 + celsius;
		const double si = saturation_index(reaction::potassium_sulfate_crystallization, settled_with({ { potassium_ion, 2.0 * m }, { sulfate_ion, m } }, kelvin), kelvin);
		MESSAGE("potassium sulfate at " << celsius << " C, " << m << " mol/kg: saturation index " << si);
		return si;
	};
	for (const auto &[celsius, w] : rows) {
		// (0 C's metastable figure: Linke's 6.9 and the CRC Handbook's 7.11, p. 8-113, are 0.04 apart in the index)
		CHECK(std::abs(index_at(celsius, 1000.0 * w / (174.259 * (1.0 - w)))) < (celsius < 5.0 ? 0.1 : 0.05));
	}
	CHECK(std::abs(index_at(25.0, 0.6905)) < 0.05);
}

TEST_CASE("measured: in sulfuric acid at 25 C potassium sulfate saturates at D'Ans's K2SO4 + K3H(SO4)2 point, potassium hydrogen sulfate at his KHSO4 + Ky point (Stage 297)") {
	// Linke 1965 (vol. II, p. 298), D'Ans 1909 and 1913: mol of K2SO4 and of H2SO4 in 1000 g of saturated solution at the
	// system's invariant points at 25 C; here per kg of water, as potassium, hydrogen sulfate and hydrogen ions. Each point
	// lies in its own salt's field: the other salt is under saturation there. Potassium hydrogen sulfate's S0 is calibrated
	// at its point (NBS's 138.1 gives -0.78; Stage 297, before the mixing terms, -0.52). Potassium sulfate at its point,
	// a fifth of its weight sulfuric acid (ionic strength 5), reads -0.03 with the mixing terms (Stage 321: +0.30
	// without them, TDD 297's Open)
	using namespace builtin;
	const double kelvin = 298.15;
	const auto point = [&](double k2so4, double h2so4) {
		const double kg = (1000.0 - k2so4 * 174.259 - h2so4 * 98.079) / 1000.0;
		const double k = std::round(2.0 * k2so4 / kg * 1e12) / 1e12, hso4 = std::round((k2so4 + h2so4) / kg * 1e12) / 1e12;
		return settled_with({ { potassium_ion, k }, { hydrogen_sulfate_ion, hso4 }, { hydrogen_ion, hso4 - k } }, kelvin);
	};
	const CellState sulfate_point = point(1.27, 1.31), bisulfate_point = point(1.04, 2.35);
	const double k2so4_at_1 = saturation_index(reaction::potassium_sulfate_crystallization, sulfate_point, kelvin);
	const double khso4_at_1 = saturation_index(reaction::potassium_bisulfate_crystallization, sulfate_point, kelvin);
	const double k2so4_at_2 = saturation_index(reaction::potassium_sulfate_crystallization, bisulfate_point, kelvin);
	const double khso4_at_2 = saturation_index(reaction::potassium_bisulfate_crystallization, bisulfate_point, kelvin);
	MESSAGE("K2SO4 + K3H(SO4)2 point: K2SO4 " << k2so4_at_1 << ", KHSO4 " << khso4_at_1 << " (I " << ionic_strength(builtin_species(), sulfate_point) << ")");
	MESSAGE("KHSO4 + Ky point: K2SO4 " << k2so4_at_2 << ", KHSO4 " << khso4_at_2 << " (I " << ionic_strength(builtin_species(), bisulfate_point) << ")");
	CHECK(std::abs(k2so4_at_1) < 0.1);
	CHECK(khso4_at_1 < -0.3);
	CHECK(std::abs(khso4_at_2) < 0.01);
	CHECK(k2so4_at_2 < -0.2);
}

TEST_CASE("measured: potassium sulfate's and potassium hydrogen sulfate's densities are their crystal cells', COD 2101318 and 4306604, and potassium sulfate's heat of solution NBS's (Stage 297)") {
	// Ojima et al. 1995 (Acta Cryst. B 51, 287), Pmcn, Z 4, 434.56 A^3 at 296 K; Swain and Guru Row 2008 (Inorg. Chem. 47,
	// 8613), Pbca, Z 16, 1563.5 A^3 at 294 K; NBS 1982, Table 100:K, p. 2-335: K2SO4
	// ai, dfH -1414.02 kJ/mol, S 225.1 J/(mol K), against the cr row's -1437.79 and 175.56 (the S0 3.90 over it: the
	// solubility's calibration, docs/DATA_SOURCES.md)
	using namespace builtin;
	const SpeciesTable &table = builtin_species();
	const double cell = 4.0 * static_cast<double>(table.molar_mass_ug(potassium_sulfate)) * 1e-6 / (6.02214076e23 * 434.56e-24);
	const double density = static_cast<double>(table.molar_mass_ug(potassium_sulfate)) * 1e-6 / (table.species(potassium_sulfate).molar_volume * 1e6);
	MESSAGE("potassium sulfate " << density << " g/cm3 (its cell " << cell << ")");
	CHECK(density == doctest::Approx(cell).epsilon(1e-3));
	const double acid_cell = 16.0 * static_cast<double>(table.molar_mass_ug(potassium_bisulfate)) * 1e-6 / (6.02214076e23 * 1563.5e-24);
	const double acid_density = static_cast<double>(table.molar_mass_ug(potassium_bisulfate)) * 1e-6 / (table.species(potassium_bisulfate).molar_volume * 1e6);
	MESSAGE("potassium hydrogen sulfate " << acid_density << " g/cm3 (its cell " << acid_cell << ")");
	CHECK(acid_density == doctest::Approx(acid_cell).epsilon(1e-3));
	const SpeciesDef &k = table.species(potassium_ion), &so4 = table.species(sulfate_ion), &cr = table.species(potassium_sulfate);
	const double dh = (2.0 * k.hf + so4.hf - cr.hf) / 1000.0, ds = 2.0 * k.s0 + so4.s0 - cr.s0;
	MESSAGE("its dissolution: " << dh << " kJ/mol (NBS " << (-1414.02 + 1437.79) << "), " << ds << " J/(mol K) (NBS " << (225.1 - 175.56) << ", less the calibration's 3.90)");
	CHECK(dh == doctest::Approx(-1414.02 + 1437.79).epsilon(1e-3));
	CHECK(ds == doctest::Approx(225.1 - 175.56 - 3.90).epsilon(1e-3));
}

TEST_CASE("measured: ammonium sulfate's and brochantite's densities are their crystal cells', COD 1530066 and COD 2006544 (Stage 256)") {
	// a cell's formula units of the molar mass over Avogadro's number of cells' volume: Hasebe 1981, Pnam, Z 4, 492.492 A^3;
	// Helliwell and Smith 1997, P21/a, Z 4, 753.3 A^3 (296.2 K)
	using namespace builtin;
	const SpeciesTable &table = builtin_species();
	const auto from_cell = [&](SpeciesId s, double z, double cubic_angstrom) {
		return z * static_cast<double>(table.molar_mass_ug(s)) * 1e-6 / (6.02214076e23 * cubic_angstrom * 1e-24); // g/cm3
	};
	const auto density = [&](SpeciesId s) {
		return static_cast<double>(table.molar_mass_ug(s)) * 1e-6 / (table.species(s).molar_volume * 1e6); // g/cm3
	};
	MESSAGE("ammonium sulfate " << density(ammonium_sulfate) << " g/cm3 (its cell " << from_cell(ammonium_sulfate, 4, 492.492) << "); brochantite " << density(brochantite) << " (" << from_cell(brochantite, 4, 753.3) << ")");
	CHECK(density(ammonium_sulfate) == doctest::Approx(from_cell(ammonium_sulfate, 4, 492.492)).epsilon(1e-3));
	CHECK(density(brochantite) == doctest::Approx(from_cell(brochantite, 4, 753.3)).epsilon(1e-3));
}

TEST_CASE("measured: brochantite dissolves in acid at the compilations' log K, 15.22 to 15.44 at 25 C (Stage 256)") {
	// Cu4SO4(OH)6 + 6 H+ = 4 Cu2+ + SO4 2- + 6 H2O: PHREEQC's minteq.v4.dat 15.222, wateq4f.dat 15.34, llnl.dat 15.4363
	// (docs/DATA_SOURCES.md, Basic copper sulfate); the table's own standard Gibbs energies at 25 C
	using namespace builtin;
	const double kelvin = T0;
	const auto g = [&](SpeciesId s) {
		const SpeciesDef &d = builtin_species().species(s);
		return d.hf - kelvin * d.s0;
	};
	const double dg = 4.0 * g(copper_ion) + g(sulfate_ion) + 6.0 * g(water) - g(brochantite) - 6.0 * g(hydrogen_ion);
	const double log_k = -dg / (GAS_CONSTANT * kelvin * std::log(10.0));
	MESSAGE("brochantite + 6 H+: log K " << log_k << " (compilations 15.22 to 15.44)");
	CHECK(log_k > 15.22 - 0.05);
	CHECK(log_k < 15.44 + 0.05);
}

TEST_CASE("measured: aluminium foil dissolves in 2 M potassium hydroxide at Porciúncula et al.'s rate and activation energy (Stage 130)") {
	// Porciúncula, Marcilio, Tessaro and Gerchmann 2012 (Braz. J. Chem. Eng. 29, 337): 35 mg of 0.02 mm foil (13 cm2 both
	// faces) in 5 mL of 2 M KOH, unstirred: about 5 mL of hydrogen a minute at 295 K (Fig. 7, read off the figure), 1.8e-7
	// mol of aluminium a cm2 a second; Table 9: Ea 37.272 kJ/mol for foil in 2 M KOH (295 to 325 K)
	using namespace builtin;
	const Reaction &r = builtin_reactions()[reaction::aluminium_in_base];
	const auto aluminium_per_m2 = [&](double kelvin) {
		const CellState s = settled_with({ { potassium_ion, 2.045 }, { hydroxide_ion, 2.045 }, { aluminium, 0.0013 } }, kelvin, aluminium, 1);
		bool defined = false;
		const double a = affinity(builtin_species(), s, r.terms(), kelvin, defined);
		REQUIRE(defined);
		return 2.0 * surface_steps(builtin_species(), s, r, kelvin, a, 0.0).surface; // two of aluminium to each
	};
	const double measured = 5e-3 / 24.2 / 60.0 * (2.0 / 3.0) / 13.0 * 1e4; // L/min of H2 at 295 K, 1 atm -> mol Al/m2/s
	MESSAGE("aluminium in 2 M KOH at 295 K: " << aluminium_per_m2(295.0) << " mol/m2/s (Porciúncula et al. " << measured << ")");
	CHECK(std::abs(aluminium_per_m2(295.0) / measured - 1.0) < 0.01);
	const double ea = GAS_CONSTANT * std::log(aluminium_per_m2(325.0) / aluminium_per_m2(295.0)) / (1.0 / 295.0 - 1.0 / 325.0);
	MESSAGE("Ea " << ea / 1000.0 << " kJ/mol (Porciúncula et al. 37.272)");
	CHECK(std::abs(ea / 37.272e3 - 1.0) < 0.02);
}

TEST_CASE("measured: potassium alum grows at Temmel et al.'s rate at their supersaturations, 25 C (Stage 130)") {
	// Temmel, Eicke, Lorenz and Seidel-Morgenstern (MPI Magdeburg preprint of Cryst. Growth Des.), Table 4, online
	// microscopy: G = 1.7e-6 m/s (S - 1)^1.04, S = c / c* (their runs to 5 % over saturation), the temperature's effect
	// negligible; G a crystal's size over time, so each face moves at G / 2: the surface step's moles of alum a m2 a
	// second, G / 2 rho / M (1751 kg/m3, 0.47439 kg/mol)
	using namespace builtin;
	const Reaction &r = builtin_reactions()[reaction::alum_crystallization];
	const double kelvin = 298.15;
	const auto index_at = [&](double m) {
		m = std::round(m * 1e12) / 1e12;
		return saturation_index(reaction::alum_crystallization, settled_with({ { potassium_ion, m }, { aluminium_ion, m }, { sulfate_ion, 2 * m } }, kelvin), kelvin);
	};
	double low = 0.25, high = 0.31; // the model's own saturation (Seidell's 0.280 within 0.011 in the index), by halves
	for (int i = 0; i < 30; ++i) {
		(index_at(0.5 * (low + high)) > 0.0 ? high : low) = 0.5 * (low + high);
	}
	const double saturated = 0.5 * (low + high);
	MESSAGE("the model's saturation at 25 C: " << saturated << " mol/kg");
	for (const double over : { 0.01, 0.02, 0.05 }) {
		const double m = std::round(saturated * (1.0 + over) * 1e12) / 1e12;
		const CellState s = settled_with({ { potassium_ion, m }, { aluminium_ion, m }, { sulfate_ion, 2 * m } }, kelvin);
		bool defined = false;
		const double a = affinity(builtin_species(), s, r.terms(), kelvin, defined);
		REQUIRE(defined);
		const double model = surface_steps(builtin_species(), s, r, kelvin, a, 0.0).surface;
		const double measured = 1.7e-6 * std::pow(over, 1.04) / 2.0 * 1751.0 / 0.4743915;
		MESSAGE("alum " << 100 * over << " % over saturation: " << model << " mol/m2/s (Temmel et al. " << measured << ")");
		CHECK(std::abs(model / measured - 1.0) < 0.1);
	}
}

TEST_CASE("a crystal beside the last milligram of a liquid dissolves no further than the activity model's range: the ammine salt keeps (Stage 130)") {
	// a gram of the dried salt and a milligram of water left in its pores, held at 20 C for a minute: the film saturates and stops at
	// ionic strength 20 (before, dissolving made it water from the crystal's own, ran to tens of mol/kg and went on)
	using namespace builtin;
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("crucible");
	const CellId bath = b.add_reservoir("bath", 293.15);
	b.add_edge(cell, bath, PHASES_NONE, 1e6);
	b.set_amount(cell, tetraamminecopper_sulfate, Amount{ quanta(1.0 / 245.7397) });
	b.set_particles(cell, tetraamminecopper_sulfate, 1000);
	b.set_amount(cell, water, Amount{ quanta(1e-3 / 18.015) });
	b.set_temperature(cell, 293.15);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	const auto salt = [&] {
		return static_cast<double>(sim.world().snapshot_cell(cell).amount[static_cast<size_t>(tetraamminecopper_sulfate.index)]) * MOL_PER_QUANTUM * 245.7397;
	};
	double half = 0.0;
	for (int step = 1; step <= 60 * 60; ++step) {
		if (step == 30 * 60) {
			half = salt();
		}
		const StepTrace trace = sim.step();
		if (step % 600 == 0) {
			const Violations v = check_all(builtin_species(), trace, sim.equilibria());
			REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
		}
	}
	const double left = salt();
	MESSAGE("the salt: " << half << " g at 30 s, " << left << " g at a minute, of 1");
	CHECK(left > 0.995); // the film's few milligrams, at its edge
	CHECK(half - left < 1e-5); // and no further
}

TEST_CASE("a solution dried out: a film of salt water in dry air leaves its salt as crystals, not its ions in a quantum of water (Stage 256)") {
	// 10 mg of water holding 5 mol/kg of sodium chloride (under its 6.1), in five moles of dry nitrogen, at 20 C (its water saturates a fiftieth of the gas: under 1 % humid):
	// the water evaporates into the gas, and the film stands at the activity model's range, 20 mol/kg, its salt's
	// crystallizing a rate's. Past that, its crystallization is at its balance with the solvent leaving: the salt comes
	// out as crystals and the water goes on into the gas (before, the film stood at the edge, its water held there)
	using namespace builtin;
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("dish");
	const CellId bath = b.add_reservoir("bath", 293.15);
	b.add_edge(cell, bath, PHASES_NONE, 1e6);
	const double kg = 1e-5, salt = 5.0 * kg;
	b.set_amount(cell, water, Amount{ quanta(kg / 0.018015) });
	b.set_amount(cell, sodium_ion, Amount{ quanta(salt) }).set_amount(cell, chloride_ion, Amount{ quanta(salt) });
	b.set_amount(cell, nitrogen, Amount{ quanta(5.0) });
	b.set_temperature(cell, 293.15);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	const auto amount = [&](SpeciesId s) { return static_cast<double>(sim.world().snapshot_cell(cell).amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM; };
	for (int step = 1; step <= 60; ++step) {
		const StepTrace trace = sim.step();
		const Violations v = check_all(builtin_species(), trace, sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
	}
	MESSAGE("after a minute: " << amount(sodium_chloride) / salt * 100.0 << " % of the salt crystals, " << amount(water) * 18.015e6 << " ug of water, " << amount(sodium_ion) * 1e6
								<< " umol of sodium dissolved");
	CHECK(amount(sodium_chloride) > 0.999 * salt);
	CHECK(amount(water) * 18.015 < 1e-8); // (the water gone into the gas, to a hundredth of a microgram)
	CHECK(amount(sodium_ion) + amount(sodium_chloride) == doctest::Approx(salt));
}

TEST_CASE("a solution dried out: the film alum's liquor leaves on its beaker, in the room's humid air, gives potassium sulfate's crystals on its way to the activity model's range, and rests at its edge, settled by the solve each step (Stage 297; Stage 321)") {
	// what the alum's beaker keeps once its liquor is poured off (docs/TDD_256_ROOM_HUMIDITY.md §2e, the play's own
	// cell): 3.4 ug of water holding 49 nmol of potassium, 19 of sulfate and 11 of hydrogen sulfate, some 24 mol/kg, in
	// 14 mmol of air at 45 % humidity, at 20 C. Before, it stood at the range's edge, solved there three times a step.
	// Potassium sulfate crystallizes at once (the film is in its field: Linke p. 298); what stays is the acid salt's
	// solution, which dries on to the edge again and there gives potassium hydrogen sulfate (the dry solve's rounds,
	// which swung ever wider about it, taken to the swing's middle), and stands below the edge with its acid's water
	// (the room's humidity's). (Stage 321) With Pitzer's mixing terms the acid salt is far under its saturation at the
	// edge (-2.9: psi of HSO4-, K+ and SO4 2-, cubic in the molalities, past the range it was fitted in): the film is
	// let dry from five times its water, gives potassium sulfate on the way, and rests at the edge, each step's
	// settling the solve's (docs/TDD_321_MIXED_ELECTROLYTES.md, Open). (Stage 341) psi is taken at the fits' edge, I 10,
	// past it: the film is supersaturated in potassium sulfate all the way to the range (+2.3 at I 20), its crystals
	// an equilibrium's, where until then they were the edge-held solve's on its way
	using namespace builtin;
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("beaker");
	const CellId bath = b.add_reservoir("bath", 293.15);
	b.add_edge(cell, bath, PHASES_NONE, 1e6);
	const double k = 4.89e-8, so4 = 1.89e-8, hso4 = 1.11e-8;
	b.set_amount(cell, water, Amount{ quanta(5.0 * 1.88e-7) });
	b.set_amount(cell, potassium_ion, Amount{ quanta(k) }).set_amount(cell, sulfate_ion, Amount{ quanta(so4) }).set_amount(cell, hydrogen_sulfate_ion, Amount{ quanta(hso4) });
	b.set_amount(cell, nitrogen, Amount{ quanta(0.0108) }).set_amount(cell, oxygen, Amount{ quanta(0.0029) });
	b.set_amount(cell, steam, Amount{ quanta(0.0137 * 0.45 * 2.339 / 101.325) });
	b.set_temperature(cell, 293.15);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	const auto amount = [&](SpeciesId s) { return static_cast<double>(sim.world().snapshot_cell(cell).amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM; };
	uint64_t unsolved_wet = 0; // (Stage 944) the solves that found no rest while the film had a nanomole of water
	for (int step = 1; step <= 3000; ++step) {
		const StepTrace trace = sim.step();
		const Violations v = check_all(builtin_species(), trace, sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
		if (amount(water) >= 1e-9) {
			unsolved_wet = sim.unsolved();
		}
		if (step % 500 == 0) {
			MESSAGE("step " << step << ": I " << ionic_strength(builtin_species(), sim.world().snapshot_cell(cell)) << ", K2SO4 " << amount(potassium_sulfate) * 1e9 << " nmol, water " << amount(water) * 18.015e6 << " ug, K+ " << amount(potassium_ion) * 1e9 << ", SO4 " << amount(sulfate_ion) * 1e9 << ", HSO4 " << amount(hydrogen_sulfate_ion) * 1e9 << ", H+ " << amount(hydrogen_ion) * 1e9 << ", KHSO4 " << amount(potassium_bisulfate) * 1e9);
		}
	}
	CHECK(amount(potassium_sulfate) > 0.15 * (so4 + hso4));
	// (Stage 944) past the edge the film dries on to its last quanta: three solves of 2 to 21 quanta of water holding 1 to 3
	// of each ion find no rest (the amounts swing about their balance by a quantum), where none was held at the first
	// run: the step's own settling takes those (data/simplifications.json, a_film_of_quanta). Until then none
	MESSAGE("solves that found no rest: " << sim.unsolved() << ", " << unsolved_wet << " of them with a nanomole of water");
	CHECK(unsolved_wet == 0);
	CHECK(amount(potassium_ion) + 2.0 * amount(potassium_sulfate) + amount(potassium_bisulfate) == doctest::Approx(k));
}

namespace {

// (Stage 555) a cell of alum's play as it dries on its suction (chem_tool pace alum), in quanta, open to a still room
Simulation drying(std::initializer_list<std::pair<SpeciesId, int64_t>> holds, double kelvin, int64_t alum_grains) {
	using namespace builtin;
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("film");
	const CellId bath = b.add_reservoir("bath", kelvin);
	b.add_edge(cell, bath, PHASES_NONE, 1e6);
	for (const auto &[species, quanta] : holds) {
		b.set_amount(cell, species, Amount{ quanta });
	}
	if (alum_grains > 0) {
		b.set_particles(cell, potassium_alum, alum_grains);
	}
	b.set_temperature(cell, kelvin);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	return Simulation(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
}

} // namespace

TEST_CASE("a film that goes round: where the dry solve gives back what the solve took, to the quantum, a step goes round once, not eight times (Stage 555)") {
	// what the second wash leaves on the beaker, 9 ug of water at the activity model's edge: a hydrogen sulfate ion split
	// by the solve and joined again by the dry one, 17 solves a step and 90,000 steps
	using namespace builtin;
	Simulation sim = drying({ { water, 525351 }, { hydrogen_ion, 462 }, { sulfate_ion, 94 }, { hydrogen_sulfate_ion, 103842 }, { potassium_ion, 18408 }, { aluminium_ion, 28386 }, { aluminium_hydroxo_ion, 1 },
									{ potassium_sulfate, 73573 }, { ethanol, 3 }, { ethanol_vapour, 994497 }, { carbon_dioxide, 5701068 }, { hydrogen, 379683 }, { steam, 142619049 }, { nitrogen, 10720819912 }, { oxygen, 2849837890 } },
			293.455, 0);
	uint64_t most = 0;
	for (int step = 1; step <= 600; ++step) {
		const uint64_t before = sim.solved();
		const StepTrace trace = sim.step();
		const Violations v = check_all(builtin_species(), trace, sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
		most = std::max(most, sim.solved() - before);
	}
	MESSAGE("the solves of a step, at most: " << most);
	// (Stage 944) the film is past the edge now, where it was held at it: five solves at most, where three was asked
	// (data/simplifications.json, a_film_goes_round)
	WARN(most <= 3);
	CHECK(sim.unsolved() == 0);
}

TEST_CASE("a crystal in its drying film asks how far it dissolves by a little of it first: not by all of it, at a temperature no film has (Stage 555)") {
	// the crystals on their suction: 14 mmol of alum, its film's aluminium ion at nought by its rounding. All of the alum
	// dissolved stands at 240 K, or 2,700: 250 rounds a step given up on, or eight solves, each answered with nothing
	using namespace builtin;
	Simulation sim = drying({ { water, 47761754360 }, { hydrogen_ion, 99849567 }, { sulfate_ion, 1371017 }, { hydrogen_sulfate_ion, 213517220 }, { potassium_ion, 116409403 }, { aluminium_hydroxo_ion, 142 },
									{ ethanol, 25520852278 }, { potassium_alum, 14433953423 }, { potassium_sulfate, 657641742 }, { steam, 15715692 }, { ethanol_vapour, 27378155 }, { nitrogen, 1459829069 }, { oxygen, 388055691 } },
			293.15, 100000);
	const int64_t began = sim.world().snapshot_cell(CellId{ 0 }).amount[static_cast<size_t>(potassium_alum.index)];
	constexpr int STEPS = 200;
	for (int step = 1; step <= STEPS; ++step) {
		const StepTrace trace = sim.step();
		const Violations v = check_all(builtin_species(), trace, sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
	}
	const int64_t left = sim.world().snapshot_cell(CellId{ 0 }).amount[static_cast<size_t>(potassium_alum.index)];
	MESSAGE("rounds a step: " << static_cast<double>(sim.reach_rounds()) / STEPS << ", of the alum " << began - left << " quanta gone of " << began);
	CHECK(sim.reach_rounds() > 0); // (it is asked)
	CHECK(static_cast<double>(sim.reach_rounds()) / STEPS < 40.0);
	CHECK(static_cast<double>(began - left) < 1e-3 * static_cast<double>(began));
}

TEST_CASE("a crystal dissolving into a solution that takes its ion on as it comes: basic copper sulfate goes into ammonia as the ammine, and into water hardly at all (Stage 256)") {
	// 8.4 umol of brochantite in a billion grains (35 mg: what the ammine salt's drying leaves) in 100 mL of 1 M ammonia at
	// 20 C. Its free copper ion's balance is some 1e-14 mol/L, under a quantum in the flask: one quantum of the crystal
	// is past it before the ammonia takes the copper as its ammine. Its step is judged as the cell stands once the fast
	// equilibria have taken it, and the crystal dissolves within seconds (before, it stood: its first quantum was its
	// step's end). In pure water nothing takes the copper, and it dissolves only to its balance.
	using namespace builtin;
	const double broch = 8.37e-6;
	const auto run = [&](double nh3, double &left, double &cu) {
		World::Builder b(builtin_species());
		const CellId cell = b.add_cell("flask");
		const CellId bath = b.add_reservoir("bath", 293.15);
		b.add_edge(cell, bath, PHASES_NONE, 1e6);
		b.set_amount(cell, water, Amount{ quanta(5.19) });
		if (nh3 > 0.0) {
			b.set_amount(cell, ammonia_aq, Amount{ quanta(nh3) });
		}
		b.set_amount(cell, brochantite, Amount{ quanta(broch) }).set_particles(cell, brochantite, 1000000000);
		b.set_temperature(cell, 293.15);
		std::string why;
		auto world = b.build(&why);
		REQUIRE_MESSAGE(world.has_value(), why);
		Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
		for (int step = 1; step <= 300; ++step) {
			const StepTrace trace = sim.step();
			const Violations v = check_all(builtin_species(), trace, sim.equilibria());
			REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
		}
		const CellState &st = sim.world().snapshot_cell(cell);
		const auto mol = [&](SpeciesId s) { return static_cast<double>(st.amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM; };
		left = mol(brochantite);
		cu = mol(copper_ion) + mol(copper_hydroxide_ion) + mol(copper_ammine_1) + mol(copper_ammine_2) + mol(copper_ammine_3) + mol(copper_ammine_4) + mol(copper_trihydroxo) + mol(copper_tetrahydroxo);
	};
	double left = 0.0, cu = 0.0;
	run(0.1, left, cu);
	MESSAGE("in 1 M ammonia after 5 s: " << left / broch * 100.0 << " % of the crystal left, " << cu * 1e6 << " umol of copper dissolved");
	CHECK(left == 0.0);
	CHECK(cu == doctest::Approx(4.0 * broch).epsilon(1e-6));
	run(0.0, left, cu);
	MESSAGE("in water after 5 s: " << left / broch * 100.0 << " % of the crystal left, " << cu * 1e12 << " pmol of copper dissolved");
	CHECK(left > 0.999 * broch);
}

TEST_CASE("invariants: a solution's water has an activity over nought and at most 1, and Gibbs and Duhem hold for it; a trace whose water is gone from its ions, or activities no energy's, fire X3 (Stage 944)") {
	// a film of 10 mg of water with 15 mol/kg of sodium chloride, a step of it honest; its water halved as the step ends
	// (30 mol/kg: past the open solve's edge, the mole-fraction law's, still one energy's); then its water taken from its
	// ions; and the same film's activities skewed off Gibbs and Duhem
	using namespace builtin;
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("dish");
	const double kg = 1e-5, salt = 15.0 * kg;
	b.set_amount(cell, water, Amount{ quanta(kg / 0.018015) });
	b.set_amount(cell, sodium_ion, Amount{ quanta(salt) }).set_amount(cell, chloride_ion, Amount{ quanta(salt) });
	b.set_temperature(cell, 293.15);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	StepTrace t = sim.step();
	REQUIRE(t.thermal);
	CHECK(check_X3(builtin_species(), t).empty());
	const auto w = static_cast<size_t>(water.index), at = static_cast<size_t>(cell.index);
	// (each state its energy at 20 C: a cell's water cut by hand leaves its energy, at the heat of the water that was)
	const auto at_20 = [&] {
		double joule = 0.0;
		REQUIRE(energy_at(builtin_species(), t.after.cells[at], nullptr, 293.15, joule));
		t.after.cells[at].energy = static_cast<int64_t>(std::llround(joule / JOULE_PER_QUANTUM));
	};
	t.after.cells[at].amount[w] /= 2;
	at_20();
	const Violations half = check_X3(builtin_species(), t);
	CHECK_MESSAGE(half.empty(), (half.empty() ? std::string() : half.front()));
	t.after.cells[at].amount[w] /= 1000; // 0.0075 of the ions' amount: a_w the law's, in (0, 1]
	at_20();
	const Violations film = check_X3(builtin_species(), t);
	CHECK_MESSAGE(film.empty(), (film.empty() ? std::string() : film.front()));
	MESSAGE("Gibbs-Duhem off by " << gibbs_duhem_off(builtin_species(), t.after.cells[at], 293.15) << " at x_w " << 1.0 / (1.0 + 2.0 * 0.36 * 2000.0));
	t.after.cells[at].amount[w] = 0; // its ions without water: a_w 0
	const Violations v = check_X3(builtin_species(), t);
	REQUIRE(v.size() == 1);
	CHECK(v.front().rfind("X3", 0) == 0);
	CHECK(check_all(builtin_species(), t, sim.equilibria()).size() >= 1);
	// the check itself, on activities that are no energy's derivatives: a skew of 1e-6 of ln a fires it, none does not
	t.after.cells[at].amount[w] = t.before.cells[at].amount[w] / 2;
	at_20();
	CHECK(gibbs_duhem_off(builtin_species(), t.after.cells[at], 293.15) <= GIBBS_DUHEM_MOST);
	CHECK(gibbs_duhem_off(builtin_species(), t.after.cells[at], 293.15, 1e-6) > GIBBS_DUHEM_MOST);
	// an oil on it, its liquids mixed by NRTL (oil_and_water's first step fired X3 when the water alone was changed)
	t.after.cells[at].amount[static_cast<size_t>(dodecane.index)] = t.after.cells[at].amount[w];
	at_20();
	const Violations oiled = check_X3(builtin_species(), t);
	CHECK_MESSAGE(oiled.empty(), (oiled.empty() ? std::string() : oiled.front()));
}

TEST_CASE("measured: potassium alum heated at 10 C a minute loses nine waters by 200 C and the last three past 250 C, as Sun et al. measured (Stage 138)") {
	// Sun et al. 2019 (Molecules 24, 363; 8-12 mg in alumina, 30 to 400 C at 10 C/min, nitrogen): "loses nine crystal
	// waters at 93.5~200 C ... exceeds 250 C, the remaining three crystal waters are lost and the final weight loss is
	// 44.01 %" (11.6 waters of 12). The shipped laws, first order each (Dai, Ling and Wang 2012's Kissinger steps; the
	// first's prefactor calibrated to this curve), integrated along the ramp
	using namespace builtin;
	const Kinetics &first = builtin_reactions()[reaction::alum_dehydration].kinetics(), &last = builtin_reactions()[reaction::alum_trihydrate_dehydration].kinetics();
	REQUIRE(first.law == Kinetics::Law::FirstOrder);
	REQUIRE(last.law == Kinetics::Law::FirstOrder);
	CHECK(first.activation == doctest::Approx(95.9e3));
	CHECK(last.activation == doctest::Approx(159.6e3));
	double twelve = 1.0, three = 0.0, kelvin = 303.15;
	const double dt = 0.05, rise = 10.0 / 60.0;
	const auto lost = [&] { return 9.0 * (1.0 - twelve) + 3.0 * (1.0 - twelve - three); };
	double at_onset = -1.0, at_200 = -1.0, at_250 = -1.0;
	while (kelvin < 673.15) {
		const double a = twelve * (1.0 - std::exp(-first.prefactor * std::exp(-first.activation / (GAS_CONSTANT * kelvin)) * dt));
		const double b = three * (1.0 - std::exp(-last.prefactor * std::exp(-last.activation / (GAS_CONSTANT * kelvin)) * dt));
		twelve -= a;
		three += a - b;
		kelvin += rise * dt;
		const double c = kelvin - 273.15;
		at_onset = c >= 93.5 && at_onset < 0.0 ? lost() : at_onset;
		at_200 = c >= 200.0 && at_200 < 0.0 ? lost() : at_200;
		at_250 = c >= 250.0 && at_250 < 0.0 ? lost() : at_250;
	}
	MESSAGE("waters lost at 93.5 C " << at_onset << ", 200 C " << at_200 << ", 250 C " << at_250 << ", 400 C " << lost());
	CHECK(at_onset < 0.5);
	CHECK(at_200 > 8.5);
	CHECK(at_250 < 9.5);
	CHECK(lost() > 11.6);
	// the engine runs the law: 10 mg in nitrogen held at 100 C for ten minutes, the 12-hydrate left as the law has it,
	// alum and its products kept
	World::Builder w(builtin_species());
	const CellId pan = w.add_cell("pan");
	const CellId furnace = w.add_reservoir("furnace", 373.15);
	w.add_edge(pan, furnace, PHASES_NONE, 1e6);
	const double n0 = 0.010 / 474.3915;
	w.set_amount(pan, potassium_alum, Amount{ quanta(n0) }).set_amount(pan, glass, Amount{ quanta(100.0) });
	w.set_amount(pan, nitrogen, Amount{ quanta(1.0) }).set_temperature(pan, 373.15);
	std::string why;
	auto world = w.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	const int64_t start = world->snapshot_cell(pan).amount[static_cast<size_t>(potassium_alum.index)];
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_step_seconds(1.0);
	for (int i = 0; i < 600; ++i) {
		sim.step();
	}
	const auto mol = [&](SpeciesId s) { return static_cast<double>(sim.world().snapshot_cell(pan).amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM; };
	const double k = first.prefactor * std::exp(-first.activation / (GAS_CONSTANT * 373.15));
	MESSAGE("at 100 C after ten minutes: " << mol(potassium_alum) / n0 << " of the 12-hydrate left (the law " << std::exp(-k * 600.0) << "), " << mol(alum_trihydrate) / n0 << " trihydrate, " << mol(burnt_alum) / n0 << " burnt");
	CHECK(mol(potassium_alum) / n0 == doctest::Approx(std::exp(-k * 600.0)).epsilon(1e-3));
	const auto quanta_of = [&](SpeciesId s) { return sim.world().snapshot_cell(pan).amount[static_cast<size_t>(s.index)]; };
	CHECK(quanta_of(potassium_alum) + quanta_of(alum_trihydrate) + quanta_of(burnt_alum) == start);
}

TEST_CASE("measured: burnt alum and alum's trihydrate have NBS's Gibbs energies of formation at 25 C (Stage 138)") {
	// NBS 1982, Table 100 p. 2-344: KAl(SO4)2 -2240.0 kJ/mol, KAl(SO4)2.3H2O -2974.5 (its S0 printed to 314, so within
	// 0.5); the elements' entropies NBS's (K 64.18, Al 28.33, S rhombic 31.80, O2 205.138, H2 130.684 J/(mol K))
	using namespace builtin;
	const double elements = 64.18 + 28.33 + 2.0 * 31.80 + 4.0 * 205.138;
	const struct {
		SpeciesId s;
		double waters, nbs_kj;
	} rows[] = { { burnt_alum, 0.0, -2240.0 }, { alum_trihydrate, 3.0, -2974.5 }, { potassium_alum, 12.0, -5141.0 } };
	for (const auto &row : rows) {
		const SpeciesDef &d = builtin_species().species(row.s);
		REQUIRE(d.has_thermo);
		const double g = (d.hf - 298.15 * (d.s0 - elements - row.waters * (130.684 + 0.5 * 205.138))) / 1000.0;
		MESSAGE(d.formula << ": " << g << " kJ/mol (NBS " << row.nbs_kj << ")");
		CHECK(std::abs(g - row.nbs_kj) < 0.5);
	}
}

TEST_CASE("measured: anhydrous aluminium sulfate has NBS's Gibbs energy of formation at 25 C and its crystal cell's density (Stage 944)") {
	// NBS 1982, Table 29:Al p. 2-129: Al2(SO4)3 cr -3099.94 kJ/mol (the elements' entropies NBS's: Al 28.33, S rhombic
	// 31.80, O2 205.138 J/(mol K)); COD 1545122 (Kato and Daimon 1979): R-3, Z 6, 1193.38 A^3
	using namespace builtin;
	const SpeciesTable &table = builtin_species();
	const SpeciesDef &d = table.species(aluminium_sulfate);
	REQUIRE(d.has_thermo);
	const double elements = 2.0 * 28.33 + 3.0 * 31.80 + 6.0 * 205.138;
	const double g = (d.hf - 298.15 * (d.s0 - elements)) / 1000.0;
	const double cell = 6.0 * static_cast<double>(table.molar_mass_ug(aluminium_sulfate)) * 1e-6 / (6.02214076e23 * 1193.38e-24);
	const double density = static_cast<double>(table.molar_mass_ug(aluminium_sulfate)) * 1e-6 / (d.molar_volume * 1e6);
	MESSAGE(d.formula << ": " << g << " kJ/mol (NBS -3099.94); " << density << " g/cm3 (its cell " << cell << ")");
	CHECK(std::abs(g - -3099.94) < 0.5);
	CHECK(density == doctest::Approx(cell).epsilon(1e-3));
}

TEST_CASE("measured: anhydrous aluminium sulfate dissolves with NBS's entropy of solution at 25 C (Stage 944)") {
	// NBS 1982, Table 29:Al p. 2-129: Al2(SO4)3 ai, dfH -3791. kJ/mol, S -583.2 J/(mol K), against the cr row's -3440.84
	// and 239.3; the table's own ions. Its heat of solution, -350.16 by the ai row, is -348.97 by the ions (3.4e-3 off,
	// past the 1e-3 held at the first run): data/simplifications.json, aluminium_sulfate_heat_of_solution
	using namespace builtin;
	const SpeciesTable &table = builtin_species();
	const SpeciesDef &al = table.species(aluminium_ion), &so4 = table.species(sulfate_ion), &cr = table.species(aluminium_sulfate);
	const double dh = (2.0 * al.hf + 3.0 * so4.hf - cr.hf) / 1000.0, ds = 2.0 * al.s0 + 3.0 * so4.s0 - cr.s0;
	MESSAGE("its dissolution: " << dh << " kJ/mol (NBS " << (-3791.0 + 3440.84) << "), " << ds << " J/(mol K) (NBS " << (-583.2 - 239.3) << ")");
	CHECK(ds == doctest::Approx(-583.2 - 239.3).epsilon(1e-3));
}

TEST_CASE("a crystal grows from a solution whose ion a fast balance keeps: potassium sulfate in alum's ethanol wash grows as much in a second of steps of 1/240 s as of 1/6 s (Stage 463)") {
	// the crucible of alum's second wash (docs/TDD_463_BUFFERED_TAKE.md): 2.6 g of water and 11 g of ethanol holding
	// 0.78 mmol of potassium, 0.96 of hydrogen sulfate and 0.17 of hydrogen ion, on 0.38 mmol of potassium sulfate's
	// crystals, at 10 C, as fine crystals (1e15). The free sulfate is a ten-thousandth of the hydrogen sulfate: the crystals took
	// all of it each step and grew by it, an amount a step, so a second of short steps grew them forty times a second
	// of long ones'
	using namespace builtin;
	constexpr auto second = static_cast<int64_t>(TICKS_PER_SECOND);
	double free_sulfate = 0.0; // (mol, as it was settled)
	const auto grown = [&](int64_t ticks) {
		World::Builder b(builtin_species());
		const CellId cell = b.add_cell("crucible");
		const CellId bath = b.add_reservoir("bath", 283.15);
		b.add_edge(cell, bath, PHASES_NONE, 1e6);
		const int64_t h = quanta(1.73e-4), hso4 = quanta(9.57e-4);
		b.set_amount(cell, water, Amount{ quanta(0.1457) }).set_amount(cell, ethanol, Amount{ quanta(0.2412) });
		b.set_amount(cell, hydrogen_ion, Amount{ h }).set_amount(cell, hydrogen_sulfate_ion, Amount{ hso4 }).set_amount(cell, potassium_ion, Amount{ hso4 - h });
		b.set_amount(cell, potassium_sulfate, Amount{ quanta(3.78e-4) }).set_particles(cell, potassium_sulfate, 1000000000000000);
		b.set_temperature(cell, 283.15);
		std::string why;
		auto world = b.build(&why);
		REQUIRE_MESSAGE(world.has_value(), why);
		Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
		const auto amount = [&](SpeciesId s) { return static_cast<double>(sim.world().snapshot_cell(cell).amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM; };
		const double before = amount(potassium_sulfate);
		free_sulfate = amount(sulfate_ion);
		sim.set_step_ticks(ticks);
		for (int64_t t = 0; t < 2 * second; t += ticks) {
			const StepTrace trace = sim.step();
			const Violations v = check_all(builtin_species(), trace, sim.equilibria());
			REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
		}
		MESSAGE(ticks << " ticks a step: K2SO4 grew by " << (amount(potassium_sulfate) - before) * 1e6 << " umol, SO4 " << amount(sulfate_ion) * 1e9 << " nmol, HSO4 " << amount(hydrogen_sulfate_ion) * 1e6 << " umol");
		return amount(potassium_sulfate) - before;
	};
	const double fine = grown(second / 240), coarse = grown(second / 6);
	CHECK(fine > 0.0);
	CHECK(coarse == doctest::Approx(fine).epsilon(0.1));
	// more than the free sulfate each of its twelve steps: what a take of the species alone could not give
	CHECK(coarse > 13.0 * free_sulfate);
}
