// A substance's structure picture (GAME_SPEC §13.26, §18 ST1; lab/structures.hpp; docs/roadmap/COMPENDIUM.md row e):
// PubChem's SMILES held to their source and to the species' formulas, the layout's rules, the file the game draws held to
// a fresh making, and ST1 over every picture with its self-test.
#include "lab/structures.hpp"
#include "lab/tables.hpp"

#include "chem/smiles.hpp"
#include "chem/species.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read(const std::string &path) {
	std::ifstream in(path, std::ios::binary);
	std::stringstream s;
	s << in.rdbuf();
	return s.str();
}

std::string data(const std::string &name) {
	return read(std::string(CHEM_REPO_ROOT) + "/data/" + name);
}

lab::structures::Picture laid(const std::string &smiles) {
	lab::structures::Picture p;
	std::string why;
	REQUIRE_MESSAGE(lab::structures::layout(smiles, p, why), why);
	return p;
}

double apart(const lab::structures::Atom &a, const lab::structures::Atom &b) {
	return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}

} // namespace

TEST_CASE("measured: PubChem's SMILES are its species' structures, each its formula's atoms and charge, a few as PubChem gives them (Stage 1423)") {
	const nlohmann::json file = nlohmann::json::parse(data("structures.json"));
	const chem::SpeciesTable &table = lab::builtin_table();
	REQUIRE(file.at("structures").size() >= 150);
	std::map<std::string, std::pair<int, std::string>> by_name;
	for (const nlohmann::json &row : file.at("structures")) {
		const std::string smiles = row.at("smiles").get<std::string>();
		by_name[row.at("name").get<std::string>()] = { row.at("cid").get<int>(), smiles };
		chemdata::Molecule m;
		std::string why;
		REQUIRE_MESSAGE(chemdata::parse_smiles(smiles, m, why), smiles, ": ", why);
		int charge = 0;
		const chemdata::AtomCounts counts = chemdata::atom_counts(m, &charge);
		for (const nlohmann::json &id : row.at("species")) {
			const chem::SpeciesId s = table.find(id.get<std::string>());
			REQUIRE_MESSAGE(s.index >= 0, id);
			const chem::SpeciesDef &def = table.species(s);
			CHECK_MESSAGE(charge == def.charge, id, " ", smiles);
			for (int e = 0; e < table.element_count(); ++e) {
				const auto at = counts.find(std::string(table.element(e).symbol));
				CHECK_MESSAGE((at == counts.end() ? 0 : at->second) == def.atoms[static_cast<size_t>(e)], id, " ", smiles, " ", table.element(e).symbol);
			}
		}
	}
	// as PubChem gives them (pubchem.ncbi.nlm.nih.gov/compound/<cid>, ConnectivitySMILES, read 2026-12-25)
	const std::vector<std::tuple<std::string, int, std::string>> source = {
		{ "water", 962, "O" },
		{ "sulfate ion", 1117, "[O-]S(=O)(=O)[O-]" },
		{ "copper(II) sulfate pentahydrate", 24463, "O.O.O.O.O.[O-]S(=O)(=O)[O-].[Cu+2]" },
		{ "phthalic acid", 1017, "C1=CC=C(C(=C1)C(=O)O)C(=O)O" },
		{ "phenolphthalein", 4764, "C1=CC=C2C(=C1)C(=O)OC2(C3=CC=C(C=C3)O)C4=CC=C(C=C4)O" },
		{ "ethylenediaminetetraacetic acid", 6049, "C(CN(CC(=O)O)CC(=O)O)N(CC(=O)O)CC(=O)O" },
		{ "sucrose", 5988, "C(C1C(C(C(C(O1)OC2(C(C(C(O2)CO)O)O)CO)O)O)O)O" },
		{ "potassium dichromate", 24502, "[O-][Cr](=O)(=O)O[Cr](=O)(=O)[O-].[K+].[K+]" },
	};
	for (const auto &[name, cid, smiles] : source) {
		REQUIRE_MESSAGE(by_name.count(name) == 1, name);
		CHECK(by_name[name].first == cid);
		CHECK(by_name[name].second == smiles);
	}
}

TEST_CASE("structures: a ring is a regular polygon, a chain zigzags at 120 degrees, a linear atom goes straight on (Stage 1423)") {
	{ // cyclohexane: six atoms a bond apart, each a ring's radius from their centre
		const lab::structures::Picture p = laid("C1CCCCC1");
		REQUIRE(p.atoms.size() == 6);
		double cx = 0.0, cy = 0.0;
		for (const auto &a : p.atoms) {
			cx += a.x / 6.0;
			cy += a.y / 6.0;
			CHECK_FALSE(a.shown); // (a skeleton's carbons)
		}
		for (const auto &b : p.bonds) {
			CHECK(apart(p.atoms[static_cast<size_t>(b.a)], p.atoms[static_cast<size_t>(b.b)]) == doctest::Approx(1.0).epsilon(0.005));
		}
		for (const auto &a : p.atoms) {
			CHECK(std::sqrt((a.x - cx) * (a.x - cx) + (a.y - cy) * (a.y - cy)) == doctest::Approx(1.0).epsilon(0.005));
		}
	}
	{ // dodecane: a zigzag, every angle 120 degrees, laid across
		const lab::structures::Picture p = laid("CCCCCCCCCCCC");
		REQUIRE(p.atoms.size() == 12);
		for (size_t i = 1; i + 1 < p.atoms.size(); ++i) {
			CHECK(apart(p.atoms[i - 1], p.atoms[i + 1]) == doctest::Approx(std::sqrt(3.0)).epsilon(0.005));
		}
		CHECK(p.w > 3.0 * p.h);
	}
	{ // carbon dioxide: its carbon labelled (linear), straight between its oxygens
		const lab::structures::Picture p = laid("O=C=O");
		REQUIRE(p.atoms.size() == 3);
		CHECK(p.atoms[1].shown);
		CHECK(apart(p.atoms[0], p.atoms[2]) == doctest::Approx(2.0).epsilon(0.005));
	}
	{ // naphthalene: two hexagons on one edge, ten atoms, none closer than a bond
		const lab::structures::Picture p = laid("C1=CC=C2C=CC=CC2=C1");
		REQUIRE(p.atoms.size() == 10);
		for (size_t i = 0; i < p.atoms.size(); ++i) {
			for (size_t j = i + 1; j < p.atoms.size(); ++j) {
				CHECK(apart(p.atoms[i], p.atoms[j]) > 0.99);
			}
		}
	}
	{ // ethanol: its oxygen labelled with its hydrogen, its carbons not
		const lab::structures::Picture p = laid("CCO");
		CHECK_FALSE(p.atoms[0].shown);
		CHECK(p.atoms[2].shown);
		CHECK(p.atoms[2].hydrogens == 1);
	}
}

TEST_CASE("structures: a salt is drawn as its ions, cations first, like parts once with their count (Stage 1423)") {
	const lab::structures::Picture p = laid("O.O.O.O.O.[O-]S(=O)(=O)[O-].[Cu+2]");
	REQUIRE(p.atoms.size() == 1 + 5 + 1); // Cu, sulfate, one water
	CHECK(p.atoms[0].symbol == "Cu");
	CHECK(p.atoms[0].charge == 2);
	CHECK(std::count_if(p.atoms.begin() + 1, p.atoms.begin() + 6, [](const lab::structures::Atom &a) { return a.symbol == "S"; }) == 1); // (the sulfate next)
	CHECK(p.atoms.back().symbol == "O");
	CHECK(p.atoms.back().times == 5);
	CHECK(p.atoms.back().h_side == lab::structures::Side::Left); // (H2O)
	REQUIRE(p.counts.size() == 1);
	CHECK(p.counts[0].n == 5);
	CHECK(p.atoms[0].x < p.atoms[1].x);
	CHECK(p.atoms[1].x < p.counts[0].x);
	CHECK(p.brackets.empty()); // (one sulfate: no brackets)
}

TEST_CASE("structures: a counted polyatomic ion is drawn once in brackets, its count before them and its charge outside, as 3 [SO4]2- (Stage 1423)") {
	const lab::structures::Picture p = laid("[O-]S(=O)(=O)[O-].[Al+3].[O-]S(=O)(=O)[O-].[Al+3].[O-]S(=O)(=O)[O-]");
	REQUIRE(p.atoms.size() == 1 + 5);
	REQUIRE(p.counts.size() == 2); // 2 Al, 3 sulfate
	REQUIRE(p.brackets.size() == 1);
	const lab::structures::Bracket &b = p.brackets[0];
	CHECK(b.first == 1);
	CHECK(b.last == 5);
	CHECK(b.charge == -2);
	CHECK(p.counts[1].n == 3);
	CHECK(p.counts[1].x < b.x0); // (the count before the bracket)
	for (int i = b.first; i <= b.last; ++i) {
		const lab::structures::Atom &a = p.atoms[static_cast<size_t>(i)];
		CHECK(a.x > b.x0);
		CHECK(a.x < b.x1);
		CHECK(a.y > b.y0);
		CHECK(a.y < b.y1);
	}
	CHECK(b.x1 < p.w); // (room for its charge after it)
	CHECK(laid("[Na+].[Na+].[O-]S(=O)(=O)[O-]").brackets.empty()); // (a counted ion of one atom: as written, Na+)
}

TEST_CASE("structures: data/structure_pictures.json is the layout made again, and every picture holds ST1 (Stage 1423)") {
	std::vector<lab::structures::Picture> made;
	std::string why;
	REQUIRE_MESSAGE(lab::structures::make_pictures(data("species.json"), data("structures.json"), lab::builtin_table(), made, why), why);
	CHECK(lab::structures::pictures_json(made) == data("structure_pictures.json"));
	const std::string text = data("structure_pictures.json");
	CHECK(std::all_of(text.begin(), text.end(), [](char c) { return static_cast<unsigned char>(c) < 128; })); // (embedded in pieces: none cuts a character)
	const std::vector<lab::structures::Picture> &built = lab::structures::builtin_pictures();
	REQUIRE(built.size() == made.size());
	for (const lab::structures::Picture &p : built) {
		CHECK_MESSAGE(lab::structures::check_ST1(p, lab::builtin_table()).empty(), p.smiles);
	}
	REQUIRE(lab::structures::picture_of("acetic_acid_aq") != nullptr);
	CHECK(lab::structures::picture_of("acetic_acid_aq")->source == "species");
	REQUIRE(lab::structures::picture_of("copper_sulfate_pentahydrate") != nullptr);
	CHECK(lab::structures::picture_of("copper_sulfate_pentahydrate")->source == "pubchem");
	CHECK(lab::structures::picture_of("copper") == nullptr); // (an atom alone: its formula)
	CHECK(lab::structures::picture_of("latex") == nullptr); // (a polymer: left out)
}

TEST_CASE("structures: ST1 fires on an atom dropped, a hydrogen dropped, a charge turned, a part's count changed, a bond to nothing, two atoms on one place and a bracket not its ion's (Stage 1423)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	lab::structures::Picture good = laid("O.O.O.O.O.[O-]S(=O)(=O)[O-].[Cu+2]");
	good.species = { "copper_sulfate_pentahydrate" };
	REQUIRE(lab::structures::check_ST1(good, table).empty());
	lab::structures::Picture p = good;
	p.atoms.erase(p.atoms.begin() + 2);
	p.bonds.clear();
	CHECK(lab::structures::check_ST1(p, table).rfind("ST1", 0) == 0);
	p = good;
	p.atoms.back().hydrogens = 1;
	CHECK(lab::structures::check_ST1(p, table).rfind("ST1", 0) == 0);
	p = good;
	p.atoms[0].charge = 1;
	CHECK(lab::structures::check_ST1(p, table).rfind("ST1", 0) == 0);
	p = good;
	p.atoms.back().times = 4;
	CHECK(lab::structures::check_ST1(p, table).rfind("ST1", 0) == 0);
	p = good;
	p.bonds.push_back(lab::structures::Bond{ 0, 99, 1, 0 });
	CHECK(lab::structures::check_ST1(p, table).rfind("ST1", 0) == 0);
	p = good;
	p.atoms[2].x = p.atoms[1].x + 0.3;
	p.atoms[2].y = p.atoms[1].y;
	CHECK(lab::structures::check_ST1(p, table).rfind("ST1", 0) == 0);
	p = good;
	p.species = { "copper_sulfate_monohydrate" };
	CHECK(lab::structures::check_ST1(p, table).rfind("ST1", 0) == 0);
	// a bracket's charge turned, and an atom of its ion moved out of it
	lab::structures::Picture alum = laid("[O-]S(=O)(=O)[O-].[Al+3].[O-]S(=O)(=O)[O-].[Al+3].[O-]S(=O)(=O)[O-]");
	alum.species = { "aluminium_sulfate_aq" };
	REQUIRE(lab::structures::check_ST1(alum, table).empty());
	p = alum;
	p.brackets[0].charge = -1;
	CHECK(lab::structures::check_ST1(p, table).rfind("ST1", 0) == 0);
	p = alum;
	p.atoms[static_cast<size_t>(p.brackets[0].last)].x = p.brackets[0].x1 + 0.5;
	CHECK(lab::structures::check_ST1(p, table).rfind("ST1", 0) == 0);
}
