// The cards' verbs match the lab's gestures (GAME_SPEC §13, "Gestures"): a drag over an item moves nothing, so a card
// never says "drag" for what its own play carries.
#include <doctest/doctest.h>
#include "lab/conditions.hpp"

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

TEST_CASE("free lab: a bottle of water in Supplies, its id no goal's (Stage 1033)") {
	json lab = parsed(std::string(CHEM_REPO_ROOT) + "/data/benches/lab.json");
	const json *water = nullptr;
	for (const json &item : lab.at("items")) {
		if (item.at("id") == "water_bottle") water = &item;
	}
	REQUIRE(water != nullptr);
	for (const json &goal : lab.at("goals")) {
		CHECK(goal.at("id") != water->at("id")); // (a goal's name would take the copy's)
	}
	CHECK_FALSE(water->contains("at")); // (in Supplies)
	CHECK(water->at("contents").contains("water"));
}

TEST_CASE("a tap's check row shows how far it is open in %, as its panel does (Stage 1033)") {
	CHECK(lab::shown(lab::Quantity{ "burette", "tap", "g" }, 0.0) == "0.0 %");
	CHECK(lab::shown(lab::Quantity{ "burette", "tap", "g" }, 35.0) == "35.0 %");
}

// (Stage 1158; Playtest, q1073, flames 6: a check row read "now 2.00 mL" of a flame's load) every quantity the lab reads
// itself is shown in the unit it is named in (`lab::unit`), as Stage 1033 showed a tap in %
TEST_CASE("each quantity a check row shows is in its own unit: a flame's load in umol, not mL (Stage 1158)") {
	CHECK(lab::shown(lab::Quantity{ "burner", "flame_umol", "g" }, 2.0) == "2.00 umol");
	CHECK(lab::shown(lab::Quantity{ "burner", "flame_umol", "Na" }, 2.0) == "2.00 umol");
	for (const char *what : { "celsius", "gas_ml", "condensed_ml", "liquid_ml", "solid_ml", "mass_g", "kpa", "valve", "collar", "fill", "us_cm", "bubbles_cm", "reads_g", "mark_off_ml",
				 "scale_ml", "tap", "nm", "holder", "suspended", "cloud_ml", "boundary_ml", "drops_mm", "plunger_ml", "reading_c", "hand_n", "flame_umol", "rise_mm", "column_mm",
				 "head_mm", "volts", "amps", "set_volts", "set_amps" }) {
		const lab::Quantity q{ "it", what, "g" };
		const std::string u = lab::unit(q), s = lab::shown(q, 2.0);
		CAPTURE(what);
		CAPTURE(s);
		REQUIRE(!u.empty());
		CHECK(s.size() >= u.size());
		CHECK(s.compare(s.size() - u.size(), u.size(), u) == 0);
	}
}
