// Volumes that mix (Stage 427, GAME_SPEC §10 "Volumes that mix", T-SEP-5): a mixture's volume beyond the sum of its
// liquids' own and its solutes' at infinite dilution, from the pressure's derivative of its excess Gibbs energy: the
// liquids' Redlich-Kister excess, the electrolyte's Pitzer volume terms. Held to its sources at their conditions
// (docs/DATA_SOURCES.md, "Volumes that mix (Stage 427)").
#include "chem/builtin_ids.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <vector>

using namespace chem;

namespace {

constexpr double T25 = 298.15;

const SpeciesTable &table() {
	return builtin_species();
}

CellState empty_cell() {
	const auto n = static_cast<size_t>(table().species_count());
	return CellState{ std::vector<int64_t>(n, 0), 0, std::vector<int64_t>(n, 0) };
}

int64_t quanta(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
	REQUIRE(ok);
	return a.quanta;
}

double grams_per_mol(SpeciesId s) {
	return static_cast<double>(table().molar_mass_ug(s)) * 1e-6;
}

// a mixture of grams of each liquid
CellState liquids(std::initializer_list<std::pair<SpeciesId, double>> grams) {
	CellState c = empty_cell();
	for (const auto &[s, g] : grams) {
		c.amount[static_cast<size_t>(s.index)] += quanta(g / grams_per_mol(s));
	}
	return c;
}

// a kilogram of water and a salt at a molality, as its ions
CellState kilogram_with(SpeciesId salt, double molal) {
	CellState c = empty_cell();
	c.amount[static_cast<size_t>(builtin::water.index)] = quanta(1.0 / 0.018015);
	put_amount(table(), c, salt, quanta(molal));
	return c;
}

double density_g_ml(const CellState &c) {
	double d = 0.0;
	REQUIRE(liquid_density(table(), c, T25, d));
	return d * 1e-3;
}

// a cell's liquid (with what is dissolved in it), mL at 25 C
double ml(const CellState &c) {
	return cell_liquid_volume(table(), c, T25, true) * 1e6;
}

} // namespace

TEST_CASE("measured: ethanol and water are as dense as Osborne, McKelvy and Bearce measured them at 25 C (Stage 427)") {
	// Bull. Bur. Standards 9, 327 (1913), Table XLIX: D4 at 25 C (g/mL over 0.999972) by mass % ethanol. The fit's
	// rows within 1.5e-4 (docs/DATA_SOURCES.md): the game's own pure ethanol is 0.78513, the table's 0.78504
	const struct {
		double percent, d4;
	} rows[] = { { 10, 0.98043 }, { 20, 0.96639 }, { 30, 0.95067 }, { 40, 0.93148 }, { 50, 0.90985 }, { 60, 0.88699 }, { 70, 0.86340 }, { 80, 0.83911 },
		{ 90, 0.81362 } };
	for (const auto &r : rows) {
		const CellState c = liquids({ { builtin::ethanol, r.percent }, { builtin::water, 100.0 - r.percent } });
		CAPTURE(r.percent);
		CHECK(std::abs(density_g_ml(c) - r.d4 * 0.999972) < 1.6e-4);
		// ideal: the two at their own volumes, up to 3.6 % lighter
		CHECK(volume_of_mixing(table(), c, T25) < 0.0);
	}
}

TEST_CASE("measured: 50 mL of ethanol and 50 mL of water make 96.5 mL, as Osborne's table gives (Stage 427)") {
	// 50 mL each at 25 C, at the game's own densities: 39.257 g of ethanol, 49.852 g of water, 44.05 mass %, whose
	// density Osborne's rows at 40 and 45 % put at 0.92287 g/mL (linearly between): 96.56 mL
	const double ethanol_g = 50.0 * 0.78513, water_g = 50.0 * 0.997048;
	const CellState c = liquids({ { builtin::ethanol, ethanol_g }, { builtin::water, water_g } });
	const double share = ethanol_g / (ethanol_g + water_g) * 100.0;
	const double d4 = 0.93148 + (share - 40.0) / 5.0 * (0.92085 - 0.93148);
	MESSAGE("50 + 50 mL: " << ml(c) << " mL; " << share << " %; the table's " << (ethanol_g + water_g) / (d4 * 0.999972));
	CHECK(std::abs(ml(c) - (ethanol_g + water_g) / (d4 * 0.999972)) < 0.03);
	CHECK(ml(c) < 97.0);
	CHECK(ml(c) > 96.0);
}

TEST_CASE("measured: acetone and water are as dense as Estrada-Baltazar et al. measured them at 298.15 K (Stage 427)") {
	// J. Chem. Eng. Data 48, 1425 (2003), TRC ThermoML: x acetone, kg/m^3
	const struct {
		double x, rho;
	} rows[] = { { 0.0988, 957.313 }, { 0.2193, 919.968 }, { 0.3998, 874.098 }, { 0.5903, 837.135 }, { 0.7934, 807.383 }, { 0.8916, 796.13 } };
	for (const auto &r : rows) {
		CellState c = empty_cell();
		c.amount[static_cast<size_t>(builtin::acetone.index)] = quanta(r.x);
		c.amount[static_cast<size_t>(builtin::water.index)] = quanta(1.0 - r.x);
		CAPTURE(r.x);
		CHECK(std::abs(density_g_ml(c) - r.rho * 1e-3) < 5e-4);
	}
}

TEST_CASE("measured: salt water is as dense as Pitzer, Peiper and Busey's NaCl at 25 C, to 6 mol/kg (Stage 427)") {
	// J. Phys. Chem. Ref. Data 13, 1 (1984), Table A-15, 25 C and 1 bar; Krumgalz et al.'s fit, the game's terms, runs
	// within 1.5e-4 of it
	const struct {
		double m, rho;
	} rows[] = { { 0.1, 1.00117 }, { 0.5, 1.01710 }, { 1.0, 1.03623 }, { 2.0, 1.07228 }, { 3.0, 1.10577 }, { 4.0, 1.13705 }, { 5.0, 1.16644 }, { 6.0, 1.19423 } };
	for (const auto &r : rows) {
		CAPTURE(r.m);
		CHECK(std::abs(density_g_ml(kilogram_with(builtin::sodium_chloride_aq, r.m)) - r.rho) < 2.5e-4);
	}
}

TEST_CASE("measured: each salt's apparent molar volume is Krumgalz, Pogorelsky and Pitzer's Eq. 15 (Stage 427)") {
	// JPCRD 25, 663 (1996): phi_V = V0 + nu |z_M z_X| (A_V / 2b) ln(1 + b sqrt I) + 2 R T nu_M nu_X (m B^V + m^2 nu_M z_M C^V),
	// B^V = beta0 + beta1 g(alpha1 sqrt I) + beta2 g(12 sqrt I); A_V 1.875, b 1.2; the parameters in kg/mol/bar (R T in
	// cm^3 bar/mol). V0 the ions' sum (H+ nought), within 0.01 cm^3/mol of the paper's
	const double rt = 8.314462618 * 298.15 * 10.0; // cm^3 bar / mol
	const auto g = [](double x) { return 2.0 * (1.0 - (1.0 + x) * std::exp(-x)) / (x * x); };
	const struct {
		SpeciesId salt;
		double v0, b0, b1, b2, c, alpha1;
		int nm, nx, zm, zx;
		double m;
	} rows[] = {
		{ builtin::hydrochloric_acid_aq, 17.824, 0.0550e-5, -0.7401e-5, 0, 0.02398e-6, 2.0, 1, 1, 1, 1, 3.0 },
		{ builtin::sodium_chloride_aq, 16.620, 1.2335e-5, 0.43543e-5, 0, -0.6578e-6, 2.0, 1, 1, 1, 1, 3.0 },
		{ builtin::potassium_chloride_aq, 26.848, 1.2793e-5, 0.8948e-5, 0, -0.7131e-6, 2.0, 1, 1, 1, 1, 2.0 },
		{ builtin::ammonium_chloride_aq, 36.069, 0.7905e-5, -1.7655e-5, 0, -0.4833e-6, 2.0, 1, 1, 1, 1, 3.0 },
		{ builtin::magnesium_chloride_aq, 14.083, 1.6933e-5, -5.2068e-5, 0, -0.5698e-6, 2.0, 1, 2, 2, 1, 2.0 },
		{ builtin::calcium_chloride_aq, 17.612, 1.3107e-5, -2.4575e-5, 0, -0.1265e-6, 2.0, 1, 2, 2, 1, 2.0 },
		{ builtin::barium_chloride_aq, 22.975, 0.1921e-5, 6.7563e-5, 0, 4.982e-6, 2.0, 1, 2, 2, 1, 1.0 },
		{ builtin::sodium_nitrate_aq, 28.007, 2.0388e-5, -0.0426e-5, 0, -1.6140e-6, 2.0, 1, 1, 1, 1, 3.0 },
		{ builtin::silver_nitrate_aq, 27.558, 0.5458e-5, 11.051e-5, 0, -0.0728e-6, 2.0, 1, 1, 1, 1, 3.0 },
		{ builtin::potassium_nitrate_aq, 38.24, 0.70025e-5, 3.7168e-5, 0, 0.4637e-6, 2.0, 1, 1, 1, 1, 2.0 },
		{ builtin::calcium_nitrate_aq, 40.39, 2.4026e-5, -5.9216e-5, 0, -0.5749e-6, 2.0, 1, 2, 2, 1, 2.0 },
		{ builtin::barium_nitrate_aq, 45.75, -3.2269e-5, 57.867e-5, 0, 0.0, 2.0, 1, 2, 2, 1, 0.3 },
		{ builtin::sodium_sulfate_aq, 11.776, 5.3250e-5, 12.932e-5, 0, -2.914e-6, 2.0, 2, 1, 1, 2, 1.0 },
		{ builtin::sodium_carbonate_aq, -6.48, 5.98e-5, 8.16e-5, 0, -3.25e-6, 2.0, 2, 1, 1, 2, 1.0 },
		{ builtin::magnesium_sulfate_aq, -7.38, 4.9809e-5, 14.491e-5, 1.4346e-2, 0.3969e-6, 1.4, 1, 1, 2, 2, 1.0 },
		{ builtin::copper_sulfate_aq, -12.89, 22.037e-5, -48.993e-5, 4.2329e-2, -31.22e-6, 1.4, 1, 1, 2, 2, 1.0 },
		{ builtin::nickel_sulfate_aq, -15.22, 5.9619e-5, 23.967e-5, 1.8039e-2, -0.1446e-6, 1.4, 1, 1, 2, 2, 1.0 },
	};
	for (const auto &r : rows) {
		CAPTURE(table().species(r.salt).id);
		const double v0 = table().species(r.salt).molar_volume * 1e6; // the ions' sum
		CHECK(std::abs(v0 - r.v0) < 0.011);
		const double i = 0.5 * r.m * (r.nm * r.zm * r.zm + r.nx * r.zx * r.zx), s = std::sqrt(i);
		const double bv = r.b0 + r.b1 * g(r.alpha1 * s) + (r.b2 != 0.0 ? r.b2 * g(12.0 * s) : 0.0);
		const double phi = v0 + (r.nm + r.nx) * r.zm * r.zx * 1.875 / 2.4 * std::log(1.0 + 1.2 * s) + 2.0 * rt * r.nm * r.nx * (r.m * bv + r.m * r.m * r.nm * r.zm * r.c);
		CellState pure = empty_cell();
		pure.amount[static_cast<size_t>(builtin::water.index)] = quanta(1.0 / 0.018015);
		const double water = ml(pure);
		const double model = (ml(kilogram_with(r.salt, r.m)) - water) / r.m;
		CHECK(std::abs(model - phi) < 2e-4);
	}
}

TEST_CASE("volumes that mix: the partial molar volumes are the volume's derivatives, and sum to it (Stage 427)") {
	// ethanol, water and salt, each derivative by a part in 1e5 of its amount: Euler's sum and each slope, at 25 C
	CellState c = liquids({ { builtin::ethanol, 30.0 }, { builtin::water, 70.0 } });
	put_amount(table(), c, builtin::sodium_chloride_aq, quanta(0.05));
	put_amount(table(), c, builtin::magnesium_sulfate_aq, quanta(0.02));
	const auto volume = [&](const CellState &x) { return cell_liquid_volume(table(), x, T25, true); };
	double sum = 0.0;
	for (size_t s = 0; s < c.amount.size(); ++s) {
		if (c.amount[s] <= 0) {
			continue;
		}
		const SpeciesId id{ static_cast<int32_t>(s) };
		const double v = partial_molar_volume(table(), c, id, T25);
		sum += static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM * v;
		CellState up = c, down = c;
		const auto step = std::max<int64_t>(c.amount[s] / 100000, 1);
		up.amount[s] += step;
		down.amount[s] -= step;
		const double slope = (volume(up) - volume(down)) / (2.0 * static_cast<double>(step) * MOL_PER_QUANTUM);
		CAPTURE(table().species(id).id);
		CHECK(std::abs(slope - v) < 1e-3 * std::abs(v) + 1e-9);
	}
	CHECK(std::abs(sum / volume(c) - 1.0) < 1e-9);
	// ethanol at infinite dilution in water: below its own 58.7 cm^3/mol (the fit's 55.3)
	const double alone = partial_molar_volume(table(), liquids({ { builtin::ethanol, 1e-4 }, { builtin::water, 100.0 } }), builtin::ethanol, T25) * 1e6;
	CHECK(alone > 54.5);
	CHECK(alone < 56.0);
}

TEST_CASE("volumes that mix: V4 off, every liquid and solute at its own volume (Stage 427)") {
	const SpeciesTable ideal = table().idealised(IdealParts{ .mixing = true });
	CellState c = liquids({ { builtin::ethanol, 50.0 }, { builtin::water, 50.0 } });
	put_amount(table(), c, builtin::sodium_chloride_aq, quanta(0.5));
	CHECK(volume_of_mixing(ideal, c, T25) == 0.0);
	CHECK(volume_of_mixing(table(), c, T25) < 0.0);
	double own = 0.0;
	for (size_t s = 0; s < c.amount.size(); ++s) {
		own += static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM * molar_volume_at(ideal, ideal.species(SpeciesId{ static_cast<int32_t>(s) }), T25);
	}
	CHECK(cell_liquid_volume(ideal, c, T25, true) == doctest::Approx(own).epsilon(1e-12));
}
