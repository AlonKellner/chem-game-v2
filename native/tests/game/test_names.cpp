// The substances' names for a reader (Stage 1163, docs/TDD_1163_SUBSTANCE_NAMES.md): lab/names.hpp, data/names.json.
#include "doctest.h"

#include "lab/lab.hpp"
#include "lab/names.hpp"
#include "lab/search.hpp"
#include "lab/tables.hpp"

#include "chem/species.hpp"

#include <map>
#include <set>
#include <string>

using lab::name_of;
using lab::SubstanceName;

TEST_CASE("names: every species of the lab's table has a scientific name, and every species named is one of the table's (Stage 1163)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	for (const chem::SpeciesDef &d : table.all_species()) {
		const SubstanceName *n = name_of(d.id);
		CHECK_MESSAGE((n != nullptr && !n->scientific.empty()), std::string(d.id));
	}
	for (const SubstanceName &n : lab::substance_names()) {
		CHECK_MESSAGE(!n.species.empty(), n.scientific);
		for (const std::string &id : n.species) {
			CHECK_MESSAGE(table.has(table.find(id)), id);
		}
	}
}

TEST_CASE("names: no species is in two rows, and no everyday name stands for two substances or is another's scientific one (Stage 1163)") {
	std::set<std::string> species;
	std::map<std::string, std::string> everyday, scientific;
	for (const SubstanceName &n : lab::substance_names()) {
		for (const std::string &id : n.species) {
			CHECK_MESSAGE(species.insert(id).second, id);
		}
		scientific.emplace(n.scientific, n.scientific);
		if (!n.everyday.empty()) {
			CHECK_MESSAGE(everyday.emplace(n.everyday, n.scientific).second, n.everyday);
			CHECK_MESSAGE(n.everyday != n.scientific, n.everyday);
		}
	}
	for (const auto &[name, what] : everyday) {
		CHECK_MESSAGE(scientific.count(name) == 0, name);
	}
}

TEST_CASE("names: table salt is sodium chloride, dry and dissolved; a substance with no everyday name says its scientific one alone; an unknown id has none (Stage 1163)") {
	REQUIRE(name_of("sodium_chloride") != nullptr);
	CHECK(name_of("sodium_chloride") == name_of("sodium_chloride_aq"));
	CHECK(name_of("sodium_chloride")->first() == "table salt");
	CHECK(lab::name_words(*name_of("sodium_chloride")) == "table salt (sodium chloride)");
	REQUIRE(name_of("zinc_chloride_aq") != nullptr);
	CHECK(lab::name_words(*name_of("zinc_chloride_aq")) == "zinc chloride");
	CHECK(name_of("no_such_species") == nullptr);
}

TEST_CASE("names: a jar is found by any name of what it holds: everyday, scientific, formula (Stage 1163)") {
	lab::ItemView jar;
	jar.id = "a";
	jar.kind = "vessel";
	lab::SubstanceView salt;
	salt.species = "sodium_chloride";
	salt.formula = "NaCl";
	salt.phase = 's';
	salt.mol = 0.05;
	jar.contents.push_back(salt);
	const auto words = lab::search::keywords(jar);
	for (const char *typed : { "table salt", "sodium chloride", "NaCl", "salt" }) {
		CHECK_MESSAGE(lab::search::matches(typed, words), typed);
	}
	CHECK_FALSE(lab::search::matches("saltpetre", words));
}
