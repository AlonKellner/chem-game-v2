// A species' structure as the data spells it (chem/smiles.hpp, GAME_SPEC §4.1).
#include "chem/smiles.hpp"

#include <doctest/doctest.h>

using chemdata::AtomCounts;
using chemdata::Molecule;

namespace {

struct Known {
	const char *smiles;
	AtomCounts atoms;
	int charge;
};

Molecule read(const char *smiles) {
	Molecule m;
	std::string why;
	CAPTURE(smiles);
	REQUIRE_MESSAGE(chemdata::parse_smiles(smiles, m, why), why);
	return m;
}

} // namespace

TEST_CASE("smiles: a structure holds its formula's atoms, its hydrogens by valence (Stage 470)") {
	const Known known[] = {
		{ "O", { { "O", 1 }, { "H", 2 } }, 0 },
		{ "N", { { "N", 1 }, { "H", 3 } }, 0 },
		{ "C", { { "C", 1 }, { "H", 4 } }, 0 },
		{ "CCO", { { "C", 2 }, { "H", 6 }, { "O", 1 } }, 0 }, // ethanol
		{ "COC", { { "C", 2 }, { "H", 6 }, { "O", 1 } }, 0 }, // dimethyl ether
		{ "CC(C)=O", { { "C", 3 }, { "H", 6 }, { "O", 1 } }, 0 }, // acetone
		{ "C1CCCCC1", { { "C", 6 }, { "H", 12 } }, 0 }, // cyclohexane
		{ "C%10CCCCC%10", { { "C", 6 }, { "H", 12 } }, 0 }, // a ring by a two-digit number
		{ "CCCCCCCCCCCC", { { "C", 12 }, { "H", 26 } }, 0 }, // dodecane
		{ "O=C=O", { { "C", 1 }, { "O", 2 } }, 0 },
		{ "C#N", { { "C", 1 }, { "H", 1 }, { "N", 1 } }, 0 },
		{ "N#N", { { "N", 2 } }, 0 },
		{ "CC(=O)O", { { "C", 2 }, { "H", 4 }, { "O", 2 } }, 0 }, // acetic acid
		{ "CC(=O)[O-]", { { "C", 2 }, { "H", 3 }, { "O", 2 } }, -1 }, // acetate
		{ "OS(=O)(=O)O", { { "H", 2 }, { "S", 1 }, { "O", 4 } }, 0 }, // sulfuric acid: sulfur's valence of six
		{ "OP(=O)(O)O", { { "H", 3 }, { "P", 1 }, { "O", 4 } }, 0 }, // phosphoric acid: phosphorus' of five
		{ "ClC(Cl)(Cl)Cl", { { "C", 1 }, { "Cl", 4 } }, 0 },
		{ "BrCCBr", { { "C", 2 }, { "H", 4 }, { "Br", 2 } }, 0 },
		{ "[Na+].[Cl-]", { { "Na", 1 }, { "Cl", 1 } }, 0 }, // a '.' joins nothing
		{ "[Cu+2]", { { "Cu", 1 } }, 2 },
		{ "[Fe+++]", { { "Fe", 1 } }, 3 },
		{ "[NH4+]", { { "N", 1 }, { "H", 4 } }, 1 },
		{ "[OH-]", { { "O", 1 }, { "H", 1 } }, -1 },
		{ "[2H]O[2H]", { { "O", 1 }, { "H", 2 } }, 0 }, // heavy water: an isotope is its element
		{ "c1ccccc1", { { "C", 6 }, { "H", 6 } }, 0 }, // benzene
		{ "C1=CC=CC=C1", { { "C", 6 }, { "H", 6 } }, 0 },
		{ "c1ccncc1", { { "C", 5 }, { "H", 5 }, { "N", 1 } }, 0 }, // pyridine
		{ "c1cc[nH]c1", { { "C", 4 }, { "H", 5 }, { "N", 1 } }, 0 }, // pyrrole
		{ "Cn1cccc1", { { "C", 5 }, { "H", 7 }, { "N", 1 } }, 0 }, // N-methylpyrrole: its nitrogen takes no hydrogen
		{ "c1ccoc1", { { "C", 4 }, { "H", 4 }, { "O", 1 } }, 0 }, // furan
		{ "c1ccsc1", { { "C", 4 }, { "H", 4 }, { "S", 1 } }, 0 }, // thiophene
		{ "c1ccc2ccccc2c1", { { "C", 10 }, { "H", 8 } }, 0 }, // naphthalene
		{ "c1ccccc1-c1ccccc1", { { "C", 12 }, { "H", 10 } }, 0 }, // biphenyl
		{ "C[C@H](N)C(=O)O", { { "C", 3 }, { "H", 7 }, { "N", 1 }, { "O", 2 } }, 0 }, // alanine
		{ "F/C=C/F", { { "C", 2 }, { "H", 2 }, { "F", 2 } }, 0 },
		// the indicators and the titrant the table holds (data/species.json's formulas)
		{ "O=C1OC(c2ccccc12)(c1ccc(O)cc1)c1ccc(O)cc1", { { "C", 20 }, { "H", 14 }, { "O", 4 } }, 0 }, // phenolphthalein
		{ "CN(C)c1ccc(cc1)C(=C1C=CC(=[N+](C)C)C=C1)c1ccc(cc1)N(C)C", { { "C", 25 }, { "H", 30 }, { "N", 3 } }, 1 }, // crystal violet
		{ "OC(=O)CN(CC(=O)O)CCN(CC(=O)O)CC(=O)O", { { "C", 10 }, { "H", 16 }, { "N", 2 }, { "O", 8 } }, 0 }, // EDTA
	};
	for (const Known &k : known) {
		const Molecule m = read(k.smiles);
		int charge = 99;
		CAPTURE(k.smiles);
		CHECK(chemdata::atom_counts(m, &charge) == k.atoms);
		CHECK(charge == k.charge);
	}
}

TEST_CASE("smiles: a malformed structure is refused with a reason (Stage 470)") {
	for (const char *bad : { "", "C(", "C)", "()", "C1CC", "C11", "C1C1", "[C", "[]", "[+]", "C==C", "=C", "C=", "C.", ".C", "C(=)C", "Xx", "Si", "Fe",
				 "[Zz+a]", "C%1", "1C", "C(C)(C)(C)(C)C", "C-1CC=1", "[C@@@H]", "[C:x]", "C C", "[N+2+]", "*" }) {
		Molecule m;
		std::string why;
		CAPTURE(bad);
		CHECK_FALSE(chemdata::parse_smiles(bad, m, why));
		CHECK_FALSE(why.empty());
	}
}

TEST_CASE("smiles: one constitution however it is written; isomers are different ones (Stage 470)") {
	const auto same = [](const char *a, const char *b) { return chemdata::same_constitution(read(a), read(b)); };
	// the same molecule written from another atom, with other ring numbers, aromatic or with its double bonds
	CHECK(same("CCO", "OCC"));
	CHECK(same("CCO", "C(O)C"));
	CHECK(same("CC(C)=O", "O=C(C)C"));
	CHECK(same("C1CCCCC1", "C2CCCCC2"));
	CHECK(same("c1ccccc1", "C1=CC=CC=C1"));
	CHECK(same("CC(=O)[O-]", "CC([O-])=O")); // two resonance forms
	CHECK(same("c1ccc2ccccc2c1", "c1cccc2ccccc12"));
	CHECK(same("OC(=O)CN(CC(=O)O)CCN(CC(=O)O)CC(=O)O", "C(CN(CC(O)=O)CC(O)=O)N(CC(O)=O)CC(O)=O"));
	// isomers: the same atoms joined another way
	CHECK_FALSE(same("CCO", "COC")); // ethanol, dimethyl ether
	CHECK_FALSE(same("CCCO", "CC(C)O")); // 1-propanol, 2-propanol
	CHECK_FALSE(same("CCCC", "CC(C)C")); // butane, isobutane
	CHECK_FALSE(same("C1=CC=CCC1", "C1=CCC=CC1")); // cyclohexa-1,3-diene, cyclohexa-1,4-diene
	CHECK_FALSE(same("Cc1ccccc1C", "Cc1cccc(C)c1")); // o-xylene, m-xylene
	CHECK_FALSE(same("Cc1cccc(C)c1", "Cc1ccc(C)cc1")); // m-xylene, p-xylene
	CHECK_FALSE(same("CC(=O)O", "COC=O")); // acetic acid, methyl formate
	CHECK_FALSE(same("CC(=O)O", "CC(=O)[O-]")); // an acid and its ion
	CHECK_FALSE(same("O", "[2H]O[2H]")); // water, heavy water
	CHECK_FALSE(same("C1CCCCC1", "CC1CCCC1")); // cyclohexane, methylcyclopentane
	// stereoisomers are one constitution: a form tells them apart
	CHECK(same("C[C@H](N)C(=O)O", "C[C@@H](N)C(=O)O"));
	CHECK(same("F/C=C/F", "F/C=C\\F"));
}
