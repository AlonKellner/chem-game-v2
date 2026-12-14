// The data files' formulas and equations (native/datagen/formula.hpp).
#include "chem/formula.hpp"

#include <doctest/doctest.h>

using chemdata::AtomCounts;

TEST_CASE("formula: groups, counts and hydrate parts add up (Stage 1)") {
	AtomCounts atoms;
	std::string why;
	REQUIRE(chemdata::parse_formula("Cu2CO3(OH)2", atoms, why));
	CHECK(atoms == AtomCounts{ { "Cu", 2 }, { "C", 1 }, { "O", 5 }, { "H", 2 } });
	REQUIRE(chemdata::parse_formula("CuSO4.5H2O", atoms, why));
	CHECK(atoms == AtomCounts{ { "Cu", 1 }, { "S", 1 }, { "O", 9 }, { "H", 10 } });
	REQUIRE(chemdata::parse_formula("Fe2(SO4)3", atoms, why));
	CHECK(atoms == AtomCounts{ { "Fe", 2 }, { "S", 3 }, { "O", 12 } });
	REQUIRE(chemdata::parse_formula("Ca(H2(PO4))2", atoms, why));
	CHECK(atoms == AtomCounts{ { "Ca", 1 }, { "H", 4 }, { "P", 2 }, { "O", 8 } });
}

TEST_CASE("formula: a malformed formula is refused with a reason (Stage 1)") {
	AtomCounts atoms;
	for (const char *bad : { "", "h2o", "H2O)", "(H2O", "H0", "H2O.", ".H2O", "H2 O", "2", "H1234567" }) {
		std::string why;
		CAPTURE(bad);
		CHECK_FALSE(chemdata::parse_formula(bad, atoms, why));
		CHECK_FALSE(why.empty());
	}
}

TEST_CASE("formula: an equation's terms carry their side as the sign (Stage 1)") {
	std::vector<chemdata::EquationTerm> terms;
	std::string why;
	REQUIRE(chemdata::parse_equation("Cu2CO3(OH)2(s) -> 2 CuO(s) + CO2(g) + H2O(g)", terms, why));
	REQUIRE(terms.size() == 4);
	CHECK(terms[0].species == "Cu2CO3(OH)2(s)");
	CHECK(terms[0].nu == -1);
	CHECK(terms[1].species == "CuO(s)");
	CHECK(terms[1].nu == 2);
	CHECK(terms[3].species == "H2O(g)");
	CHECK(terms[3].nu == 1);
	CHECK_FALSE(chemdata::parse_equation("H2O(l) = H2O(g)", terms, why));
	CHECK_FALSE(chemdata::parse_equation("H2O(l) -> H2O(g) -> H2O(s)", terms, why));
	CHECK_FALSE(chemdata::parse_equation("H2O(l) ->", terms, why));
}

TEST_CASE("formula: a species is named by its id, or by its formula and phase where one alone has them (Stage 470)") {
	chemdata::Names names;
	REQUIRE(names.add(0, "water", "H2O(l)"));
	REQUIRE(names.add(1, "steam", "H2O(g)"));
	REQUIRE(names.add(2, "ethanol", "C2H6O(l)"));
	REQUIRE(names.add(3, "dimethyl_ether", "C2H6O(l)"));
	CHECK_FALSE(names.add(4, "water", "D2O(l)")); // an id once
	CHECK_FALSE(names.add(4, "", "D2O(l)"));
	std::string why;
	CHECK(names.find("water", why) == 0);
	CHECK(names.find("H2O(l)", why) == 0);
	CHECK(names.find("H2O(g)", why) == 1);
	CHECK(names.find("ethanol", why) == 2);
	CHECK(names.find("dimethyl_ether", why) == 3);
	CHECK(why.empty());
	// a formula two species share names neither: the reason names both
	CHECK(names.find("C2H6O(l)", why) == -1);
	CHECK(why == "names 2 species (ethanol, dimethyl_ether): name one by its id");
	CHECK(names.find("H2O2(l)", why) == -1);
	CHECK(why == "is not in the species table");
	CHECK(names.find("D2O(l)", why) == -1); // a refused species left nothing behind
	REQUIRE(names.shared().size() == 1);
	CHECK(names.shared()[0] == std::vector<int>{ 2, 3 });

	// an equation's term may be an id
	std::vector<chemdata::EquationTerm> terms;
	REQUIRE(chemdata::parse_equation("dimethyl_ether + 3 O2(g) -> 2 carbon_dioxide + 3 H2O(g)", terms, why));
	REQUIRE(terms.size() == 4);
	CHECK(terms[0].species == "dimethyl_ether");
	CHECK(terms[0].nu == -1);
	CHECK(terms[2].species == "carbon_dioxide");
	CHECK(terms[2].nu == 2);
}
