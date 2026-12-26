// Salts in water-ethanol (GAME_SPEC §10, Salts in mixed solvents; Stage 130): molality per kg of the liquids; each
// ion's Born term at the mixture's measured dielectric constant (Debye-Hückel's A held at water's). A crystal saturates
// the mixture at its measured solubility: sodium and potassium chloride to 90 % ethanol, copper sulfate to 20 % (each
// measured salt's ions' radii fitted to it: its residual; a salt unmeasured has Marcus's radii, Born alone).
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace chem;

namespace {

int64_t quanta(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a.quanta;
}

// a kilogram of the solvent, `ethanol` its mass fraction, and a salt's formula unit at `m` mol per kg of it
CellState solution(double ethanol, SpeciesId unit, double m) {
	CellState state{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0,
		std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0) };
	testing::put_amount(builtin_species(), state, builtin::water, quanta((1.0 - ethanol) / 0.018015));
	if (ethanol > 0.0) {
		testing::put_amount(builtin_species(), state, builtin::ethanol, quanta(ethanol / 0.046069));
	}
	testing::put_amount(builtin_species(), state, unit, quanta(m));
	return state;
}

// the crystallisation's saturation index there at T: its affinity over RT ln 10 (nought at saturation)
double saturation_index(size_t crystallisation, SpeciesId unit, double ethanol, double m, double kelvin) {
	const CellState settled = testing::settled(solution(ethanol, unit, m), kelvin);
	bool defined = false;
	const double a = affinity(builtin_species(), settled, builtin_reactions()[crystallisation].terms(), kelvin, defined);
	REQUIRE(defined);
	return a / (GAS_CONSTANT * kelvin * std::log(10.0));
}

struct Row {
	double ethanol, m; // the salt-free solvent's ethanol mass fraction; mol per kg of the solvent
};

// a series at total-solution mass fractions (Galleguillos et al.'s): each point's salt-free fraction and molality
std::vector<Row> from_total(const std::vector<double> &w_ethanol, const std::vector<double> &w_salt, double molar_mass) {
	std::vector<Row> out;
	for (size_t i = 0; i < w_ethanol.size(); ++i) {
		const double solvent = 1.0 - w_salt[i];
		out.push_back(Row{ w_ethanol[i] / solvent, w_salt[i] / (molar_mass * 1e-3) / solvent });
	}
	return out;
}

} // namespace

TEST_CASE("measured: sodium and potassium chloride saturate water-ethanol at Galleguillos et al.'s solubilities to 90 % ethanol, 25 C (Stage 130)") {
	// (Galleguillos, Taboada and Graber 2003, J. Chem. Eng. Data 48, 405, ThermoML: the saturated solutions' ethanol and
	// salt mass fractions on the whole solution; Pinho and Macedo 2005 agree for KCl)
	namespace rx = builtin::reaction;
	const std::vector<Row> kcl = from_total({ 0, 0.0842, 0.2491, 0.3328, 0.4095, 0.4797, 0.5997, 0.6997, 0.8003, 0.8999 },
			{ 0.2667, 0.2221, 0.1287, 0.1094, 0.0787, 0.050, 0.0317, 0.0135, 0.0046, 0.001 }, 74.551);
	const std::vector<Row> nacl = from_total({ 0, 0.0955, 0.1334, 0.2391, 0.3202, 0.39, 0.4478, 0.5999, 0.6999, 0.7972, 0.8837 },
			{ 0.2628, 0.2158, 0.2011, 0.1774, 0.1462, 0.120, 0.104, 0.044, 0.0211, 0.0081, 0.0053 }, 58.443);
	double worst = 0.0;
	for (const auto &[name, rows, crystallisation, unit] : { std::tuple{ "KCl", kcl, rx::potassium_chloride_crystallization, builtin::potassium_chloride_aq },
				 std::tuple{ "NaCl", nacl, rx::sodium_chloride_crystallization, builtin::sodium_chloride_aq } }) {
		for (const Row &r : rows) {
			const double si = saturation_index(crystallisation, unit, r.ethanol, r.m, 298.15);
			MESSAGE(std::string(name) << " at " << r.ethanol << " ethanol, " << r.m << " mol/kg: saturation index " << si);
			// NaCl's last point falls 1.5-fold from the one before where KCl's falls 4.6-fold: no one radius follows it
			// (+0.38 at the fit; documented)
			if (r.ethanol > 0.85 && std::string(name) == "NaCl") {
				CHECK(std::abs(si) < 0.45);
			} else {
				worst = std::max(worst, std::abs(si));
			}
		}
	}
	MESSAGE("the worst " << worst);
	CHECK(worst < 0.25);
}

TEST_CASE("measured: copper sulfate's pentahydrate saturates water-ethanol at Urrejola et al.'s solubilities to 20 % ethanol, 25 C (Stage 130)") {
	// (Urrejola, Sanchez and Hervello 2011, J. Chem. Eng. Data 56, 2687, ThermoML: mol per kg of the mixed solvent against
	// its salt-free ethanol mass fraction)
	const double w[] = { 0, 0.0259, 0.0487, 0.0781, 0.1016, 0.1279, 0.1473, 0.1702, 0.1976 };
	const double m[] = { 1.431, 1.123, 0.889, 0.652, 0.503, 0.371, 0.289, 0.220, 0.158 };
	double worst = 0.0;
	for (size_t i = 0; i < std::size(w); ++i) {
		const double si = saturation_index(builtin::reaction::pentahydrate_crystallization, builtin::copper_sulfate_aq, w[i], m[i], 298.15);
		MESSAGE("CuSO4 at " << w[i] << " ethanol, " << m[i] << " mol/kg: saturation index " << si);
		worst = std::max(worst, std::abs(si));
	}
	CHECK(worst < 0.1);
}

TEST_CASE("measured: copper sulfate's pentahydrate dissolves hardly at all in strong ethanol: a quarter of a gram in 100 g of 40 % ethanol at 20 C, and no more than 1.1 g in 100 g of absolute ethanol at 3 C (Stage 773)") {
	// (Kiper's handbook, chemister.ru's copper(II) sulfate pentahydrate, from Comey and Hahn 1921, A Dictionary of Chemical
	// Solubilities: Inorganic, 2nd ed., 962-967: g of CuSO4.5H2O in 100 g of the solvent. Its crystals' five waters join
	// the solvent: mol per kg of the mixed solvent against its ethanol mass fraction. Past Urrejola et al.'s 20 %, the
	// model's own: held to within 0.25 in its saturation index at 40 %, as the chlorides past their fit; the absolute
	// ethanol's, an old single point and above the 40 %'s, held one way: the model no more soluble than it)
	const auto row = [](double g, double ethanol_g, double water_g) {
		const double mol = g / 249.685, water = water_g + 5.0 * mol * 18.015;
		return Row{ ethanol_g / (ethanol_g + water), mol / ((ethanol_g + water) * 1e-3) };
	};
	const Row forty = row(0.25, 40.0, 60.0), absolute = row(1.1, 100.0, 0.0);
	const double si_forty = saturation_index(builtin::reaction::pentahydrate_crystallization, builtin::copper_sulfate_aq, forty.ethanol, forty.m, 293.15);
	const double si_absolute = saturation_index(builtin::reaction::pentahydrate_crystallization, builtin::copper_sulfate_aq, absolute.ethanol, absolute.m, 276.15);
	MESSAGE("CuSO4 at " << forty.ethanol << " ethanol, " << forty.m << " mol/kg, 20 C: saturation index " << si_forty << "; at " << absolute.ethanol << ", " << absolute.m
						<< " mol/kg, 3 C: " << si_absolute);
	CHECK(std::abs(si_forty) < 0.25);
	CHECK(si_absolute > -0.25);
}

TEST_CASE("measured: the mixture's dielectric constant, read back from a trace ion's Born term, is Mohsen-Nia and Amiri's at their rows (Stage 130)") {
	// (Mohsen-Nia and Amiri 2013, J. Chem. Thermodyn. 57, 67, ThermoML: ethanol + water at 293.15 K) a micromole of
	// sodium chloride in a mole of the liquids: its sodium's activity against the same molality in water is Born's term
	// alone (Debye-Hückel's A held at water's, the same ionic strength), z^2 BORN / r (1 / eps - 1 / eps_water)
	const double born = 1.602176634e-19 * 1.602176634e-19 * 6.02214076e23 / (8.0 * 3.14159265358979323846 * 8.8541878128e-12 * 8.314462618 * 298.15);
	const double radius = 0.78e-10, water_eps = 79.99; // Na+'s Born radius (data/solutions.json), water's row
	const auto at = [](double x_ethanol) {
		CellState state{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0,
			std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0) };
		const double kg = (1.0 - x_ethanol) * 0.018015 + x_ethanol * 0.046069;
		testing::put_amount(builtin_species(), state, builtin::water, quanta(1.0 - x_ethanol));
		if (x_ethanol > 0.0) {
			testing::put_amount(builtin_species(), state, builtin::ethanol, quanta(x_ethanol));
		}
		// the same molality, 1e-5 mol per kg of the liquids, in each
		testing::put_amount(builtin_species(), state, builtin::sodium_ion, quanta(1e-5 * kg));
		testing::put_amount(builtin_species(), state, builtin::chloride_ion, quanta(1e-5 * kg));
		return activity(builtin_species(), state, builtin::sodium_ion);
	};
	const double in_water = at(0.0);
	const std::pair<double, double> rows[] = { { 0.05, 74.7 }, { 0.1, 69.4 }, { 0.2, 59.98 }, { 0.4, 46.1 }, { 0.6, 37.01 }, { 0.8, 30.36 }, { 0.95, 26.28 } };
	for (const auto &[x, eps] : rows) {
		const double shift = std::log(at(x) / in_water);
		const double read = 1.0 / (shift * radius / born + 1.0 / water_eps);
		MESSAGE("x(ethanol) " << x << ": ln gamma's shift " << shift << ", the dielectric constant read back " << read << " against " << eps);
		CHECK(std::abs(read / eps - 1.0) < 0.002);
	}
}

TEST_CASE("a salt in water-ethanol keeps Gibbs and Duhem: the liquids' and the ions' activities move as one Gibbs energy's derivatives (Stage 130)") {
	// sum n_i d ln a_i = 0 at constant T and P, whichever amount moves: each ion's Born term, the liquids' shares of it
	// (the dielectric constant's exact derivative), Debye-Hückel's and Pitzer's, NRTL's; by central differences, so
	// what is left is the step's cube against the terms' own size
	const SpeciesId kinds[] = { builtin::water, builtin::ethanol, builtin::sodium_ion, builtin::chloride_ion };
	for (const double x : { 0.1, 0.35, 0.7 }) {
		const double base[] = { 1.0 - x, x, 0.02, 0.02 }; // mol
		const auto ln_a = [&](size_t moved, double by) {
			CellState state{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0,
				std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0) };
			for (size_t i = 0; i < std::size(kinds); ++i) {
				testing::put_amount(builtin_species(), state, kinds[i], quanta(base[i] * (i == moved || (moved == 2 && i == 3) ? 1.0 + by : 1.0)));
			}
			std::vector<double> out;
			for (const SpeciesId s : kinds) {
				out.push_back(std::log(activity(builtin_species(), state, s)));
			}
			return out;
		};
		for (const size_t moved : { size_t{ 0 }, size_t{ 1 }, size_t{ 2 } }) { // water, ethanol, the salt (both ions)
			const double delta = 1e-3;
			const std::vector<double> up = ln_a(moved, delta), down = ln_a(moved, -delta);
			double sum = 0.0, scale = 0.0;
			for (size_t i = 0; i < std::size(kinds); ++i) {
				sum += base[i] * (up[i] - down[i]);
				scale += std::abs(base[i] * (up[i] - down[i]));
			}
			MESSAGE("x(ethanol) " << x << ", moving " << builtin_species().species(kinds[moved]).id << ": sum n d ln a " << sum << " of " << scale);
			CHECK(std::abs(sum) < 1e-5 * scale);
		}
	}
}

namespace {

// a mole of water and ethanol with salt in it, and acetone beside them; each asked species' ln activity (nought held: not asked)
CellState three_liquids(const std::array<double, 5> &mol, int64_t acetone_quanta) {
	CellState state{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0,
		std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0) };
	const SpeciesId kinds[] = { builtin::water, builtin::ethanol, builtin::sodium_ion, builtin::chloride_ion };
	for (size_t i = 0; i < 4; ++i) {
		testing::put_amount(builtin_species(), state, kinds[i], quanta(mol[i]));
	}
	const int64_t acetone = acetone_quanta > 0 ? acetone_quanta : mol[4] > 0.0 ? quanta(mol[4]) : 0;
	if (acetone > 0) {
		testing::put_amount(builtin_species(), state, builtin::acetone, acetone);
	}
	return state;
}

} // namespace

TEST_CASE("invariant: a trace of a third liquid leaves a salted mixture's activities as they were (Stage 1135)") {
	// one quantum of acetone in 1e12 of water and ethanol: the mixture's dielectric constant stays on the pair's measured
	// curve, where it left it for the liquids' mean (at x(ethanol) 0.4 some 12 higher), so no activity jumps
	for (const double x : { 0.05, 0.1, 0.35, 0.7, 0.95 }) {
		const std::array<double, 5> mol{ 1.0 - x, x, 0.02, 0.02, 0.0 };
		const CellState without = three_liquids(mol, 0), with = three_liquids(mol, 1);
		for (const SpeciesId s : { builtin::water, builtin::ethanol, builtin::sodium_ion, builtin::chloride_ion }) {
			const double moved = std::log(activity(builtin_species(), with, s) / activity(builtin_species(), without, s));
			INFO("x(ethanol) " << x << ", " << builtin_species().species(s).id << ": ln a moved " << moved);
			CHECK(std::abs(moved) < 1e-9);
		}
	}
}

TEST_CASE("invariant: salt in three liquids keeps Gibbs and Duhem (Stage 1135)") {
	// as two liquids do (Stage 130): sum n_i d ln a_i = 0 whichever amount moves, so the dielectric constant's slopes are its own
	const SpeciesId kinds[] = { builtin::water, builtin::ethanol, builtin::sodium_ion, builtin::chloride_ion, builtin::acetone };
	for (const auto &[x, acetone] : { std::pair{ 0.1, 0.01 }, std::pair{ 0.35, 0.1 }, std::pair{ 0.35, 1.0 }, std::pair{ 0.7, 0.3 } }) {
		const std::array<double, 5> base{ 1.0 - x, x, 0.02, 0.02, acetone };
		const auto ln_a = [&](size_t moved, double by) {
			std::array<double, 5> mol = base;
			mol[moved] *= 1.0 + by;
			if (moved == 2) {
				mol[3] *= 1.0 + by; // (the salt: both ions)
			}
			const CellState state = three_liquids(mol, 0);
			std::array<double, 5> out{};
			for (size_t i = 0; i < 5; ++i) {
				out[i] = std::log(activity(builtin_species(), state, kinds[i]));
			}
			return out;
		};
		for (const size_t moved : { size_t{ 0 }, size_t{ 1 }, size_t{ 2 }, size_t{ 4 } }) {
			const auto up = ln_a(moved, 1e-3), down = ln_a(moved, -1e-3);
			double sum = 0.0, scale = 0.0;
			for (size_t i = 0; i < 5; ++i) {
				sum += base[i] * (up[i] - down[i]);
				scale += std::abs(base[i] * (up[i] - down[i]));
			}
			INFO("x(ethanol) " << x << ", acetone " << acetone << ", moving " << builtin_species().species(kinds[moved]).id << ": sum n d ln a " << sum << " of " << scale);
			CHECK(std::abs(sum) < 1e-5 * scale);
		}
	}
}

TEST_CASE("liquids: water's dielectric constant in a mixture is the ethanol series' own end, and within half a percent of its table by temperature at 20 C (Stage 1452)") {
	// (Stage 1452, docs/DATA_SOURCES.md "The mixture's dielectric constant") two values of water's by design: the Born
	// term's (data/liquids.json, 79.99) is Mohsen-Nia and Amiri's x = 0 row, so a mixture's runs to its ends with no
	// step; the solvent's by temperature (data/solutions.json, Malmberg and Maryott: 80.10 at 20 C) is the ions'
	// atmosphere's. Held together, so neither moves alone
	const SolutionDef &s = builtin_species().solution();
	const LiquidPairDef *series = nullptr;
	for (const LiquidPairDef &p : s.liquid_pairs) {
		if (!p.dielectric.empty() && (p.a == builtin::ethanol.index || p.b == builtin::ethanol.index)) {
			series = &p;
		}
	}
	REQUIRE(series != nullptr);
	// x is a's mole fraction among the two: pure water where a's is none (a ethanol) or all (b ethanol)
	const double water_end = series->a == builtin::ethanol.index ? series->dielectric.front().second : series->dielectric.back().second;
	CHECK(s.water_dielectric == water_end);
	double at_20 = 0.0;
	for (const DielectricPoint &d : s.dielectric) {
		if (std::abs(d.kelvin - 293.15) < 1e-6) {
			at_20 = d.epsilon;
		}
	}
	REQUIRE(at_20 > 0.0);
	MESSAGE("water's: " << s.water_dielectric << " in a mixture (the series' end " << water_end << "), " << at_20 << " by temperature at 20 C");
	CHECK(std::abs(s.water_dielectric / at_20 - 1.0) < 0.005);
}
