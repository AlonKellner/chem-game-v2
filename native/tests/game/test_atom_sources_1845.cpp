// Which atom came from which molecule (Stage 1845, GAME_SPEC §13.24, docs/TDD_1845_ATOM_SOURCES.md): the rule over every reaction
// of data/reactions.json held to its table (native/tests/data/atom_sources.txt, each line read by its author, a model, not by a person), the cases it
// was made for, and AT1 with its self-test.
#include "lab/atom_sources.hpp"
#include "lab/tables.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

using lab::atoms::Side;
using lab::atoms::Sources;

Sources of(const std::string &equation) {
	return lab::atoms::sources_of(equation, lab::table_of(nullptr));
}

// "CO2[C: CaCO3; O: CaCO3]  H2O[H: 2/3 H2PO4-1, 1/3 OH-1; O: ...]": a side's letters and where their atoms come from
std::string said(const Side &side, const Side &other) {
	std::string out;
	int term = -1;
	for (const lab::atoms::Letter &l : side.letters) {
		out += l.term != term ? std::string(term < 0 ? "" : "]  ") + side.formulas[static_cast<size_t>(l.term)] + "[" : "; ";
		term = l.term;
		out += l.element + ":";
		for (size_t k = 0; k < l.shares.size(); ++k) {
			char share[16] = "";
			if (l.shares.size() > 1) {
				std::snprintf(share, sizeof share, " %.3f", l.shares[k].share);
			}
			out += (k > 0 ? "," : "") + std::string(share) + " " + other.formulas[static_cast<size_t>(l.shares[k].term)];
		}
	}
	return out + "]";
}

std::string came(const std::string &equation) {
	const Sources s = of(equation);
	return s.told ? said(s.right, s.left) : "nothing to tell";
}

} // namespace

TEST_CASE("atom sources: every reaction of the tables is read, its atoms each told once, as its table says (Stage 1845)") {
	const nlohmann::json reactions = nlohmann::json::parse(pupil::read("data/reactions.json")).at("reactions");
	std::ostringstream all;
	int told = 0, single = 0;
	for (const nlohmann::json &r : reactions) {
		std::string equation = r.at("equation");
		if (const size_t both = equation.find("<->"); both != std::string::npos) {
			equation.replace(both, 3, "->");
		}
		CAPTURE(equation);
		const Sources s = of(equation);
		REQUIRE(!s.left.letters.empty()); // (read, and balanced)
		CHECK(lab::atoms::check_AT1(s) == "");
		if (s.told) {
			++told;
			all << equation << "\n    " << said(s.right, s.left) << "\n";
		} else {
			CHECK(s.left.formulas.size() == 1);
			CHECK(s.right.formulas.size() == 1);
			++single;
		}
	}
	CHECK(told + single == static_cast<int>(reactions.size()));
	if (const char *to = std::getenv("ATOM_SOURCES_TO")) { // (the table made again, to be read)
		std::ofstream(to, std::ios::binary) << all.str();
	}
	// line by line, so that a change says which
	std::istringstream now(all.str()), was(pupil::read("native/tests/data/atom_sources.txt"));
	std::string a, b;
	while (std::getline(was, b)) {
		REQUIRE(std::getline(now, a));
		if (!b.empty() && b.back() == '\r') {
			b.pop_back();
		}
		CHECK(a == b);
	}
	CHECK_FALSE(std::getline(now, a));
}

TEST_CASE("atom sources: groups pass whole, a molecule keeps its own atoms, and an acid and a base each give one hydrogen of the water (Stage 1845)") {
	CHECK(came("HCl(aq) + NaOH(aq) -> NaCl(aq) + H2O(l)") == "NaCl[Na: NaOH; Cl: HCl]  H2O[H: 0.500 HCl, 0.500 NaOH; O: NaOH]");
	CHECK(came("CaCO3(s) + 2 HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)") == "CO2[C: CaCO3; O: CaCO3]  CaCl2[Ca: CaCO3; Cl: HCl]  H2O[H: HCl; O: CaCO3]");
	CHECK(came("AgNO3(aq) + NaCl(aq) -> AgCl(s) + NaNO3(aq)") == "AgCl[Ag: AgNO3; Cl: NaCl]  NaNO3[Na: NaCl; N: AgNO3; O: AgNO3]");
	CHECK(came("Na2CO3(aq) + H2SO4(aq) -> Na2SO4(aq) + CO2(g) + H2O(l)") == "Na2SO4[Na: Na2CO3; S: H2SO4; O: H2SO4]  CO2[C: Na2CO3; O: Na2CO3]  H2O[H: H2SO4; O: Na2CO3]");
	// an ion as a sign writes it, and a hydrate
	CHECK(came("NH4+(aq) + OH-(aq) -> NH3(aq) + H2O(l)") == "NH3[N: NH4+1; H: NH4+1]  H2O[H: 0.500 NH4+1, 0.500 OH-1; O: OH-1]");
	CHECK(came("CuSO4(s) + 5 H2O(l) -> CuSO4.5H2O(s)") == "CuSO4.5H2O[Cu: CuSO4; S: CuSO4; O: CuSO4; H: H2O; O: H2O]");
	// a dye keeps its own hydrogens: the one it gives up alone goes to the water
	CHECK(came("C20H14O4(aq) + OH-1(aq) -> C20H13O4-1(aq) + H2O(l)") == "C20H13O4-1[C: C20H14O4; H: C20H14O4; O: C20H14O4]  H2O[H: 0.500 C20H14O4, 0.500 OH-1; O: OH-1]");
	CHECK(came("C25H30N3OH(aq) + HCl(aq) -> C25H30N3Cl(aq) + H2O(l)") == "C25H30N3Cl[C: C25H30N3OH; H: C25H30N3OH; N: C25H30N3OH; Cl: HCl]  H2O[H: 0.500 C25H30N3OH, 0.500 HCl; O: C25H30N3OH]");
	// a phosphate keeps its hydrogen though its PO4 passed as a group
	CHECK(came("H2PO4-1(aq) + OH-1(aq) -> HPO4-2(aq) + H2O(l)") == "HPO4-2[H: H2PO4-1; P: H2PO4-1; O: H2PO4-1]  H2O[H: 0.500 H2PO4-1, 0.500 OH-1; O: OH-1]");
	// one in, one out; what does not balance or is no equation tells nothing
	CHECK(came("H2O(l) -> H2O(g)") == "nothing to tell");
	CHECK(came("CaCO3(s) + HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)") == "nothing to tell");
	CHECK(came("a process runs here: to find out") == "nothing to tell");
	CHECK(came("CaCO3(s) + 2 HCl(aq) -> ?") == "nothing to tell");
	CHECK(came("") == "nothing to tell");
}

TEST_CASE("atom sources: AT1 fires on a share lost, one of no term, one over the whole, and one side told otherwise than the other (Stage 1845)") {
	const Sources good = of("CaCO3(s) + 2 HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)");
	REQUIRE(good.told);
	CHECK(lab::atoms::check_AT1(good) == "");
	const auto fires = [&](const auto &wrong) {
		Sources s = good;
		wrong(s);
		return lab::atoms::check_AT1(s).starts_with("AT1");
	};
	CHECK(fires([](Sources &s) { s.right.letters[0].shares.clear(); }));
	CHECK(fires([](Sources &s) { s.right.letters[0].shares[0].term = 2; }));
	CHECK(fires([](Sources &s) { s.right.letters[0].shares[0].share = 1.5; }));
	CHECK(fires([](Sources &s) { s.right.letters[0].shares[0].share = 0.5; }));
	CHECK(fires([](Sources &s) { s.right.letters[0].shares[0].term = 1; })); // (the carbon said to be the acid's)
}
