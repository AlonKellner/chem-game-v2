// Each puzzle carries its number in the walk-throughs (GAME_SPEC §13.7 Puzzles; Stage 1365, the user's look of
// 2026-12-25: "the fourth puzzle of pH and the dye" is walk-through 48): the list and the card show "48. Green", and
// every number and title is held to docs/roadmap/PUZZLE_WALKTHROUGHS.md, so the user's notes, the reports and the docs
// use one number.
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"
#include <doctest/doctest.h>
#include <nlohmann/json.hpp>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <sstream>
#include <string>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

// the walk-throughs' headings, "### 48. Green (R) ...": each number's title
std::map<std::string, std::string> walkthroughs() {
	std::map<std::string, std::string> out;
	std::istringstream doc(pupil::read("docs/roadmap/PUZZLE_WALKTHROUGHS.md"));
	const std::regex heading(R"(^### (\d+[a-z]?)\. (.*?) \((I|R|T|S)\))"); // (Stage 1470: "19a" too)
	for (std::string line; std::getline(doc, line);) {
		std::smatch m;
		if (std::regex_search(line, m, heading)) {
			out[m[1].str()] = m[2].str();
		}
	}
	return out;
}

} // namespace

TEST_CASE("puzzle numbers: each puzzle has its walk-through's number and title, no two the same (Stage 1365)") {
	const std::map<std::string, std::string> walks = walkthroughs();
	REQUIRE(walks.size() >= 77);
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	std::set<std::string> seen; // (Stage 1470: "19" and "19a" two)
	for (const nlohmann::json &e : catalogue.at("experiments")) {
		const std::string id = e.at("id").get<std::string>(), title = e.at("title").get<std::string>();
		CAPTURE(id);
		REQUIRE_MESSAGE(e.contains("number"), id << " has no number");
		const std::string n = e.at("number").is_string() ? e.at("number").get<std::string>() : std::to_string(e.at("number").get<int>());
		CHECK_MESSAGE(seen.insert(n).second, "two puzzles are number " << n);
		REQUIRE_MESSAGE(walks.count(n) > 0, "no walk-through " << n);
		CHECK_MESSAGE(walks.at(n) == title, "walk-through " << n << " is \"" << walks.at(n) << "\", the game's \"" << title << "\"");
	}
}

TEST_CASE("puzzle numbers: the list and the card show a puzzle's number before its title, at a person's pace (Stage 1365)") {
	std::string why;
	lab::Pupil p;
	p.ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(p.ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	p.frames(2);
	const auto click = [&](const std::string &what) {
		lab::TutorialGesture g;
		g.what = what;
		REQUIRE_MESSAGE(p.person(g, why), what << ": " << why);
		p.frames(10);
	};
	click("menu:experiments");
	click("menu:puzzles");
	CHECK(p.drawn("1. Three liquids, three cups")); // the list's first row (a row far down is not in sight)
	const auto listed = p.ui->puzzle_list();
	const auto green = std::find_if(listed.begin(), listed.end(), [](const lab::PuzzleView &v) { return v.id == "green"; });
	REQUIRE(green != listed.end());
	CHECK(green->title == "48. Green");
	const auto lettered = std::find_if(listed.begin(), listed.end(), [](const lab::PuzzleView &v) { return v.id == "heavier_water"; });
	REQUIRE(lettered != listed.end());
	CHECK(lettered->title == "19a. Heavier water"); // (Stage 1470) a puzzle put between two, by its letter
	click("experiment:blue_yellow_blue");
	float hx = 960.0f, hy = 540.0f;
	CHECK(reach::rest_on_help(*p.ui, "", hx, hy)); // (Stage 1382) its help card, folded to its tab: the tab first
	CHECK(p.drawn("43. Blue, yellow, blue")); // its help card
}
