// The table of smells (docs/roadmap/SMELL.md step 4; Stage 684, docs/TDD_684_SMELL_TABLE.md): a file beside the game,
// read strictly or not at all; the game's own table holds its measured numbers to their sources.
#include <doctest/doctest.h>

#include "chem/species.hpp"
#include "lab/smells.hpp"
#include "lab/tables.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

using json = nlohmann::json;

json small() {
	json look = json::array();
	for (int k = 0; k < 16; ++k) {
		look.push_back(k / 16.0);
	}
	json numbers = json::array();
	for (int k = 0; k < 16; ++k) {
		numbers.push_back("n" + std::to_string(k));
	}
	return json{
		{ "format", "chem-smells-1" },
		{ "licence", "CC-BY-NC-4.0" },
		{ "numbers", numbers },
		{ "looks", json::array({ look, look }) },
		{ "look_of", { { "stink", 0 }, { "kin", 1 }, { "faint", 1 } } },
		{ "thresholds", { { "hsdb", { { "stink", 0.5 }, { "faint", 2.0 } } }, { "structure", { { "kin", 3.0 } } } } },
		{ "pleasantness", { { "words", { { "stink", -0.9 }, { "kin", 0.1 }, { "faint", 0.0 } } } } },
		{ "irritants", json::array({ "stink" }) },
		{ "rows", json::array({ { { "id", "stink" }, { "smiles", "S" }, { "species", { "hydrogen_sulfide_gas" } }, { "words", "rotten eggs, foul" }, { "by", "hand" } },
						  { { "id", "kin" }, { "smiles", "SC" }, { "by", "relatives" }, { "like", { "stink" } } }, { { "id", "faint" }, { "smiles", "C" }, { "words", "faint" }, { "of", { "keller" } } } }) },
		{ "odourless", json::array({ { { "id", "nitrogen" }, { "smiles", "N#N" }, { "species", { "nitrogen" } } } }) },
	};
}

std::shared_ptr<const lab::Smells> read(const json &file, std::string *said = nullptr) {
	std::string why;
	auto out = lab::Smells::read(file.dump(), why);
	CHECK(why.empty() == (out != nullptr));
	if (said != nullptr) {
		*said = why;
	}
	return out;
}

// the game's own table, or null in a copy of the repository that leaves the folder out
std::shared_ptr<const lab::Smells> own() {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/smell/table.json");
	if (!in) {
		MESSAGE("this copy has no data/smell: nothing to hold");
		return nullptr;
	}
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto out = lab::Smells::read(text.str(), why);
	REQUIRE_MESSAGE(out != nullptr, why);
	return out;
}

double ppm(const lab::Smells &smells, const char *name) {
	const lab::Smell *s = smells.named(name);
	REQUIRE_MESSAGE(s != nullptr, name);
	return s->threshold * 1e6;
}

} // namespace

TEST_CASE("a table of smells is read, by species and by name (Stage 684)") {
	const auto smells = read(small());
	REQUIRE(smells != nullptr);
	const lab::Smell *s = smells->of_species("hydrogen_sulfide_gas");
	REQUIRE(s != nullptr);
	CHECK(s == smells->named("stink"));
	CHECK(s->settled);
	CHECK(s->irritant);
	CHECK(s->words == std::vector<std::string>{ "rotten eggs", "foul" });
	CHECK(s->said() == "rotten eggs, foul");
	CHECK(s->threshold == doctest::Approx(0.5e-6));
	CHECK(s->pleasantness == -0.9);
	CHECK(s->look[8] == 0.5);
	CHECK_FALSE(s->guessed());
	// known by a relative alone: it says so in words, and that its threshold is an estimate
	CHECK(smells->named("kin")->said() == "like stink");
	CHECK(smells->named("kin")->guessed());
	CHECK_FALSE(smells->named("faint")->settled);
	CHECK(smells->named("faint")->of == std::vector<std::string>{ "keller" });
	// odourless, and unknown, are told apart; neither fails
	CHECK(smells->odourless("nitrogen"));
	CHECK(smells->of_species("nitrogen") == nullptr);
	CHECK_FALSE(smells->odourless("a_new_gas"));
	CHECK(smells->of_species("a_new_gas") == nullptr);
	CHECK(smells->named("a new gas") == nullptr);
	CHECK(lab::Smell{}.said() == "no words for it");
}

TEST_CASE("a table of smells that is wrong anywhere is refused whole, and says where (Stage 684)") {
	const auto refused = [](auto change, const char *says) {
		json file = small();
		change(file);
		std::string why;
		CHECK_MESSAGE(read(file, &why) == nullptr, says);
		CHECK_MESSAGE(why.find(says) != std::string::npos, why);
	};
	refused([](json &f) { f["format"] = "chem-smells-9"; }, "chem-smells-1");
	refused([](json &f) { f.erase("rows"); }, "rows");
	refused([](json &f) { f["numbers"].push_back("more"); }, "17 numbers");
	refused([](json &f) { f["looks"][0].erase(0); }, "its look has 15");
	refused([](json &f) { f["looks"][0][2] = 1.5; }, "out of 0 to 1");
	refused([](json &f) { f["look_of"].erase("kin"); }, "kin");
	refused([](json &f) { f["look_of"]["kin"] = 9; }, "9");
	refused([](json &f) { f["thresholds"]["structure"].erase("kin"); }, "without one");
	refused([](json &f) { f["thresholds"]["hsdb"]["kin"] = 1.0; }, "given twice");
	refused([](json &f) { f["thresholds"]["hsdb"]["stink"] = 0.0; }, "is nothing");
	refused([](json &f) { f["thresholds"]["hsdb"]["who"] = 1.0; }, "who is no row");
	refused([](json &f) { f["pleasantness"]["words"]["kin"] = -1.5; }, "out of its range");
	refused([](json &f) { f["irritants"].push_back("who"); }, "who is no row");
	refused([](json &f) { f["rows"][1]["like"][0] = "who"; }, "which is no row");
	refused([](json &f) { f["rows"][2]["id"] = "stink"; }, "two rows");
	refused([](json &f) { f["odourless"][0]["species"][0] = "hydrogen_sulfide_gas"; }, "among the odourless");
	std::string why;
	CHECK(lab::Smells::read("{", why) == nullptr);
	CHECK(why.find("smell/table.json") == 0);
}

TEST_CASE("every species of the game that can be in the air has a smell, or is said to have none (Stage 684)") {
	const auto planted = read(small());
	const auto lacking = planted->without(lab::builtin_table());
	CHECK(lacking.size() > 5); // the planted table holds two of the game's
	CHECK(std::find(lacking.begin(), lacking.end(), "nitrogen") == lacking.end());
	if (const auto smells = own()) {
		for (const std::string &species : smells->without(lab::builtin_table())) {
			FAIL_CHECK(species << " has no smell row: make smell-row ID=" << species);
		}
		CHECK(smells->licence() == "CC-BY-NC-4.0");
		// a breath of a room: what it is made of has no smell
		for (const char *air : { "nitrogen", "oxygen", "carbon_dioxide", "steam" }) {
			CHECK_MESSAGE(smells->odourless(air), air);
		}
	}
}

TEST_CASE("measured: the smell table's thresholds are Abraham's, Nagata's and the OECD's (Stage 684)") {
	const auto smells = own();
	if (smells == nullptr) {
		return;
	}
	// Abraham and others 2012, the thresholds in air (log 1/ODT with ODT in ppm)
	CHECK(ppm(*smells, "hydrogen sulfide") == doctest::Approx(0.00041).epsilon(0.02));
	CHECK(ppm(*smells, "ammonia") == doctest::Approx(1.5).epsilon(0.02));
	CHECK(ppm(*smells, "methanethiol") == doctest::Approx(0.00007).epsilon(0.02));
	CHECK(ppm(*smells, "sulfur dioxide") == doctest::Approx(0.87).epsilon(0.02));
	// Nagata 2003, Table 2
	CHECK(ppm(*smells, "trimethylamine") == doctest::Approx(0.000032).epsilon(0.02));
	CHECK(ppm(*smells, "propane") == doctest::Approx(1500.0).epsilon(0.02));
	CHECK(ppm(*smells, "ozone") == doctest::Approx(0.0032).epsilon(0.02));
	CHECK(ppm(*smells, "nitrogen dioxide") == doctest::Approx(0.12).epsilon(0.02));
	// OECD SIDS 1996: benzaldehyde, 0.2 mg/m^3 at 25 C and one atmosphere (24.45 L/mol; 106.12 g/mol)
	CHECK(ppm(*smells, "benzaldehyde") == doctest::Approx(0.2 * 24.45 / 106.12).epsilon(0.03));
	for (const char *name : { "hydrogen sulfide", "ammonia", "propane", "benzaldehyde" }) {
		CHECK_FALSE(smells->named(name)->guessed());
	}
}

TEST_CASE("measured: the smell table's pleasantness is Keller and Vosshall's raters' (Stage 684)") {
	const auto smells = own();
	if (smells == nullptr) {
		return;
	}
	// their mean of 0 to 100 at the dilution they smelled more strongly, about 50, times 1.4 (the row's, to two digits)
	const auto rated = [](double mean) { return 1.4 * (mean - 50.0) / 50.0; };
	CHECK(smells->named("butyric acid")->pleasantness == doctest::Approx(rated(21.07)).epsilon(0.02));
	CHECK(smells->named("isoamyl acetate")->pleasantness == doctest::Approx(rated(59.28)).epsilon(0.02));
	CHECK(smells->named("benzaldehyde")->pleasantness == doctest::Approx(rated(61.51)).epsilon(0.02));
	// foul, neither, pleasant: in the raters' order
	CHECK(smells->named("butyric acid")->pleasantness < smells->named("cyclohexane")->pleasantness);
	CHECK(smells->named("cyclohexane")->pleasantness < smells->named("isoamyl acetate")->pleasantness);
}

TEST_CASE("the user's list smells as it should: words, mirror images apart (Stage 684)") {
	const auto smells = own();
	if (smells == nullptr) {
		return;
	}
	const lab::Smell *r = smells->named("(R)-carvone"), *s = smells->named("(S)-carvone");
	REQUIRE((r != nullptr && s != nullptr));
	CHECK(r->words != s->words);
	CHECK(r->look != s->look);
	for (const char *name : { "hydrogen sulfide", "ethanethiol", "methanethiol", "triethylamine", "trimethylamine", "pyridine", "cadaverine", "butyric acid", "ammonia", "acetic acid",
				 "chlorine", "bromine", "acetone", "diethyl ether", "formaldehyde", "isoamyl acetate", "ethyl acetate", "ethyl butyrate", "methyl salicylate", "benzaldehyde",
				 "hydrogen cyanide", "(R)-limonene", "(S)-limonene" }) {
		const lab::Smell *one = smells->named(name);
		REQUIRE_MESSAGE(one != nullptr, name);
		CHECK_MESSAGE(one->settled, name);
		CHECK_MESSAGE(!one->words.empty(), name);
	}
}
