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
		CHECK(std::abs(si) < 0.1);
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
			CHECK(ionic_strength(builtin_species(), sim.world().snapshot_cell(cell)) <= MOST_IONIC_STRENGTH * (1.0 + 1e-6));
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
		CHECK(ionic_strength(builtin_species(), sim.world().snapshot_cell(cell)) <= MOST_IONIC_STRENGTH * (1.0 + 1e-6));
	}
	MESSAGE("after a minute: " << amount(sodium_chloride) / salt * 100.0 << " % of the salt crystals, " << amount(water) * 18.015e6 << " ug of water, " << amount(sodium_ion) * 1e6
								<< " umol of sodium dissolved");
	CHECK(amount(sodium_chloride) > 0.999 * salt);
	CHECK(amount(water) * 18.015 < 1e-8); // (the water gone into the gas, to a hundredth of a microgram)
	CHECK(amount(sodium_ion) + amount(sodium_chloride) == doctest::Approx(salt));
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

TEST_CASE("invariants: a step that carries a solution past the activity model's range is detected, and one that leaves it no further past is not: X3 (Stage 256)") {
	// a film of 10 mg of water with 15 mol/kg of sodium chloride, a step of it honest; then its water halved as the step
	// ends (30 mol/kg: past the range of 20), and the same film past it before and after alike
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
	t.after.cells[at].amount[w] /= 2;
	const Violations v = check_X3(builtin_species(), t);
	REQUIRE(v.size() == 1);
	CHECK(v.front().rfind("X3", 0) == 0);
	CHECK(check_all(builtin_species(), t, sim.equilibria()).size() >= 1);
	t.before.cells[at].amount[w] = t.after.cells[at].amount[w]; // past it already: no further
	t.before.cells[at].amount[static_cast<size_t>(nitrogen.index)] += 1; // (a step that changed the cell)
	CHECK(check_X3(builtin_species(), t).empty());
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
