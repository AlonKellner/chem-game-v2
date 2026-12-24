// Past where a salt was tested (Stage 880, GAME_SPEC §13.4; docs/TDD_880_TESTED_RANGE.md): the lab says so once, and refuses
// nothing. The range is the salt's own row's, data/species.json "tested".
#include "chem/builtin_ids.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <string>

using namespace lab;

namespace {

std::unique_ptr<Lab> tube(const std::string &contents, double celsius = 25.0) {
	std::string why;
	auto l = Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "seed": 1, "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "tube", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [6, 7], "celsius": )" + std::to_string(celsius) + R"(, "contents": )" + contents + "}]}", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(false);
	return l;
}

int told(const Lab &l, const std::string &says) {
	int n = 0;
	for (const Notice &x : l.view().notices) {
		n += x.level == Notice::Warning && x.says.find("was tested only") != std::string::npos && x.says.find(says) != std::string::npos;
	}
	return n;
}

} // namespace

TEST_CASE("tested: lead chloride in strong acid is said to be past its test, once, and nothing is refused (Stage 880)") {
	std::string why;
	auto l = tube(R"({"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.3}, "lead_ii_chloride": {"g": 1}})");
	REQUIRE_MESSAGE(l->advance(120, why), why);
	CHECK(told(*l, "mol/kg of acid") == 1);
}

TEST_CASE("tested: lead chloride in weak acid, in water, or strong acid with no lead in it: nothing said (Stage 880)") {
	std::string why;
	for (const char *held : { R"({"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.03}, "lead_ii_chloride": {"g": 1}})", R"({"water": {"g": 100}, "lead_ii_chloride": {"g": 1}})",
				 R"({"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.3}})" }) {
		auto l = tube(held);
		REQUIRE_MESSAGE(l->advance(120, why), why);
		CHECK(told(*l, "") == 0);
	}
}

TEST_CASE("tested: hotter than its test, by each salt's own range; a save keeps that it was told (Stage 880)") {
	std::string why;
	auto cream = tube(R"({"water": {"g": 100}, "potassium_hydrogen_tartrate": {"g": 2}})", 70.0), lead = tube(R"({"water": {"g": 100}, "lead_ii_chloride": {"g": 2}})", 70.0);
	REQUIRE(cream->advance(60, why));
	REQUIRE(lead->advance(60, why));
	CHECK(told(*cream, "from 0 to 50") == 1);
	CHECK(told(*lead, "") == 0); // (tested to 80)
	auto again = Lab::load(cream->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	REQUIRE(again->advance(60, why));
	CHECK(told(*again, "from 0 to 50") == 1);
}
