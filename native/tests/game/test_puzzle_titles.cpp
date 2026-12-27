// Stage 1556: the puzzles' titles by the user's rule (2026-12-26): a level's title does not explain the exact idea but mentions
// the central realization subtly; an introduction (I) may be more explicit. Here the part a test can hold: no title is empty or
// repeated, and the walkthroughs' heading of each puzzle carries its title.
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <map>
#include <string>

TEST_CASE("puzzle titles: no title is empty or repeated, and each puzzle's walkthrough heading carries it (Stage 1556)") {
	const nlohmann::json list = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	const std::string walk = pupil::read("docs/roadmap/PUZZLE_WALKTHROUGHS.md");
	std::map<std::string, std::string> seen;
	for (const nlohmann::json &e : list.at("experiments")) {
		const std::string title = e.at("title").get<std::string>();
		const std::string number = e.at("number").is_string() ? e.at("number").get<std::string>() : std::to_string(e.at("number").get<int>());
		INFO("puzzle " << number << ": " << title);
		CHECK_FALSE(title.empty());
		CHECK(seen.count(title) == 0); // never two puzzles of one title
		seen[title] = number;
		CHECK(walk.find("### " + number + ". " + title) != std::string::npos);
	}
	CHECK(seen.size() > 60);
}
