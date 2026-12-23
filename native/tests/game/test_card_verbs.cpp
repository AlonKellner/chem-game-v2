// The cards' verbs match the lab's gestures (GAME_SPEC §13, "Gestures"): a drag over an item moves nothing, so a card
// never says "drag" for what its own play carries.
#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using json = nlohmann::json;

namespace {

json parsed(const std::filesystem::path &path) {
	std::ifstream f(path);
	std::stringstream s;
	s << f.rdbuf();
	return json::parse(s.str());
}

// whether the step's play carries a thing: a "drag" gesture from an item (the screen's two clicks)
bool carries(const json &step) {
	const json play = step.value("play", json::array());
	return std::any_of(play.begin(), play.end(), [](const json &g) { return g.contains("drag") && g["drag"][0].get<std::string>().starts_with("item:"); });
}

// every "drag" of `text` that names no control within its next three words of the same clause
std::vector<std::string> drags_of_things(const std::string &text) {
	std::string t = text;
	std::transform(t.begin(), t.end(), t.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; });
	std::vector<std::string> out;
	for (size_t at = t.find("drag"); at != std::string::npos; at = t.find("drag", at + 4)) {
		std::stringstream clause(t.substr(at, t.find_first_of(".,;:", at) - at));
		std::string word;
		clause >> word; // "drag", "dragging"
		bool control = false;
		for (int k = 0; k < 3 && clause >> word; ++k) {
			for (const char *c : { "slider", "valve", "tap", "handle", "wavelength" }) {
				control = control || word == c;
			}
		}
		if (!control) {
			out.push_back(text.substr(at, 40));
		}
	}
	return out;
}

} // namespace

TEST_CASE("cards: a step whose play carries a thing says drag only of a control (Stage 1033)") {
	// the rule fires on what the playtests found, and passes what the lab does take as a drag
	CHECK(drags_of_things("Drag the lid onto the crucible.").size() == 1);
	CHECK(drags_of_things("Drag the crucible back to the bench, the burner under it, and open the valve fully.").size() == 1);
	CHECK(drags_of_things("Right-click the beaker. Drag the menu's slider to 5 mL; drag its valve shut.").empty());
	int steps = 0, carrying = 0;
	for (const auto &file : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/tutorials")) {
		const json tutorial = parsed(file.path());
		int n = 0;
		for (const json &step : tutorial.at("steps")) {
			++n;
			++steps;
			if (!carries(step)) {
				continue;
			}
			++carrying;
			for (const char *field : { "title", "text", "why" }) {
				for (const std::string &said : drags_of_things(step.value(field, std::string()))) {
					FAIL_CHECK(file.path().filename().string() << " step " << n << " " << field << ": \"" << said << "\"");
				}
			}
		}
	}
	CHECK(steps > 500);
	CHECK(carrying > 100);
}

TEST_CASE("free lab: its bench is the interactive bench and a bottle of water in Supplies (Stage 1033)") {
	const std::string benches = std::string(CHEM_REPO_ROOT) + "/data/benches/";
	json lab = parsed(benches + "lab.json");
	json free = parsed(benches + "free_lab.json");
	const json water = free.at("items").back();
	CHECK(water.at("id") == "water_bottle");
	for (const json &goal : free.at("goals")) {
		CHECK(goal.at("id") != water.at("id")); // (a goal's name would take the copy's)
	}
	CHECK_FALSE(water.contains("at")); // (in Supplies)
	CHECK(water.at("contents").contains("water"));
	free["items"].erase(free["items"].size() - 1);
	lab.erase("note");
	free.erase("note");
	CHECK(free == lab);
}
