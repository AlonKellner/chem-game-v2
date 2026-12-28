// Each puzzle carries its label in the walk-throughs (GAME_SPEC §13.7 Puzzles; Stage 1365: walk-through 48 is Green), held with
// its title to docs/roadmap/PUZZLE_WALKTHROUGHS.md; since Stage 1648 (the user, 2026-12-27) the screen numbers a puzzle by its
// place in the list, 1 to N ("45. Green"), and docs/roadmap/PUZZLE_PLACES.md maps the two.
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
#include <vector>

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

TEST_CASE("puzzle numbers: the screen numbers a puzzle by its place in the list, whole and in order, whatever the docs' label (Stage 1648)") {
	std::string why;
	lab::Pupil p;
	p.ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(p.ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	p.frames(2);
	const auto listed = p.ui->puzzle_list();
	REQUIRE(listed.size() >= 70);
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	for (size_t i = 0; i < listed.size(); ++i) {
		const std::string place = std::to_string(i + 1) + ". ";
		CHECK_MESSAGE(listed[i].title.rfind(place, 0) == 0, listed[i].id << " is at place " << i + 1 << ": \"" << listed[i].title << "\"");
		CHECK_MESSAGE(listed[i].title.find_first_of("abcdefghijklmnopqrstuvwxyz", 0) > place.size() - 1, "no lettered number: " << listed[i].title);
		CHECK_MESSAGE(listed[i].id == catalogue.at("experiments")[i].at("id").get<std::string>(), "the list is the catalogue's order");
	}
	CHECK(listed.front().title == "1. Carry it safely");
	const auto click = [&](const std::string &what) {
		lab::TutorialGesture g;
		g.what = what;
		REQUIRE_MESSAGE(p.person(g, why), what << ": " << why);
		p.frames(10);
	};
	click("menu:experiments");
	click("menu:puzzles");
	CHECK(p.drawn("1. Carry it safely")); // the list's first row (a row far down is not in sight)
	const auto blue = std::find_if(listed.begin(), listed.end(), [](const lab::PuzzleView &v) { return v.id == "blue_yellow_blue"; });
	REQUIRE(blue != listed.end());
	click("experiment:blue_yellow_blue");
	float hx = 960.0f, hy = 540.0f;
	CHECK(reach::rest_on_help(*p.ui, "", hx, hy)); // (Stage 1382) its help card, folded to its tab: the tab first
	CHECK(p.drawn(blue->title)); // its help card, by the place it has
}

TEST_CASE("puzzle numbers: a puzzle taken out of the catalogue renumbers all those after it, and one put in takes its place (Stage 1648)") {
	nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	auto &list = catalogue.at("experiments");
	const std::string gone = list[3].at("id").get<std::string>(), after = list[4].at("id").get<std::string>();
	list.erase(list.begin() + 3);
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(catalogue.dump(), why, data_file), why);
	const auto listed = ui->puzzle_list();
	REQUIRE(listed.size() == list.size());
	CHECK(listed[3].id == after);
	CHECK(listed[3].title.rfind("4. ", 0) == 0); // what was fifth is fourth now, with no gap
	CHECK(std::none_of(listed.begin(), listed.end(), [&](const lab::PuzzleView &v) { return v.id == gone; }));
	for (size_t i = 0; i < listed.size(); ++i) {
		CHECK_MESSAGE(listed[i].title.rfind(std::to_string(i + 1) + ". ", 0) == 0, listed[i].title); // every row after the gap too
	}
	// one put in: the first two swapped, and each takes the other's place
	nlohmann::json swapped = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	std::swap(swapped.at("experiments")[0], swapped.at("experiments")[1]);
	auto other = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(other != nullptr, why);
	REQUIRE_MESSAGE(other->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(other->puzzles(swapped.dump(), why, data_file), why);
	const auto moved = other->puzzle_list();
	CHECK(moved[0].id == "pour_apart");
	CHECK(moved[0].title == "1. The top layer first");
	CHECK(moved[1].id == "carry_safely");
	CHECK(moved[1].title == "2. Carry it safely");
}

TEST_CASE("puzzle numbers: docs/roadmap/PUZZLE_PLACES.md maps each place to its walk-through label, id and title, as data/puzzles.json has them (Stage 1648)") {
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	std::istringstream doc(pupil::read("docs/roadmap/PUZZLE_PLACES.md"));
	std::vector<std::string> rows;
	for (std::string line; std::getline(doc, line);) {
		if (line.rfind("| ", 0) == 0 && line.find("| place ") != 0) {
			rows.push_back(line);
		}
	}
	REQUIRE(rows.size() == catalogue.at("experiments").size());
	for (size_t i = 0; i < rows.size(); ++i) {
		const nlohmann::json &e = catalogue.at("experiments")[i];
		const std::string n = e.at("number").is_string() ? e.at("number").get<std::string>() : std::to_string(e.at("number").get<int>());
		const std::string want = "| " + std::to_string(i + 1) + " | " + n + " | " + e.at("id").get<std::string>() + " | " + e.at("title").get<std::string>() + " |";
		CHECK_MESSAGE(rows[i] == want, "the map says " << rows[i] << ", the catalogue " << want << ": python3 -I tools/puzzle_places.py --write");
	}
}
