// Mixed electrolytes (GAME_SPEC §10, Mixed electrolytes; Stage 321): Pitzer's mixing terms, theta and psi (PHREEQC v3's
// pitzer.dat, Harvie, Moller and Weare 1984's set) and E-theta, the unsymmetrical mixing of unlike charges of one sign
// (Harvie's fit of J). Held to Harned's hydrochloric acid in sodium chloride, the chlorides' and potassium sulfate's
// solubilities in acid, sodium chloride's in sodium sulfate.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <iterator>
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

// a kilogram of water and what is put in it (mol per kg, rounded to whole quanta), unsettled
CellState with(std::initializer_list<std::pair<SpeciesId, double>> put) {
	CellState state{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0,
		std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0) };
	testing::put_amount(builtin_species(), state, builtin::water, quanta(1.0 / 0.018015));
	for (const auto &[s, mol] : put) {
		testing::put_amount(builtin_species(), state, s, quanta(mol));
	}
	return state;
}

// the same with `last` put in to make the charge nought, to the quantum
CellState neutral(std::initializer_list<std::pair<SpeciesId, double>> put, SpeciesId last) {
	CellState state = with(put);
	const SpeciesTable &t = builtin_species();
	int64_t charge = 0;
	for (const auto &[s, mol] : put) {
		charge += state.amount[static_cast<size_t>(s.index)] * t.species(s).charge;
	}
	const int64_t z = t.species(last).charge;
	REQUIRE(charge % z == 0);
	testing::put_amount(t, state, last, -charge / z);
	return state;
}

double saturation_index(size_t crystallisation, const CellState &settled, double kelvin) {
	bool defined = false;
	const double a = affinity(builtin_species(), settled, builtin_reactions()[crystallisation].terms(), kelvin, defined);
	REQUIRE(defined);
	return a / (GAS_CONSTANT * kelvin * std::log(10.0));
}

// a 1:1 salt's mean activity coefficient in the cell: sqrt(a+ a- / (m+ m-))
double mean_gamma(const CellState &state, SpeciesId cation, SpeciesId anion, double m_cation, double m_anion) {
	const SpeciesTable &t = builtin_species();
	return std::sqrt(activity(t, state, cation) * activity(t, state, anion) / (m_cation * m_anion));
}

} // namespace

TEST_CASE("measured: the unsymmetrical mixing integral is Harvie's: J(1) 0.116437, J'(1) 0.160527, its derivative its own (Stage 321)") {
	// Pitzer 1991 (Activity Coefficients in Electrolyte Solutions, 2nd ed., Appendix B): Harvie's Chebyshev fit, its
	// check values at x = 1; and x J'(x) the fit's own derivative on either side of x = 1, where its two series meet
	double j = 0.0, x_jp = 0.0;
	unsymmetrical_mixing(1.0, j, x_jp);
	CHECK(std::abs(j - 0.116437) < 2e-6);
	CHECK(std::abs(x_jp - 0.160527) < 2e-6);
	for (const double x : { 0.01, 0.1, 0.5, 0.999, 1.001, 2.0, 10.0, 80.0 }) {
		const double h = 1e-5 * x;
		double up = 0.0, down = 0.0, ignored = 0.0;
		unsymmetrical_mixing(x + h, up, ignored);
		unsymmetrical_mixing(x - h, down, ignored);
		unsymmetrical_mixing(x, j, x_jp);
		// Pitzer 1975's closed form (J. Solution Chem. 4, 249, eq. 47), within its stated 2 % above x = 0.05
		const double closed = x / (4.0 + 4.581 * std::pow(x, -0.7237) * std::exp(-0.0120 * std::pow(x, 0.528)));
		MESSAGE("x " << x << ": J " << j << " (Pitzer 1975 " << closed << "), x J' " << x_jp << " against " << x * (up - down) / (2.0 * h));
		CHECK(std::abs(x_jp - x * (up - down) / (2.0 * h)) < 1e-6 + 1e-6 * x_jp);
		CHECK((x < 0.05 || std::abs(j / closed - 1.0) < 0.02));
	}
}

TEST_CASE("the unsymmetrical mixing integral's table is its series within 1e-13, and its layers the series' own derivatives (Stage 387)") {
	// the excess reads J, x J', x^2 J'' and x^3 J''' from a table in ln x (quintic Hermite's, every 1/32); here every
	// cell of it, x = 1 where the two fits meet, its ends and past them against the series; and the series' x^2 J'' and
	// x^3 J''' against central differences of its x J' and x^2 J'' in ln x (x d/dx (x^n J^(n)) = n x^n J^(n) + x^(n+1) J^(n+1))
	double worst[4] = { 0.0, 0.0, 0.0, 0.0 }, where[4] = { 0.0, 0.0, 0.0, 0.0 };
	const auto against = [&](double x) {
		const std::array<double, 4> kept = unsymmetrical_mixing_layers(x, true), series = unsymmetrical_mixing_layers(x, false);
		for (size_t n = 0; n < 4; ++n) {
			if (std::abs(kept[n] - series[n]) > worst[n]) {
				worst[n] = std::abs(kept[n] - series[n]);
				where[n] = x;
			}
		}
	};
	for (double y = -10.5; y < 6.5; y += 1.0 / 96.0) {
		against(std::exp(y));
		against(std::exp(y + 1e-9));
	}
	for (const double x : { 1.0, 1.0 - 1e-12, 1.0 + 1e-12, std::exp(-10.0), std::exp(6.0) * (1.0 - 1e-15), std::exp(6.0) }) {
		against(x);
	}
	MESSAGE("table against series, worst: J " << worst[0] << " (x " << where[0] << "), x J' " << worst[1] << " (x " << where[1] << "), x^2 J'' " << worst[2] << " (x "
										  << where[2] << "), x^3 J''' " << worst[3] << " (x " << where[3] << ")");
	CHECK(worst[0] < 1e-13);
	CHECK(worst[1] < 1e-13);
	CHECK(worst[2] < 1e-12);
	CHECK(worst[3] < 1e-11);
	double j = 0.0, x_jp = 0.0;
	unsymmetrical_mixing(0.37, j, x_jp);
	CHECK(unsymmetrical_mixing_layers(0.37, false)[0] == j); // the series is mixing_j's, bit for bit
	CHECK(unsymmetrical_mixing_layers(0.37, false)[1] == x_jp);
	for (const double x : { 0.003, 0.05, 0.5, 0.98, 1.02, 3.0, 40.0, 300.0 }) {
		const double h = 1e-3; // (five points: what is left is h^4's)
		const auto at = [&](double by) { return unsymmetrical_mixing_layers(x * std::exp(by * h), false); };
		const std::array<double, 4> up = at(1.0), down = at(-1.0), up2 = at(2.0), down2 = at(-2.0), here = at(0.0);
		const auto slope = [&](size_t n) { return (8.0 * (up[n] - down[n]) - (up2[n] - down2[n])) / (12.0 * h); };
		const double p2 = slope(1) - here[1], p3 = slope(2) - 2.0 * here[2];
		MESSAGE("x " << x << ": x^2 J'' " << here[2] << " (by differences " << p2 << "), x^3 J''' " << here[3] << " (" << p3 << ")");
		CHECK(std::abs(here[2] - p2) < 1e-9 * (1.0 + std::abs(p2)));
		CHECK(std::abs(here[3] - p3) < 1e-9 * (1.0 + std::abs(p3)));
	}
}

TEST_CASE("mixed electrolytes keep Gibbs and Duhem: with theta, psi and E-theta each ion's activity and the water's are one Gibbs energy's derivatives (Stage 321)") {
	// sum n_i d ln a_i = 0 whichever amount moves, in a solution of every sign and charge the mixing terms join:
	// H+, K+, Na+, Ca2+ with Cl-, HSO4- and SO4 2- (by central differences: what is left is the step's cube)
	using namespace builtin;
	const SpeciesId kinds[] = { water, hydrogen_ion, potassium_ion, sodium_ion, calcium_ion, chloride_ion, hydrogen_sulfate_ion, sulfate_ion };
	const double base[] = { 1.0 / 0.018015, 0.8, 0.6, 1.1, 0.05, 1.5, 0.4, 0.375 }; // mol
	const auto ln_a = [&](size_t moved, double by) {
		CellState state{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0,
			std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0) };
		for (size_t i = 0; i < std::size(kinds); ++i) {
			testing::put_amount(builtin_species(), state, kinds[i], quanta(base[i] * (i == moved ? 1.0 + by : 1.0)));
		}
		std::vector<double> out;
		for (const SpeciesId s : kinds) {
			out.push_back(std::log(activity(builtin_species(), state, s)));
		}
		return out;
	};
	for (size_t moved = 0; moved < std::size(kinds); ++moved) {
		const double delta = 1e-3;
		const std::vector<double> up = ln_a(moved, delta), down = ln_a(moved, -delta);
		double sum = 0.0, scale = 0.0;
		for (size_t i = 0; i < std::size(kinds); ++i) {
			sum += base[i] * (up[i] - down[i]);
			scale += std::abs(base[i] * (up[i] - down[i]));
		}
		MESSAGE("moving " << builtin_species().species(kinds[moved]).id << ": sum n d ln a " << sum << " of " << scale);
		CHECK(std::abs(sum) < 1e-5 * scale);
	}
}

TEST_CASE("measured: hydrochloric acid and sodium chloride in their half-and-half mixture at 25 C are Harned's, as Lietzke and Stoughton give them (Stage 321)") {
	// Lietzke and Stoughton 1963 (ORNL-3471), Table IV at 25 C, from Harned's cells: gamma of HCl and of NaCl alone at
	// ionic strength I and in a mixture of I/2 of each. Held here: each one's move from its own solution to the mixture
	// (ln gamma's), Harned's rule, what the mixing terms give; the pairs' own error cancels
	using namespace builtin;
	const struct {
		double ionic, hcl, hcl_mixed, nacl_mixed, nacl;
	} rows[] = {
		{ 0.2, 0.768, 0.762, 0.746, 0.736 },
		{ 0.5, 0.758, 0.743, 0.705, 0.682 },
		{ 1.0, 0.809, 0.780, 0.703, 0.656 },
		{ 1.5, 0.895, 0.850, 0.728, 0.656 },
		{ 2.0, 1.008, 0.942, 0.767, 0.668 },
		{ 2.5, 1.148, 1.054, 0.815, 0.688 },
		{ 3.0, 1.318, 1.182, 0.866, 0.715 },
	};
	for (const auto &r : rows) {
		const double half = r.ionic / 2.0;
		const double hcl = mean_gamma(with({ { hydrogen_ion, r.ionic }, { chloride_ion, r.ionic } }), hydrogen_ion, chloride_ion, r.ionic, r.ionic);
		const double nacl = mean_gamma(with({ { sodium_ion, r.ionic }, { chloride_ion, r.ionic } }), sodium_ion, chloride_ion, r.ionic, r.ionic);
		const CellState mixed = with({ { hydrogen_ion, half }, { sodium_ion, half }, { chloride_ion, r.ionic } });
		const double hcl_mixed = mean_gamma(mixed, hydrogen_ion, chloride_ion, half, r.ionic), nacl_mixed = mean_gamma(mixed, sodium_ion, chloride_ion, half, r.ionic);
		const double hcl_move = std::log(hcl_mixed / hcl), nacl_move = std::log(nacl_mixed / nacl);
		const double hcl_measured = std::log(r.hcl_mixed / r.hcl), nacl_measured = std::log(r.nacl_mixed / r.nacl);
		MESSAGE("I " << r.ionic << ": HCl " << hcl << " -> " << hcl_mixed << " (ln " << hcl_move << " against " << hcl_measured << "), NaCl " << nacl << " -> " << nacl_mixed
				<< " (ln " << nacl_move << " against " << nacl_measured << ")");
		CHECK(std::abs(hcl_move - hcl_measured) < 0.01);
		CHECK(std::abs(nacl_move - nacl_measured) < 0.01);
	}
}

TEST_CASE("measured: sodium chloride and potassium chloride saturate hydrochloric acid at Ingham's and Linke's solubilities at 25 C (Stage 321)") {
	// Linke 1965 (Solubilities, 4th ed., vol. II): NaCl, Ingham 1928 (p. 962), mol per litre of the saturated solution and
	// its density, to 7 mol/kg of acid (the pairs are measured to 6); KCl smoothed (p. 116), % by mass, here mol per kg
	// of water (salt, then acid). (Druzhinin and Shepelev's points beside them, p. 963, stand apart from Ingham's, Herz's
	// and Masson's, by up to 1.5 mol/kg of salt)
	using namespace builtin;
	const double kelvin = 298.15;
	const struct {
		double density, acid, salt; // g/mL, mol/L
	} ingham[] = { { 1.1981, 0.0, 5.4325 }, { 1.1867, 0.503, 4.880 }, { 1.1781, 0.886, 4.483 }, { 1.1511, 2.265, 3.149 }, { 1.1352, 3.185, 2.310 },
		{ 1.1319, 3.487, 2.079 }, { 1.1282, 3.830, 1.797 }, { 1.1200, 4.500, 1.333 }, { 1.1160, 5.253, 0.907 }, { 1.1158, 6.101, 0.544 } };
	for (const auto &r : ingham) {
		const double kg = (1000.0 * r.density - r.acid * 36.461 - r.salt * 58.443) / 1000.0, salt = r.salt / kg, acid = r.acid / kg;
		const CellState s = testing::settled(neutral({ { sodium_ion, salt }, { hydrogen_ion, acid } }, chloride_ion), kelvin);
		const double si = saturation_index(reaction::sodium_chloride_crystallization, s, kelvin);
		MESSAGE("NaCl " << salt << " in HCl " << acid << " mol/kg: saturation index " << si);
		CHECK(std::abs(si) < 0.03);
	}
	const std::pair<double, double> potassium[] = { { 4.811, 0.0 }, { 3.530, 1.444 }, { 2.347, 2.802 }, { 1.263, 4.885 }, { 0.632, 7.180 } };
	for (const auto &[salt, acid] : potassium) {
		const CellState s = testing::settled(neutral({ { potassium_ion, salt }, { hydrogen_ion, acid } }, chloride_ion), kelvin);
		const double si = saturation_index(reaction::potassium_chloride_crystallization, s, kelvin);
		MESSAGE("KCl " << salt << " in HCl " << acid << " mol/kg: saturation index " << si);
		CHECK(std::abs(si) < 0.07);
	}
}

TEST_CASE("measured: sodium chloride saturates sodium sulfate's solutions at Chretien's points at 25 C (Stage 321)") {
	// Linke 1965 (vol. II, p. 982), Chretien 1929: mol per kg of water of NaCl and Na2SO4 where NaCl is the solid, at the
	// NaCl + Na2SO4 point and in NaCl's field
	using namespace builtin;
	const double kelvin = 298.15;
	for (const auto &[chloride, sulfate] : { std::pair<double, double>{ 5.530, 0.708 }, { 5.842, 0.327 } }) {
		const CellState s = testing::settled(neutral({ { chloride_ion, chloride }, { sulfate_ion, sulfate } }, sodium_ion), kelvin);
		const double si = saturation_index(reaction::sodium_chloride_crystallization, s, kelvin);
		MESSAGE("NaCl " << chloride << " with Na2SO4 " << sulfate << " mol/kg: saturation index " << si);
		CHECK(std::abs(si) < 0.05);
	}
}

TEST_CASE("measured: potassium sulfate saturates sulfuric acid at Babajewa's points at 30 C and D'Ans's at 25 C (Stage 321)") {
	// Linke 1965 (vol. II, pp. 296-298): Babajewa's K2SO4 field at 30 C, % by mass, here mol per kg of water (acid,
	// then salt); D'Ans's K2SO4 + K3H(SO4)2 point at 25 C, 1.27 and 1.31 mol of K2SO4 and H2SO4 per 1000 g of solution
	using namespace builtin;
	const auto point = [&](double acid, double salt, double kelvin) {
		return testing::settled(neutral({ { potassium_ion, 2.0 * salt }, { sulfate_ion, acid + salt } }, hydrogen_ion), kelvin);
	};
	for (const auto &[acid, salt] : { std::pair<double, double>{ 0.695, 1.142 }, { 1.231, 1.489 }, { 1.683, 1.756 } }) {
		const double si = saturation_index(reaction::potassium_sulfate_crystallization, point(acid, salt, 303.15), 303.15);
		MESSAGE("K2SO4 " << salt << " in H2SO4 " << acid << " mol/kg at 30 C: saturation index " << si);
		CHECK(std::abs(si) < 0.1);
	}
	const double kg = (1000.0 - 1.27 * 174.259 - 1.31 * 98.079) / 1000.0;
	const double si = saturation_index(reaction::potassium_sulfate_crystallization, point(1.31 / kg, 1.27 / kg, 298.15), 298.15);
	MESSAGE("K2SO4 at D'Ans's point at 25 C: saturation index " << si);
	CHECK(std::abs(si) < 0.1);
}

TEST_CASE("measured: copper sulfate's pentahydrate saturates sulfuric acid at Bell and Taber's and Foote's points at 25 C (Stage 321)") {
	// Linke 1958 (vol. I, p. 970): % by mass, here mol per kg of water (acid, then salt). Copper's interaction with the
	// bisulfate, beta0 alone, is calibrated on these (0.60): no one value takes all three within less (docs/DATA_SOURCES.md)
	using namespace builtin;
	const double kelvin = 298.15;
	for (const auto &[acid, salt] : { std::pair<double, double>{ 0.0, 1.419 }, { 1.490, 1.037 }, { 3.797, 0.541 }, { 6.250, 0.339 } }) {
		const CellState s = testing::settled(neutral({ { copper_ion, salt }, { sulfate_ion, acid + salt } }, hydrogen_ion), kelvin);
		const double si = saturation_index(reaction::pentahydrate_crystallization, s, kelvin);
		MESSAGE("CuSO4 " << salt << " in H2SO4 " << acid << " mol/kg: saturation index " << si);
		CHECK(std::abs(si) < 0.12);
	}
}


TEST_CASE("past the fits' range psi is taken at its edge: the mixed solution keeps Gibbs and Duhem at ionic strengths 20 and 40, and an acid salt's film stays supersaturated in potassium sulfate to the model's range (Stage 341)") {
	// (GAME_SPEC §10, The excess with temperature) psi's m^3 terms with the solvent made up toward I 10: one function
	// of the amounts, so sum n_i d ln a_i = 0 still; and Stage 297's film (K+, SO4 2-, HSO4-) dried from I 4 to the
	// range's edge, where psi(HSO4-, SO4 2-, K+) extrapolated read its potassium sulfate a tenth saturated
	using namespace builtin;
	const SpeciesId kinds[] = { water, hydrogen_ion, potassium_ion, sodium_ion, calcium_ion, chloride_ion, hydrogen_sulfate_ion, sulfate_ion };
	const double base[] = { 1.0 / 0.018015, 0.8, 0.6, 1.1, 0.05, 1.5, 0.4, 0.375 }; // mol
	for (const double thicker : { 5.0, 10.0 }) {
		const auto ln_a = [&](size_t moved, double by) {
			CellState state{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0,
				std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0) };
			for (size_t i = 0; i < std::size(kinds); ++i) {
				testing::put_amount(builtin_species(), state, kinds[i], quanta(base[i] * (i == 0 ? 1.0 / thicker : 1.0) * (i == moved ? 1.0 + by : 1.0)));
			}
			std::vector<double> out;
			for (const SpeciesId s : kinds) {
				out.push_back(std::log(activity(builtin_species(), state, s)));
			}
			return out;
		};
		for (size_t moved = 0; moved < std::size(kinds); ++moved) {
			const double delta = 1e-3;
			const std::vector<double> up = ln_a(moved, delta), down = ln_a(moved, -delta);
			double sum = 0.0, scale = 0.0;
			for (size_t i = 0; i < std::size(kinds); ++i) {
				const double n = base[i] * (i == 0 ? 1.0 / thicker : 1.0);
				sum += n * (up[i] - down[i]);
				scale += std::abs(n * (up[i] - down[i]));
			}
			INFO("water a " << thicker << "th, moving " << builtin_species().species(kinds[moved]).id << ": sum n d ln a " << sum << " of " << scale);
			CHECK(std::abs(sum) < 1e-5 * scale);
		}
	}
	const double k = 4.89e-8, so4 = 1.89e-8, hso4 = 1.11e-8;
	for (const double water_mol : { 5.0 * 1.88e-7, 2.0 * 1.88e-7, 1.88e-7 }) {
		CellState state{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0,
			std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0) };
		testing::put_amount(builtin_species(), state, water, quanta(water_mol));
		testing::put_amount(builtin_species(), state, potassium_ion, quanta(k));
		testing::put_amount(builtin_species(), state, sulfate_ion, quanta(so4));
		testing::put_amount(builtin_species(), state, hydrogen_sulfate_ion, quanta(hso4));
		bool defined = false;
		const double a = affinity(builtin_species(), state, builtin_reactions()[reaction::potassium_sulfate_crystallization].terms(), 293.15, defined);
		REQUIRE(defined);
		const double si = a / (GAS_CONSTANT * 293.15 * std::log(10.0));
		MESSAGE("the film at I " << ionic_strength(builtin_species(), state) << ": potassium sulfate's saturation index " << si);
		CHECK(si > 0.3);
	}
}
