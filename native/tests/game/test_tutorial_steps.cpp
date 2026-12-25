// A step's words (GAME_SPEC §13.2), from two Playtest findings (Stage 1363): a step that opens an item's valve names
// the gesture that shows the valve, and "Not now" says what is left of a step, not the parts already done.
#include <doctest/doctest.h>
#include "pupil.hpp"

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

TEST_CASE("oxygen_chlorate: the crucible put on the balance, Not now says only what is left, the \"+ mass\" (Stage 1363)") {
	pupil::Pupil p("data/benches/oxygen_chlorate.json", "data/tutorials/oxygen_chlorate.json");
	// the lid on the crucible, then the crucible on the balance, as a person carries them: each step's own first gesture
	REQUIRE(p.tutorial().title == "The lid on the crucible");
	p.person(p.ui->tutorial()->gestures().at(0));
	REQUIRE(p.tutorial().title == "Weighed empty");
	const lab::TutorialGesture weighed = p.ui->tutorial()->gestures().at(0);
	REQUIRE(weighed.what == "item:crucible");
	REQUIRE(weighed.to == "item:scale");
	p.person(weighed);
	REQUIRE(p.tutorial().title == "Weighed empty");
	REQUIRE(p.tutorial().checks.size() == 2);
	REQUIRE(p.tutorial().checks[0].done);
	REQUIRE_FALSE(p.tutorial().checks[1].done);
	// the card keeps its whole step; what is left of it leaves out the weighing done
	CHECK(p.tutorial().text.starts_with("Pick up the crucible"));
	CHECK(p.tutorial().left == "Right-click the balance and click \"+ mass\": the first weighing.");
	// a gesture the step does not ask for, as a person makes it: refused, saying only the "+ mass"
	lab::TutorialGesture other; // the manganese dioxide set on a free square: the drop is refused
	other.drag = true;
	other.what = "item:dioxide";
	other.to = "square:30,28"; // (where the lid stood: free, and in sight)
	p.person(other);
	const std::string said = p.ui->message();
	CHECK_MESSAGE(said.starts_with("Not now"), said);
	CHECK_MESSAGE(said.find("+ mass") != std::string::npos, said);
	CHECK_MESSAGE(said.find("Pick up the crucible") == std::string::npos, said);
	CHECK_MESSAGE(said.find("click the balance.") == std::string::npos, said);
	CHECK(p.tutorial().title == "Weighed empty");
}

TEST_CASE("a step's parts: what is left leaves out a part only where every check it asks for holds (Stage 1363)") {
	// a step of three parts, each named by its check's words: the burner chosen, its valve open, the clock at 60x
	lab::ItemView burner;
	burner.id = "burner";
	burner.kind = "burner";
	lab::LabView bench;
	bench.items = { burner };
	std::string why;
	const std::unique_ptr<lab::Tutorial> t = lab::Tutorial::open(R"({"format": "chem-tutorial/1", "steps": [
		{"title": "Heat", "text": "Right-click the burner to choose it. Then drag its valve fully open; click 60x on the clock.",
		 "checks": [{"text": "the burner chosen", "when": {"selected": "burner"}}, {"text": "the valve fully open", "when": {"item": "burner", "valve_at_least": 0.9}},
			{"text": "the clock at 60x", "when": {"speed_at_least": 60}}],
		 "play": [{"click": "item:burner"}, {"click": "valve:burner@1"}, {"click": "speed:60"}]},
		{"title": "Done", "text": "Wait.", "checks": [{"text": "never", "when": {"speed_at_least": 1000}}]}]})",
		bench, why);
	REQUIRE_MESSAGE(t != nullptr, why);
	const auto left = [&](bool chosen, double valve, double speed) {
		lab::LabView v = bench;
		v.items[0].valve = valve;
		lab::TutorialScreen screen;
		screen.selected = chosen ? "burner" : "";
		screen.speed = speed;
		t->restart();
		t->follow(v, screen);
		return t->view().left;
	};
	const std::string all = "Right-click the burner to choose it. Then drag its valve fully open; click 60x on the clock.";
	CHECK(left(false, 0.0, 1.0) == all); // nothing done: all of it
	CHECK(left(true, 0.0, 1.0) == "Then drag its valve fully open; click 60x on the clock.");
	CHECK(left(true, 1.0, 1.0) == "Click 60x on the clock."); // its first letter a sentence's
	CHECK(left(false, 1.0, 1.0) == "Right-click the burner to choose it. Click 60x on the clock.");
	CHECK(left(false, 0.0, 60.0) == "Right-click the burner to choose it. Then drag its valve fully open."); // a clause's ";" ends it
	CHECK(t->view().text == all); // the card keeps its whole step
	// a part no check names stays; a check that names two parts as much keeps both while it is open (the burner chosen,
	// its valve shut)
	const std::unique_ptr<lab::Tutorial> u = lab::Tutorial::open(R"({"format": "chem-tutorial/1", "steps": [
		{"title": "Heat", "text": "The flask stands on the bench. Right-click the burner and set its valve open. Then drag its air collar, under the valve, open.",
		 "checks": [{"text": "the valve open", "when": {"item": "burner", "valve_at_least": 0.5}}, {"text": "the burner chosen", "when": {"selected": "burner"}}],
		 "play": [{"click": "item:burner"}, {"click": "valve:burner@1"}]},
		{"title": "Done", "text": "Wait.", "checks": [{"text": "never", "when": {"speed_at_least": 1000}}]}]})",
		bench, why);
	REQUIRE_MESSAGE(u != nullptr, why);
	lab::TutorialScreen chosen;
	chosen.selected = "burner";
	u->follow(bench, chosen); // chosen, its valve shut: the valve's two parts stay, and the first, that names no check

	CHECK(u->view().left == "The flask stands on the bench. Right-click the burner and set its valve open. Then drag its air collar, under the valve, open.");
}
