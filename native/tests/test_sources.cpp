// Every value fetched from a source, held to it (docs/DATA_SOURCES.md): the table the build embeds read back against
// the cited rows, typed here apart from data/, and what follows from them against what was measured apart.
#include "chem/builtin_ids.hpp"
#include "chem/quantity.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <iterator>
#include <string>

using namespace chem;

namespace {

bool near(double a, double b, double rel) {
	return b != 0.0 && std::abs(a / b - 1.0) < rel;
}

// IUPAC's abridged standard atomic weights (CIAAW), g/mol
constexpr double H = 1.008, C = 12.011, N = 14.007, O = 15.999, SI = 28.085, S = 32.06, CU = 63.546, NA = 22.990, NI = 58.693;
constexpr double CL = 35.45, K = 39.098, P = 30.974, BR = 79.904; // (Stage 64)
constexpr double CA = 40.078, MG = 24.305, BA = 137.33, AG = 107.87, FE = 55.845, ZN = 65.38, AL = 26.982, CO = 58.933; // (Stage 76)
constexpr double MN = 54.938; // (Stage 911)
constexpr double HG = 200.59; // (mercury: a look at metals)
constexpr double HE = 4.0026; // (Stage 780)

double grams_per_mol(SpeciesId s) {
	return static_cast<double>(builtin_species().molar_mass_ug(s)) / 1e6;
}

// a reaction's standard Gibbs energy at 25 C from the table, J/mol
double gibbs(const Reaction &r) {
	double g = 0.0;
	for (const Term &t : r.terms()) {
		const SpeciesDef &d = builtin_species().species(t.species);
		g += t.nu * (d.hf - 298.15 * d.s0);
	}
	return g;
}

} // namespace

TEST_CASE("sources: every species' thermodynamic row is the one cited (NIST, CODATA, Chase, Atkins, NBS, Kiseleva, ISO 3585, NETZSCH) (Stage 23)") {
	const struct {
		SpeciesId id;
		double hf_kj, s0, cp;
	} rows[] = {
		{ builtin::water, -285.830, 69.95, 75.375 }, // NIST: CODATA; Chase's fit
		{ builtin::steam, -241.826, 188.835, 33.590 },
		{ builtin::carbon_dioxide, -393.51, 213.785, 37.130 },
		{ builtin::nitrogen, 0.0, 191.609, 29.124 },
		{ builtin::oxygen, 0.0, 205.152, 29.383 },
		{ builtin::copper_oxide, -156.06, 42.59, 42.246 }, // NIST: Chase
		{ builtin::copper_sulfate, -771.4, 109.2, 98.531 }, // NIST: CODATA; Chase's Cp
		{ builtin::malachite, -1053.95, 166.3, 154.3 }, // Richardson and Brown 1974; Kiseleva et al. 1992
		{ builtin::glass, -910.86, 41.46, 48.066 }, // quartz (Chase), a stand-in; Cp: ISO 3585's 0.8 J/g/K
		{ builtin::potassium_chlorate, -397.73, 143.1, 100.25 }, // (Stage 911) the NBS tables, p. 2-331
		{ builtin::manganese_dioxide, -520.03, 53.05, 54.14 }, // p. 2-191
		{ builtin::kaolinite, -4119.0, 200.4, 243.37 }, // (Stage 1166) Robie and Hemingway (1995), USGS Bulletin 2131
		{ builtin::potassium_perchlorate, -432.75, 151.0, 112.38 }, // (Stage 1037) p. 2-331
		{ builtin::quartz, -910.86, 41.46, 44.58 }, // (Stage 727) alpha-quartz (Chase 1998): Cp and S from the Shomate fit at 298.15 K
		// (Stage 800) Goldberg and Parker 1985 (J. Res. NBS 90, 341), Table 10; the ions' Cp on the model's footing, less
		// 216.35 z J/K: HSO3- -2 + 216.35, SO3 2- -264 + 2 x 216.35
		{ builtin::sulfur, 0.0, 32.054, 22.686 },
		{ builtin::hematite, -826.2, 87.4, 104.05 }, // (Stage 1177) Robie and Hemingway (1995), USGS Bulletin 2131
		{ builtin::sulfur_dioxide, -296.81, 248.223, 39.842 },
		{ builtin::sulfur_dioxide_aq, -323.78, 159.48, 195.0 },
		{ builtin::bisulfite_ion, -627.41, 134.17, -2.0 + 216.35 },
		{ builtin::sulfite_ion, -631.06, -15.40, -264.0 + 2.0 * 216.35 },
		{ builtin::copper_sulfate_pentahydrate, -2279.7, 300.4, 280.0 }, // Atkins (NBS 1982 rounded)
		{ builtin::copper_sulfate_trihydrate, -1684.31, 221.3, 205.0 }, // NBS 1982, p. 2-156
		{ builtin::copper_sulfate_monohydrate, -1085.83, 146.0, 134.0 },
		{ builtin::lead_ion, -1.7, 10.5, -485.8368 }, // (Stage 827) NBS 1982, p. 2-119; OBIGT's Cp -12.7 cal less 216.35 x 2
		{ builtin::iodate_ion, -221.3, 118.4, 148.5692 }, // NBS 1982, p. 2-52; OBIGT's -16.2 cal and 216.35
		{ builtin::iodic_acid_aq, -211.3, 167.37, 87.0 }, // (Stage 1594) p. 2-53; S by the tables' free energies; Cp: Swenson and Woolley's
		{ builtin::hydrogen_tartrate_ion, -0.93, 80.4668, 414.07 }, // Goldberg et al. 2002, Table 7.63, from tartrate's nought
		{ builtin::tartaric_acid_aq, -4.12, 127.8909, 344.72 },
		// Atkins's SO4 2-(aq); Cp its ions' sum (Stage 64: H+ on the ions' footing; NBS's -293, where it was the pure
		// liquid acid's 138.9, a stand-in)
		{ builtin::sulfuric_acid_aq, -909.27, 20.1, -293.8 },
		{ builtin::copper_sulfate_aq, -843.165, -75.626, 15.09 }, // fitted to the CRC's solubility (Stage 19; Stage 341: with the activities' own temperature terms)
		{ builtin::latex, 0.0, 0.0, 130.1 }, // NETZSCH's 1.91 J/g/K
		{ builtin::sodium_hydroxide_aq, -470.114, 48.1, -102.1 }, // NBS 1982, p. 2-299, NaOH "ai" (Stage 43)
		{ builtin::sodium_sulfate_aq, -1389.51, 138.1, -201.0 }, // NBS 1982, p. 2-307, Na2SO4 "ai"
		// Puigdomenech and Taxen 2000, SKB TR-00-13, Table 2: dG -359.92, S 87.0 and its Cp equation at 25 C;
		// dH with CODATA's elements (Stage 44: JANAF 1966's row makes it more stable than CuO and water, as no
		// solubility measured does)
		{ builtin::copper_hydroxide, -443.99, 87.0, 87.85 },
		// NBS 1982, p. 2-167, NiSO4 "ai" (Stage 47); NBS gives no heat capacity: CuSO4(aq)'s, a stand-in
		{ builtin::nickel_sulfate_aq, -963.2, -108.8, 15.09 },
		// NIST's polystyrene foam correlation near 293 K, 1.17 J/g/K, the styrene unit (Stage 52); a wall's formation terms 0
		{ builtin::polystyrene_foam, 0.0, 0.0, 121.86 },
	};
	for (const auto &row : rows) {
		const SpeciesDef &d = builtin_species().species(row.id);
		CAPTURE(d.id);
		REQUIRE(d.has_thermo);
		CHECK(std::abs(d.hf - row.hf_kj * 1000.0) < 1e-6);
		CHECK(std::abs(d.s0 - row.s0) < 1e-9);
		CHECK(std::abs(d.cp - row.cp) < 1e-9);
	}
	// the Shomate fits' and ISO 3585's figures behind two of them
	CHECK(near(0.8 * (SI + 2 * O), 48.066, 1e-4)); // glass: 0.8 J/g/K times SiO2's molar mass
	CHECK(near(1.91 * (5 * C + 8 * H), 130.1, 1e-3)); // latex: the isoprene unit
	CHECK(near(1.17 * (8 * C + 8 * H), 121.86, 1e-4)); // polystyrene foam: the styrene unit
	{
		// (Stage 727) alpha-quartz's Shomate fit (Chase 1998, 298-847 K) at 298.15 K: Cp and S
		const double q = 298.15 / 1000.0;
		CHECK(near(-6.076591 + 251.6755 * q - 324.7964 * q * q + 168.5604 * q * q * q + 0.002548 / (q * q), 44.58, 1e-3));
		CHECK(near(-6.076591 * std::log(q) + 251.6755 * q - 324.7964 * q * q / 2.0 + 168.5604 * q * q * q / 3.0 - 0.002548 / (2.0 * q * q) - 27.96962, 41.46, 1e-3));
	}
	const double t = 298.15 / 1000.0; // water's liquid fit (Chase 1998, 298-500 K)
	CHECK(near(-203.6060 + 1523.290 * t - 3196.413 * t * t + 2474.455 * t * t * t + 3.855326 / (t * t), 75.375, 1e-4));
}

TEST_CASE("sources: molar masses are IUPAC's atomic weights, and molar volumes the cited densities (Stage 23)") {
	const struct {
		SpeciesId id;
		double grams, density; // g/cm^3; 0: none
	} rows[] = {
		{ builtin::water, 2 * H + O, 0.997048 }, // IAPWS-95 at 25 C (NIST)
		{ builtin::copper_sulfate, CU + S + 4 * O, 3.603 }, // Merck 102791
		{ builtin::copper_oxide, CU + O, 6.315 }, // medium confidence
		{ builtin::malachite, 2 * CU + C + 5 * O + 2 * H, 3.8 }, // the middle of 3.6-4.0
		{ builtin::copper_sulfate_pentahydrate, CU + S + 4 * O + 5 * (2 * H + O), 2.286 }, // CRC 92nd ed.
		{ builtin::copper_sulfate_trihydrate, CU + S + 4 * O + 3 * (2 * H + O), 2.663 }, // synthetic bonattite
		{ builtin::copper_sulfate_monohydrate, CU + S + 4 * O + (2 * H + O), 3.382 }, // its structure at 100 K
		{ builtin::carbon_dioxide, C + 2 * O, 0.0 },
		{ builtin::nitrogen, 2 * N, 0.0 },
		{ builtin::sodium_hydroxide_aq, NA + O + H, 0.0 }, // Stage 43
		{ builtin::sodium_sulfate_aq, 2 * NA + S + 4 * O, 0.0 },
		{ builtin::nickel_sulfate_aq, NI + S + 4 * O, 0.0 }, // Stage 47
		{ builtin::copper_hydroxide, CU + 2 * O + 2 * H, 3.93 }, // spertiniite, measured: Handbook of Mineralogy (Stage 44)
		// (Stage 64) the CRC Handbook's densities (PubChem), the decahydrate's the Merck Index's, KHP's its crystal's cell
		{ builtin::sodium_chloride, NA + CL, 2.17 },
		{ builtin::potassium_chloride, K + CL, 1.988 },
		{ builtin::ammonium_chloride, N + 4 * H + CL, 1.519 },
		{ builtin::sodium_bicarbonate, NA + H + C + 3 * O, 2.20 },
		{ builtin::sodium_carbonate, 2 * NA + C + 3 * O, 2.54 },
		{ builtin::sodium_carbonate_decahydrate, 2 * NA + C + 3 * O + 10 * (2 * H + O), 1.46 },
		{ builtin::sodium_acetate, 2 * C + 3 * H + 2 * O + NA, 1.528 },
		{ builtin::potassium_hydrogen_phthalate, K + 8 * C + 5 * H + 4 * O, 1.644 }, // COD 1511782 (Riley et al. 2013), 296 K
		{ builtin::phosphoric_acid_aq, 3 * H + P + 4 * O, 0.0 },
		{ builtin::bromothymol_blue_ion, 27 * C + 27 * H + 2 * BR + 5 * O + S, 0.0 },
		// (Stage 76) the CRC Handbook's densities (PubChem; Ag2O, Zn(OH)2 and Co(OH)2 as Wikipedia gives the CRC's), calcite's its
		// specific gravity
		{ builtin::silver_chloride, AG + CL, 5.56 },
		{ builtin::silver_oxide, 2 * AG + O, 7.14 },
		{ builtin::barium_sulfate, BA + S + 4 * O, 4.49 },
		{ builtin::potassium_chlorate, K + CL + 3 * O, 2.346 }, // (Stage 911) its cell at 296 K (COD 3000226)
		{ builtin::manganese_dioxide, MN + 2 * O, 5.195 }, // pyrolusite's (COD 2105790)
		{ builtin::kaolinite, 2 * AL + 2 * SI + 9 * O + 4 * H, 2.63 }, // (Stage 1166) the Handbook of Mineralogy's D(calc.); D(meas.) 2.61 to 2.68
		{ builtin::potassium_perchlorate, K + CL + 4 * O, 2.546 }, // (Stage 1037) its cell, 361.4 A^3 (COD 1010611)
		{ builtin::quartz, SI + 2 * O, 2.65 }, // (Stage 727) the Handbook of Mineralogy's D(meas.)
		{ builtin::sulfur, S, 2.07 }, // (Stage 800) the Handbook of Mineralogy's D(meas.), alpha (rhombic) sulfur
		{ builtin::hematite, 2 * FE + 3 * O, 5.275 }, // (Stage 1177) Robie and Hemingway (1995): 30.27 cm3/mol
		{ builtin::sulfur_dioxide, S + 2 * O, 0.0 },
		{ builtin::sulfur_dioxide_aq, S + 2 * O, 0.0 },
		{ builtin::bisulfite_ion, H + S + 3 * O, 0.0 },
		{ builtin::sulfite_ion, S + 3 * O, 0.0 },
		{ builtin::barium_carbonate, BA + C + 3 * O, 4.43 },
		{ builtin::calcium_carbonate, CA + C + 3 * O, 2.71 },
		{ builtin::gypsum, CA + S + 4 * O + 2 * (2 * H + O), 2.32 },
		{ builtin::calcium_hydroxide, CA + 2 * (O + H), 2.24 },
		{ builtin::magnesium_hydroxide, MG + 2 * (O + H), 2.36 },
		{ builtin::iron_ii_hydroxide, FE + 2 * (O + H), 3.4 },
		{ builtin::iron_iii_hydroxide, FE + 3 * (O + H), 3.65 },
		{ builtin::zinc_hydroxide, ZN + 2 * (O + H), 3.053 },
		{ builtin::aluminium_hydroxide, AL + 3 * (O + H), 2.42 },
		{ builtin::cobalt_hydroxide, CO + 2 * (O + H), 3.597 },
		{ builtin::mercury, HG, 13.53359 }, // Holman and ten Seldam 1994, Table 7, at 25 C (Stage 99; it was the CRC Handbook's 13.534)
		{ builtin::helium, HE, 0.0 }, // (Stage 780)
	};
	for (const auto &row : rows) {
		const SpeciesDef &d = builtin_species().species(row.id);
		CAPTURE(d.id);
		CHECK(near(grams_per_mol(row.id), row.grams, 1e-9));
		if (row.density > 0.0) {
			CHECK(near(d.molar_volume, row.grams / row.density * 1e-6, 1e-9));
		}
	}
	CHECK(near(grams_per_mol(builtin::water), 18.015, 1e-5));
	CHECK(near(grams_per_mol(builtin::copper_sulfate_pentahydrate), 249.677, 1e-5));
}

TEST_CASE("sources: the 10 % solutions of copper sulfate and sulfuric acid are as dense at 20 C as measured (Stage 23; Stage 427: by volumes that mix)") {
	// Engineering Toolbox (low confidence): CuSO4 10 % 1.107, H2SO4 10 % 1.0661 g/cm^3 at 20 C. Stage 23 fitted each a
	// constant apparent molar volume to them (2.7 and 35.7 cm^3/mol); since Stage 427 a salt's volume is its ions' at
	// infinite dilution and Pitzer's volume terms (Krumgalz, Pogorelsky and Pitzer 1996). Sulfuric acid at this
	// strength is mostly H+ and HSO4- (its second step a quarter or so, and no H+/SO4 or H+/HSO4 volume terms: GAME_SPEC
	// §20), so it is held as its first step alone
	const SpeciesTable &t = builtin_species();
	const auto density = [&](std::initializer_list<std::pair<SpeciesId, double>> solutes) {
		const auto n = static_cast<size_t>(t.species_count());
		CellState c{ std::vector<int64_t>(n, 0), 0, std::vector<int64_t>(n, 0) };
		bool ok = false;
		c.amount[static_cast<size_t>(builtin::water.index)] = amount_from_mol(90.0 / 18.015, ok).quanta;
		for (const auto &[s, mol] : solutes) {
			put_amount(t, c, s, amount_from_mol(mol, ok).quanta);
		}
		double d = 0.0;
		REQUIRE(liquid_density(t, c, 293.15, d));
		return d * 1e-3; // g/cm^3
	};
	const double cu = 10.0 / (CU + S + 4 * O), acid = 10.0 / (2 * H + S + 4 * O);
	CHECK(std::abs(density({ { builtin::copper_sulfate_aq, cu } }) - 1.107) < 1e-3);
	CHECK(std::abs(density({ { builtin::hydrogen_ion, acid }, { builtin::hydrogen_sulfate_ion, acid } }) - 1.0661) < 2e-3);
}

TEST_CASE("sources: the hydrates' dissociation pressures at 25 C follow from the table, as NBS's free energies give them and near Cotti's measurement (Stage 23)") {
	// p = e^(-dG / (nu R T)) bar, nu waters of steam. NBS 1982's free energies give 7.80, 5.14 and 0.0104 torr;
	// Cotti et al. 2024 measured 10 and 6 mbar for the first two
	const double torr = 750.0617, mbar = 1000.0;
	const struct {
		int reaction;
		double waters, nbs_torr, measured_mbar, to_nbs, to_measured;
	} rows[] = {
		{ builtin::reaction::pentahydrate_dehydration, 2.0, 7.80, 10.0, 0.02, 0.05 },
		{ builtin::reaction::trihydrate_dehydration, 2.0, 5.14, 6.0, 0.02, 0.2 },
		{ builtin::reaction::monohydrate_dehydration, 1.0, 0.0104, 0.0, 0.25, 0.0 }, // the table keeps CODATA's anhydrous salt
	};
	for (const auto &row : rows) {
		CAPTURE(row.nbs_torr);
		const double bar = std::exp(-gibbs(builtin_reactions()[static_cast<size_t>(row.reaction)]) / (row.waters * GAS_CONSTANT * 298.15));
		CHECK(near(bar * torr, row.nbs_torr, row.to_nbs));
		if (row.measured_mbar > 0.0) {
			CHECK(near(bar * mbar, row.measured_mbar, row.to_measured));
		}
		MESSAGE((bar * torr) << " torr, " << (bar * mbar) << " mbar");
	}
}

TEST_CASE("sources: malachite's activation energy lies in Seguin's range, and the constants are CODATA 2018's (Stage 23)") {
	const double ea = builtin_reactions()[static_cast<size_t>(builtin::reaction::malachite_decomposition)].kinetics().activation;
	CHECK(ea >= 131e3);
	CHECK(ea <= 159e3);
	CHECK(GAS_CONSTANT == 8.314462618);
	CHECK(P_ATMOSPHERE == 101325.0);
}

TEST_CASE("sources: each ion's data is its formula units' split exactly, the hydrogen ion's at nought (Stage 63)") {
	// the ions' formation enthalpies, entropies, heat capacities and apparent molar volumes are the retired formula
	// units' (each cited above) split by the convention that H+(aq) has none: so every solution keeps its energy,
	// its entropy, its volume and so its solubility (docs/TDD_63_IONS.md). (Stage 64) But for its heat capacity:
	// -216.35 J/K mol, the shift every ion's has from NBS's (216.35 a unit of charge), so water's ionisation keeps
	// NBS's -223.8; and every retired unit's row is its ions' sum
	const SpeciesTable &t = builtin_species();
	const SpeciesDef &h = t.species(builtin::hydrogen_ion);
	CHECK(h.hf == 0.0);
	CHECK(h.s0 == 0.0);
	CHECK(h.cp == -216.35);
	CHECK(h.molar_volume == 0.0);
	int retired = 0;
	for (int k = 0; k < t.species_count(); ++k) {
		const SpeciesDef &unit = t.species(SpeciesId{ k });
		if (!unit.retired) {
			continue;
		}
		++retired;
		CAPTURE(unit.id);
		double hf = 0.0, s0 = 0.0, cp = 0.0, volume = 0.0;
		for (const auto &[ion, count] : t.as_species(SpeciesId{ k })) {
			const SpeciesDef &d = t.species(ion);
			hf += count * d.hf;
			s0 += count * d.s0;
			cp += count * d.cp;
			volume += count * d.molar_volume;
		}
		CHECK(hf == doctest::Approx(unit.hf).epsilon(1e-9));
		CHECK(s0 == doctest::Approx(unit.s0).epsilon(1e-9));
		CHECK(cp == doctest::Approx(unit.cp).epsilon(1e-9));
		CHECK(volume == doctest::Approx(unit.molar_volume).epsilon(1e-9));
	}
	// as many as data/species.json marks retired (Stage 118: counted there, not written here, so two stages retiring
	// units both merge): none of them left out of the table
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/species.json");
	REQUIRE(in.good());
	const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	int marked = 0;
	for (size_t at = text.find("\"retired\": true"); at != std::string::npos; at = text.find("\"retired\": true", at + 1)) {
		++marked;
	}
	CHECK(marked > 0);
	CHECK(retired == marked);
}
