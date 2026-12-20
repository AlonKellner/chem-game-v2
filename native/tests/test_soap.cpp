// Soap (Stage 605, T-SEP-13 part 5): sodium dodecyl sulfate, a detergent, held to its sources at their own conditions
// (docs/DATA_SOURCES.md, "Sodium dodecyl sulfate (Stage 605)"): it dissolves to its measured solubility; then its laws at
// an oil's boundary (chem/emulsion.hpp).
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/emulsion.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <vector>

using namespace chem;

namespace {

constexpr double WATER_G = 18.015;
constexpr double SALT_G = 288.38;

int64_t quanta(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a.quanta;
}

// a kilogram of water and `m` mol of the salt, as its ions
CellState soapy(double m) {
	const auto n = static_cast<size_t>(builtin_species().species_count());
	CellState c{ std::vector<int64_t>(n, 0), 0, std::vector<int64_t>(n, 0) };
	c.amount[static_cast<size_t>(builtin::water.index)] = quanta(1000.0 / WATER_G);
	c.amount[static_cast<size_t>(builtin::sodium_ion.index)] = quanta(m);
	c.amount[static_cast<size_t>(builtin::dodecyl_sulfate_ion.index)] = quanta(m);
	return c;
}

// the molality at which f rises through nought
template <typename F>
double root(double lo, double hi, const F &f) {
	for (int i = 0; i < 60; ++i) {
		const double mid = 0.5 * (lo + hi);
		(f(mid) < 0.0 ? lo : hi) = mid;
	}
	return 0.5 * (lo + hi);
}

// water at `kelvin` with `soap` mol/m^3 of sodium dodecyl sulfate and `salt` of sodium chloride, as a film reads it
emulsion::Film water(double soap, double salt, double kelvin = 298.15) {
	const SpeciesTable &t = builtin_species();
	emulsion::Film f;
	for (const IonDef &ion : t.solution().ions) {
		if (ion.name == "C12H25SO4-1") {
			f.soap = ion.soap;
		}
	}
	REQUIRE(f.soap.cmc > 0.0);
	f.soap_mol_m3 = soap;
	f.counter_mol_m3 = soap + salt;
	f.strength_mol_m3 = soap + salt;
	f.kelvin = kelvin;
	f.dielectric = solvent_dielectric(t, kelvin);
	return f;
}

// its crystal's affinity to grow, over RT
double growing(double m, double kelvin) {
	bool defined = false;
	const double a = affinity(builtin_species(), testing::settled(soapy(m), kelvin), builtin_reactions()[builtin::reaction::sodium_dodecyl_sulfate_crystallization].terms(), kelvin, defined);
	REQUIRE(defined);
	return a / (GAS_CONSTANT * kelvin);
}

} // namespace

TEST_CASE("measured: sodium dodecyl sulfate saturates water at 15 g in 100 mL at 20 C (Stage 605)") {
	// ICSC 0502 (ILO and WHO, 2008): "Solubility in water, g/100ml at 20 C: 15"; the Merck Index's "1 g dissolves in 10 mL
	// water" (as PubChem gives it). Its entropy in water is set from it (docs/DATA_SOURCES.md): within a tenth
	const double kelvin = 293.15, measured = 15.0 / 100.0 / (SALT_G * 1e-3); // mol/kg
	const double m = root(0.05, 3.0, [&](double x) { return growing(x, kelvin); });
	MESSAGE("20 C: " << m << " mol/kg against " << measured << " (" << 100.0 * (m / measured - 1.0) << " %)");
	CHECK(std::abs(m / measured - 1.0) < 0.1);
}

TEST_CASE("measured: sodium dodecyl sulfate's critical micelle concentration is NSRDS-NBS 36's, with salt and with temperature (Stage 605)") {
	// Mukerjee and Mysels 1971 (NSRDS-NBS 36), SDS's table: 8.2 mM at 25 C (Elworthy and Mysels 1966, AA); with NaCl at 25
	// C, Williams, Phillips and Mysels 1955 (BA): 3.132 mM at 0.03 M, 1.491 at 0.100; Mysels 1965: 0.90 at 0.2 M; by
	// temperature, Flockhart 1961 (BA): 8.43, 8.25, 8.16, 8.23, 8.39, 8.60 mM at 15, 20, 25, 30, 35, 40 C
	CHECK(emulsion::cmc_mol_m3(water(20.0, 0.0)) == doctest::Approx(8.2).epsilon(1e-9));
	const struct {
		double salt, cmc;
	} salted[] = { { 30.0, 3.132 }, { 100.0, 1.491 }, { 200.0, 0.90 } };
	for (const auto &r : salted) {
		const double c = emulsion::cmc_mol_m3(water(20.0, r.salt));
		MESSAGE(r.salt << " mM NaCl: " << c << " mM against " << r.cmc);
		CHECK(std::abs(c / r.cmc - 1.0) < 0.04);
	}
	const double flockhart[] = { 8.43, 8.25, 8.16, 8.23, 8.39, 8.60 };
	for (int i = 0; i < 6; ++i) {
		const double celsius = 15.0 + 5.0 * i, c = emulsion::cmc_mol_m3(water(20.0, 0.0, celsius + 273.15)) / 8.2 * 8.16;
		MESSAGE(celsius << " C: " << c << " mM against " << flockhart[i]);
		CHECK(std::abs(c / flockhart[i] - 1.0) < 0.01);
	}
}

TEST_CASE("measured: sodium dodecyl sulfate lowers cyclohexane's tension against water to Verhoeckx's 2.4 mN/m in 0.3 M salt, and to some 5 to 11 with none (Stage 605)") {
	// Verhoeckx, de Bruyn and Overbeek 1987 (J. Colloid Interface Sci. 119, 409), spinning drop at 25 C: 2.42 mN/m above
	// the CMC in 0.30 M NaCl (Fig. 9's caption; the constant fitted to it, from Rehfeld's clean 50 mN/m, which the game's
	// Fowkes gives); with no salt their Fig. 2 reads some 5 mN/m at the CMC, by eye (low confidence)
	const double clean = 0.0503; // N/m: Fowkes' for cyclohexane and water, the game's
	const double salted = clean - emulsion::lowered(water(1.0, 300.0));
	MESSAGE("0.3 M NaCl, past its CMC: " << salted * 1e3 << " mN/m");
	CHECK(std::abs(salted * 1e3 - 2.42) < 0.3);
	const double alone = clean - emulsion::lowered(water(20.0, 0.0));
	MESSAGE("no salt, past its CMC: " << alone * 1e3 << " mN/m");
	CHECK(alone * 1e3 > 3.0);
	CHECK(alone * 1e3 < 15.0);
	// under its CMC less of it lowers it less
	CHECK(emulsion::lowered(water(1.0, 0.0)) < emulsion::lowered(water(4.0, 0.0)));
	CHECK(emulsion::lowered(water(8.2, 0.0)) == doctest::Approx(emulsion::lowered(water(30.0, 0.0))));
}

TEST_CASE("measured: an oil drop held by sodium dodecyl sulfate stands at Urbina-Villalba's zeta potential, -78.6 mV with 7.5 mM at an ionic strength of 10 mM (Stage 605)") {
	// Urbina-Villalba, Di Scipio and Garcia-Valera 2013 (arXiv:1401.1088): hexadecane and tetrachloroethylene drops; the
	// share of the soap that keeps its charge fitted to it, the potential taken at the surface (Grahame's)
	const emulsion::Film f = water(7.5, 2.5);
	const double sigma = f.soap.charged * FARADAY * f.soap.excess * emulsion::covered(f);
	const double kt = 1.380649e-23 * 298.15, e = 1.602176634e-19, eps = f.dielectric * 8.8541878128e-12, n = 10.0 * 6.02214076e23;
	const double psi = 2.0 * kt / e * std::asinh(sigma / std::sqrt(8.0 * eps * kt * n));
	MESSAGE("its potential: " << psi * 1e3 << " mV");
	CHECK(std::abs(psi * 1e3 - 78.6) < 1.0);
}

TEST_CASE("measured: drops held by sodium dodecyl sulfate stay apart in 0.1 M salt and merge in 0.3 M, Krebs, Schroen and Boom's (Stage 605)") {
	// Krebs, Schroen and Boom 2012 (Soft Matter 8, 10650), hexadecane drops colliding in a chip: stable at 0.1 M NaCl,
	// unstable at 0.3 M "consistent with DLVO" (the abstract); DLVO here, nothing fitted to it
	for (const double radius : { 5e-6, 50e-6 }) {
		const emulsion::Barrier kept = emulsion::barrier(water(8.0, 100.0), radius), merged = emulsion::barrier(water(8.0, 300.0), radius);
		MESSAGE(radius * 1e6 << " um: " << kept.energy_kt << " kT at 0.1 M, " << merged.energy_kt << " at 0.3 M");
		CHECK(kept.energy_kt > 100.0);
		CHECK(merged.energy_kt <= 0.0);
		CHECK(emulsion::holds_pa(water(8.0, 300.0), 2.0 * radius) == 0.0);
	}
}

TEST_CASE("measured: a cream held by sodium dodecyl sulfate stands 0.2 Pa m over its drops' radius, the middle of what Kruglyakov's and Tcholakova's measured (Stage 605)") {
	// Whitby and Wanless 2016 (Materials 9, 626), 4.4: "the scaled value of the critical pressure for surfactant and
	// protein-stabilised emulsions ranges between 0.1 and 0.3 Pa m" (Tcholakova, Denkov and Lips 2008); HOLDS_M fitted to
	// its middle at 1 % of the soap (34.7 mM) and no salt
	for (const double radius : { 2e-6, 10e-6, 50e-6 }) {
		const double scaled = emulsion::holds_pa(water(34.7, 0.0), 2.0 * radius) * radius;
		MESSAGE(radius * 1e6 << " um: " << scaled << " Pa m");
		CHECK(std::abs(scaled - 0.2) < 0.02);
	}
	// less soap, less charge: under a tenth of its CMC it holds less
	CHECK(emulsion::holds_pa(water(0.5, 0.0), 20e-6) < emulsion::holds_pa(water(34.7, 0.0), 20e-6));
}

TEST_CASE("measured: sodium dodecyl sulfate's ion takes Vass's volume in water and Warren, Shin and Stone's diffusion (Stage 605)") {
	// Vass, Torok, Jakli and Berecz 1988: 4.1472e-22 cm3 a molecule in micelles at 25 C (249.75 cm3/mol); Warren, Shin and
	// Stone 2019, Table 1: the monomer's 0.57e-9 m2/s
	const SpeciesTable &t = builtin_species();
	const double v = partial_molar_volume(t, soapy(0.05), builtin::dodecyl_sulfate_ion, 298.15) * 1e6;
	MESSAGE("its volume at 0.05 mol/kg: " << v << " cm3/mol");
	CHECK(std::abs(v - 4.1472e-22 * 6.02214076e23) < 1.0);
	const IonCount ion = t.species(builtin::dodecyl_sulfate_ion).ions[0];
	CHECK(ion_diffusion(t, static_cast<size_t>(ion.ion), 298.15) == doctest::Approx(0.57e-9).epsilon(1e-3));
}
