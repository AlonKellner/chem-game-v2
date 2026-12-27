// (Stage 1654, Watch's finding after Stage 890: a dish boiled dry stands near 130 C and 2 mL of cold water from the next cup breaks
// it) A puzzle whose bench has ONE dish and whose solution boils drops of several cups dry one after another tells the player to let
// the dish cool between them: its hints and its explanation. The walks of test_puzzles_1334.cpp and test_puzzles_1528.cpp wait
// until the dish is under 60 C; the texts say so.
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <string>

namespace {

bool says_cool(const nlohmann::json &e) {
	std::string all = e.value("explain", std::string());
	for (const nlohmann::json &h : e.value("hints", nlohmann::json::array())) {
		all += " " + h.get<std::string>();
	}
	return all.find("cool") != std::string::npos;
}

} // namespace

TEST_CASE("puzzle texts: the puzzles that boil several cups dry in one dish say to let the dish cool between them (Stage 1654)") {
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	int seen = 0;
	for (const nlohmann::json &e : catalogue.at("experiments")) {
		const std::string id = e.at("id").get<std::string>();
		if (id != "hold_salt" && id != "four_clear_cups" && id != "salt_from_two") {
			continue;
		}
		++seen;
		std::string hints;
		for (const nlohmann::json &h : e.at("hints")) {
			hints += h.get<std::string>() + " ";
		}
		CHECK_MESSAGE(hints.find("cool") != std::string::npos, id << "'s hints do not say to let the dish cool");
		CHECK_MESSAGE(says_cool(e), id << " does not say to let the dish cool");
		if (id != "salt_from_two") { // (40's explanation boils all of both in the dish once)
			CHECK_MESSAGE(e.at("explain").get<std::string>().find("cool") != std::string::npos, id << "'s explanation does not say it");
		}
	}
	CHECK(seen == 3);
}
