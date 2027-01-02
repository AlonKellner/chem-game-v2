// The puzzles from the first to the last on one screen (Stage 1879, GAME_SPEC §13.7 "In sequence"; the user, 2026-12-28:
// "one end to end run through all puzzles"): each is opened by the button a solved puzzle shows, pressed by a hand that
// glides to it, and the progress is carried along. In the gate every puzzle is given as solved and only the way from one to
// the next is played. With LAB_PLAYTHROUGH=1 (Playtest's weekly run, on GitHub's runners) each is locked until its written
// solution (PZ1's) has solved it on that same screen.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <chrono>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

void frames(lab::Ui &ui, int n) {
	for (int f = 0; f < n; ++f) {
		ui.frame(1.0 / 60.0);
	}
}

// the hand glides 0.5 s from the screen's middle to the name and presses it; false where it is not on the screen
bool glide_press(lab::Ui &ui, const std::string &what) {
	float fx = 960.0f, fy = 540.0f, x = 0.0f, y = 0.0f;
	reach::rest_on_pill(ui, what, fx, fy);
	reach::rest_on_help(ui, what, fx, fy);
	if (!ui.locate(what, x, y)) {
		return false;
	}
	for (int f = 1; f <= 30; ++f) {
		const float s = static_cast<float>(f) / 30.0f;
		ui.pointer(fx + (x - fx) * s, fy + (y - fy) * s, false);
		frames(ui, 1);
	}
	ui.pointer(x, y, true);
	frames(ui, 1);
	ui.pointer(x, y, false);
	frames(ui, 30);
	return true;
}

// a puzzle's first written solution, its steps given to the lab; "" done, else what was refused
std::string play_solution(lab::Ui &ui, const nlohmann::json &given) {
	const nlohmann::json steps = given.is_object() ? given.at("ways").begin().value() : given;
	for (nlohmann::json step : steps) {
		if (step.contains("weigh") && step.contains("as")) {
			continue; // (read off by PZ1)
		}
		if (step.contains("expect")) {
			continue;
		}
		const bool optional = step.value("optional", false);
		step.erase("optional");
		if (std::string why; !ui.lab().command(step.dump(), why) && !optional) {
			return step.dump() + " refused: " + why;
		}
		ui.frame(1.0 / 60.0);
	}
	frames(ui, 40); // (the button fades in)
	return {};
}

} // namespace

TEST_CASE("playthrough: every puzzle on one screen from the first to the last, each opened by the next puzzle's button, its progress carried (Stage 1879)") {
	const char *asked = std::getenv("LAB_PLAYTHROUGH");
	const bool solving = asked != nullptr && std::string(asked) == "1";
	const nlohmann::json solutions = nlohmann::json::parse(pupil::read("native/tests/data/puzzle_solutions.json")).at("solutions");
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	std::vector<std::string> ids;
	nlohmann::json progress{ { "format", "chem-progress/1" }, { "done", nlohmann::json::array() }, { "in_order", true } };
	for (const lab::PuzzleView &p : ui->puzzle_list()) {
		ids.push_back(p.id);
		if (!solving) {
			progress["done"].push_back(p.id);
		}
	}
	REQUIRE(ids.size() >= 80); // (a run over none would pass)
	REQUIRE_MESSAGE(ui->set_progress(progress.dump(), why), why);
	REQUIRE_MESSAGE(ui->choose(ids.front(), why), why);
	frames(*ui, 30);
	size_t went = 0;
	for (size_t n = 0; n < ids.size(); ++n) {
		const auto began = std::chrono::steady_clock::now();
		REQUIRE_MESSAGE(ui->experiment() == ids[n], "place " << n + 1 << ": " << ids[n] << " was to be open, and " << ui->experiment() << " is");
		if (solving) {
			CHECK_FALSE_MESSAGE(ui->puzzle_list()[n].solved, ids[n] << " solved before it is played");
			const std::string refused = play_solution(*ui, solutions.at(ids[n]));
			CHECK_MESSAGE(refused.empty(), ids[n] << ": " << refused);
			CHECK_MESSAGE(ui->puzzle_list()[n].solved, ids[n] << " not solved by its solution, on a screen that came to it from the one before");
			MESSAGE("playthrough " << n + 1 << " " << ids[n] << (ui->puzzle_list()[n].solved ? " solved, " : " NOT SOLVED, ")
								   << std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count() << " s");
		}
		if (n + 1 == ids.size()) {
			break;
		}
		const std::string next = solving ? "puzzle:next_solved" : "puzzle:next";
		const bool pressed = glide_press(*ui, next);
		CHECK_MESSAGE(pressed, ids[n] << ": no " << next << " on the screen");
		if (ui->experiment() == ids[n + 1]) {
			++went;
		} else { // (told, and the run goes on: one that stops a player is no reason to leave the rest unplayed)
			CHECK_MESSAGE(false, ids[n] << ": the press on " << next << " did not open " << ids[n + 1] << ": " << ui->message());
			nlohmann::json let = nlohmann::json::parse(ui->progress());
			let["reached"] = ids[n + 1];
			REQUIRE_MESSAGE(ui->set_progress(let.dump(), why), why);
			REQUIRE_MESSAGE(ui->choose(ids[n + 1], why), why);
			frames(*ui, 30);
		}
	}
	CHECK(went + 1 == ids.size());
}
