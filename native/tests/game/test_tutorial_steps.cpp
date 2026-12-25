// A step's words (GAME_SPEC §13.2), from a Playtest finding (Stage 1363): a step that opens an item's valve names the
// gesture that shows the valve.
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

// (Stage 1363) The gesture that shows an item's valve, as a card names it: today the right button on the item opens
// its details, where the valve's slider is (ui_press.cpp, Stage 1028). The one place it is written: Screen's knob
// (Stage 779) changes it here.
constexpr std::string_view SHOWS_VALVE = "right-click";

std::string lowered(std::string s) {
	std::transform(s.begin(), s.end(), s.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; });
	return s;
}

// the item a step's play opens a valve of ("valve:<id>@<share>", the share above 0), "" for none
std::string opens_valve_of(const json &step) {
	const json play = step.contains("play") && step["play"].is_array() ? step["play"] : json::array();
	for (const json &g : play) {
		const std::string click = g.contains("click") ? g["click"].get<std::string>() : std::string();
		const size_t at = click.find('@');
		if (click.starts_with("valve:") && at != std::string::npos && std::stod(click.substr(at + 1)) > 0.0) {
			return click.substr(6, at - 6);
		}
	}
	return {};
}

// whether `text` names the gesture on the item `id`: SHOWS_VALVE, then within its clause a word of the id's ("burner"
// of "burner_a", "lamp" of "lamp_h")
bool names_gesture(const std::string &text, const std::string &id) {
	const std::string t = lowered(text);
	std::vector<std::string> words;
	std::stringstream ids(lowered(id));
	for (std::string w; std::getline(ids, w, '_');) {
		if (w.size() > 1) {
			words.push_back(w);
		}
	}
	for (size_t at = t.find(SHOWS_VALVE); at != std::string::npos; at = t.find(SHOWS_VALVE, at + 1)) {
		const std::string clause = t.substr(at, t.find_first_of(".,;:", at) - at);
		if (std::any_of(words.begin(), words.end(), [&](const std::string &w) { return clause.find(w) != std::string::npos; })) {
			return true;
		}
	}
	return false;
}

json parsed(const std::filesystem::path &path) {
	std::ifstream f(path);
	std::stringstream s;
	s << f.rdbuf();
	return json::parse(s.str());
}

} // namespace

TEST_CASE("cards: a step that opens an item's valve names the gesture that shows the valve (Stage 1363)") {
	// the rule fires on what three players could not follow (demo step 30), and passes what names it
	CHECK_FALSE(names_gesture("Choose the burner and open its valve all the way.", "burner"));
	CHECK_FALSE(names_gesture("Right-click the beaker and click \"stir\". Open the burner's valve.", "burner"));
	CHECK(names_gesture("Right-click the burner, then open its valve all the way.", "burner"));
	CHECK(names_gesture("Right-click each burner to choose it, then drag its valve to about a quarter open.", "burner_a"));
	CHECK(names_gesture("Right-click the hydrogen lamp and drag its power up.", "lamp_h"));
	int steps = 0, opening = 0;
	for (const auto &file : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/tutorials")) {
		const json tutorial = parsed(file.path());
		int n = 0;
		for (const json &step : tutorial.at("steps")) {
			++n;
			++steps;
			const std::string id = opens_valve_of(step);
			if (id.empty()) {
				continue;
			}
			++opening;
			if (!names_gesture(step.value("text", std::string()), id)) {
				FAIL_CHECK(file.path().filename().string() << " step " << n << " opens " << id << "'s valve and does not say \"" << SHOWS_VALVE << "\" it: \""
														   << step.value("text", std::string()) << "\"");
			}
		}
	}
	CHECK(steps > 500);
	CHECK(opening > 30);
}
