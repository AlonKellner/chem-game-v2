// Stage 1555: the reference tables the puzzle benches give, by the walkthroughs' own promises (docs/roadmap/PUZZLE_WALKTHROUGHS.md,
// "tools early and often"; GAME_SPEC §13.35; the user's round 3). A puzzle bench gives only the tables its "tools" names; here
// the density table in 17a, 17b, 18, 19 and 19a, the solubility table where a liquid fills (11, 12, 21 to 26, 28), the dyes' table with the
// dyes (43, 44, 45, 48, 61) and the metals' row with the metals (64, 69, 72, 75 to 77).
#include "lab/reference_tables.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <map>
#include <string>
#include <vector>

namespace {

using lab::reftab::Table;
using lab::reftab::Where;

const std::map<std::string, std::vector<std::pair<std::string, Table>>> &promised() {
	static const std::map<std::string, std::vector<std::pair<std::string, Table>>> m = {
		{ "same_room", { { "17a", Table::densities } } },
		{ "same_weight", { { "17b", Table::densities } } },
		{ "heavier_for_size", { { "18", Table::densities } } },
		{ "bead_hangs", { { "19", Table::densities } } },
		{ "heavier_water", { { "19a", Table::densities } } },
		{ "gently_gently", { { "19b", Table::densities } } },
		{ "too_much_salt", { { "11", Table::solubility } } },
		{ "two_small_cups", { { "12", Table::solubility } } },
		{ "too_little_water", { { "21", Table::solubility } } },
		{ "one_burner", { { "22", Table::solubility } } },
		{ "filter_hot", { { "23", Table::solubility } } },
		{ "cold_back", { { "24", Table::solubility } } },
		{ "first_crystal", { { "25", Table::solubility } } },
		{ "salt_fire", { { "26", Table::solubility } } },
		{ "both_alone", { { "28", Table::solubility } } },
		{ "blue_yellow_blue", { { "43", Table::dyes } } },
		{ "two_dyes", { { "44", Table::dyes } } },
		{ "one_dye_a_little_base", { { "45", Table::dyes } } },
		{ "green", { { "48", Table::dyes } } },
		{ "blue_no_base", { { "61", Table::dyes } } },
		{ "who_goes_first", { { "63a", Table::metals } } },
		{ "copper_from_blue", { { "64", Table::metals } } },
		{ "weak_base", { { "69", Table::metals } } },
		{ "sooner_or_later", { { "69a", Table::dyes }, { "69a", Table::metals } } },
		{ "ammonia_keeps_copper", { { "72", Table::metals } } },
		{ "not_that_one", { { "75", Table::metals } } },
		{ "three_metals", { { "76", Table::metals } } },
		{ "copper_round", { { "77", Table::metals } } },
	};
	return m;
}

} // namespace

TEST_CASE("puzzle tools: each puzzle the walkthroughs promise a table to gives it, whole, and no other table (Stage 1555)") {
	const nlohmann::json list = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	int found = 0;
	for (const nlohmann::json &e : list.at("experiments")) {
		const std::string bench = e.at("bench").get<std::string>();
		const std::string id = e.at("id").get<std::string>();
		const auto it = promised().find(id);
		if (it == promised().end()) {
			continue;
		}
		++found;
		const lab::reftab::Given g = lab::reftab::given(pupil::read("data/" + bench), Where::puzzle);
		for (const auto &[number, table] : it->second) {
			const auto *named = g.table(table);
			INFO("puzzle " << number << " (" << id << ")");
			REQUIRE(named != nullptr);
			CHECK(named->all); // every row: RT1 holds that no row is the answer itself
		}
		CHECK(g.tables.size() == it->second.size()); // only what it is promised
		CHECK_FALSE(g.calculator); // the first calculator is 53's
	}
	CHECK(found == static_cast<int>(promised().size())); // every promise has its puzzle
}

TEST_CASE("puzzle tools: a puzzle the walkthroughs promise no table gives none (Stage 1555)") {
	const nlohmann::json list = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	int plain = 0;
	for (const nlohmann::json &e : list.at("experiments")) {
		if (promised().count(e.at("id").get<std::string>()) != 0) {
			continue;
		}
		const lab::reftab::Given g = lab::reftab::given(pupil::read("data/" + e.at("bench").get<std::string>()), Where::puzzle);
		INFO("puzzle " << e.at("id").get<std::string>() << " gives " << g.tables.size() << " tables");
		CHECK(g.tables.empty());
		++plain;
	}
	CHECK(plain > 30);
}
