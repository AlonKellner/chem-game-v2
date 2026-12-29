// The substances' names for a reader (Stage 1163, docs/TDD_1163_SUBSTANCE_NAMES.md): lab/names.hpp, data/names.json.
#include <doctest/doctest.h>

#include "lab/lab.hpp"
#include "lab/names.hpp"
#include "lab/search.hpp"
#include "lab/tables.hpp"

#include "chem/species.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

using lab::name_of;
using lab::SubstanceName;

TEST_CASE("names: every species of the lab's table has a scientific name, and every species named is one of the table's (Stage 1163)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	for (const chem::SpeciesDef &d : table.all_species()) {
		const SubstanceName *n = name_of(d.id);
		CHECK_MESSAGE((n != nullptr && !n->scientific.empty()), "no name for " << std::string(d.id) << ": add its row to data/names.json");
	}
	// (a species of a stage on its way may be named ahead of it, in the data's own list: any other name is a slip)
	std::ifstream file(std::string(CHEM_REPO_ROOT) + "/data/names.json");
	const nlohmann::json names = nlohmann::json::parse(file);
	const auto listed = names.at("ahead").get<std::vector<std::string>>();
	std::set<std::string> ahead(listed.begin(), listed.end());
	for (const SubstanceName &n : lab::substance_names()) {
		CHECK_MESSAGE(!n.species.empty(), n.scientific);
		for (const std::string &id : n.species) {
			CHECK_MESSAGE((table.has(table.find(id)) || ahead.count(id) == 1), id);
			ahead.erase(id);
		}
	}
	CHECK_MESSAGE(ahead.empty(), "named ahead, and in no row: " << (ahead.empty() ? std::string() : *ahead.begin()));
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
	CHECK(name_of("solid_no_such_species") == nullptr);
	REQUIRE(name_of("solid_ethanol") != nullptr);
	CHECK(name_of("solid_ethanol") == name_of("ethanol"));
	CHECK(name_of("molten_lead") == name_of("lead"));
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

TEST_CASE("names: a lesson's {name:...} is told in full the first time and by its first name after; an unknown one is refused (Stage 1163)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	std::set<const SubstanceName *> told;
	std::string why, text = "Tip the {name:sodium_chloride} in. The {name:sodium_chloride_aq} is gone; {name:zinc_chloride_aq} {stays}.";
	REQUIRE_MESSAGE(lab::names_written(text, table, told, why), why);
	CHECK(text == "Tip the table salt (sodium chloride, NaCl) in. The table salt is gone; zinc chloride (ZnCl2) {stays}.");
	std::string next = "More {name:sodium_chloride}.";
	REQUIRE(lab::names_written(next, table, told, why));
	CHECK(next == "More table salt.");
	std::string unknown = "{name:unobtainium}", open = "{name:water";
	CHECK_FALSE(lab::names_written(unknown, table, told, why));
	CHECK(why == "no name for \"unobtainium\"");
	CHECK_FALSE(lab::names_written(open, table, told, why));
}

TEST_CASE("names: a vessel nobody labelled is labelled by its one substance; a mixture, an empty one and a labelled one are not (Stage 1163)") {
	const auto held = [](const char *species, const char *formula, char phase, double g, double mol) {
		lab::SubstanceView s;
		s.species = species;
		s.formula = formula;
		s.phase = phase;
		s.g = g;
		s.mol = mol;
		return s;
	};
	lab::ItemView jar;
	jar.kind = "vessel";
	CHECK(lab::made_label(jar).empty());
	jar.contents = { held("nitrogen", "N2", 'g', 0.1, 0.0036), held("sodium_chloride", "NaCl", 's', 3.0, 0.0513) };
	CHECK(lab::made_label(jar) == "table salt (sodium chloride, NaCl)");
	jar.contents.push_back(held("potassium_nitrate", "KNO3", 's', 3.0, 0.0297));
	CHECK(lab::made_label(jar).empty());
	jar.contents = { held("water", "H2O", 'l', 50.0, 2.775), held("sodium_ion", "Na+1", 'a', 0.115, 0.005), held("chloride_ion", "Cl-1", 'a', 0.177, 0.005) };
	CHECK(lab::made_label(jar) == "table salt (sodium chloride, NaCl) in water");
	jar.contents = { held("water", "H2O", 'l', 50.0, 2.775) };
	CHECK(lab::made_label(jar) == "water (H2O)");
	jar.label = "A";
	CHECK(lab::made_label(jar).empty());
}

TEST_CASE("names: a content's rows hold its names, formula, grams and grains, none wider than the readout, whatever the species (Stage 1163)") {
	lab::SubstanceView s;
	s.species = "sodium_chloride";
	s.formula = "NaCl";
	s.g = 3.0;
	CHECK(lab::content_rows(s) == std::vector<std::string>{ "table salt (sodium chloride), NaCl(s)  3.0000 g" });
	for (const chem::SpeciesDef &d : lab::builtin_table().all_species()) {
		CAPTURE(std::string(d.id));
		s.species = d.id;
		s.formula = d.formula;
		s.phase = 's';
		s.g = 1234.5678;
		s.particles = 1000000;
		s.size_um = 1234.0;
		std::string all;
		for (const std::string &row : lab::content_rows(s)) {
			CAPTURE(row);
			CHECK(row.size() <= lab::READOUT_CHARS);
			all += row + " ";
		}
		REQUIRE(name_of(d.id) != nullptr);
		CHECK(all.find(name_of(d.id)->scientific) != std::string::npos);
		CHECK(all.find(s.formula + "(s)  1234.5678 g") != std::string::npos);
		CHECK(all.find("1000000 particles, 1234 um") != std::string::npos);
	}
}

// (Stage 1581, the third pass) a gas must not carry the everyday name of its solution: a row with an everyday name holds no gas species beside a
// dissolved one ("hydrochloric acid" is the solution; the gas is hydrogen chloride): "" where it holds, else the row that fails
static std::string check_names_phase(const chem::SpeciesTable &table, const std::vector<SubstanceName> &names) {
	for (const SubstanceName &n : names) {
		bool gas = false, wet = false;
		for (const std::string &id : n.species) {
			if (const chem::SpeciesId s = table.find(id); table.has(s)) {
				gas = gas || table.species(s).phase == chem::Phase::Gas;
				wet = wet || table.species(s).phase == chem::Phase::Aqueous;
			}
		}
		if (!n.everyday.empty() && gas && wet) {
			return "NM: \"" + n.everyday + "\" names a gas and a dissolved species";
		}
	}
	return {};
}

TEST_CASE("names: no gas species shares an everyday name with a dissolved one, and the check fires on one that does (Stage 1581, the third pass)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	CHECK(check_names_phase(table, lab::substance_names()) == "");
	std::vector<SubstanceName> bad = lab::substance_names();
	bool made = false;
	for (SubstanceName &n : bad) {
		if (n.scientific == "ammonia" && n.species.size() == 2) {
			n.everyday = "household ammonia";
			made = true;
		}
	}
	REQUIRE(made);
	CHECK(check_names_phase(table, bad).rfind("NM", 0) == 0);
	// and the acid's own rows: the solution is "hydrochloric acid", the gas "hydrogen chloride", one substance by its scientific name
	REQUIRE(name_of("hydrogen_chloride") != nullptr);
	CHECK(name_of("hydrogen_chloride")->first() == "hydrogen chloride");
	CHECK(name_of("hydrochloric_acid_aq")->first() == "hydrochloric acid");
}
