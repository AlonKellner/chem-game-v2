// Every puzzle can be solved (Stage 1439, GAME_SPEC §13.7 Puzzles, §18 PZ1; the user's R-PUZ-SEQ, stage B): each puzzle's
// walk-through as the lab's commands (native/tests/data/puzzle_solutions.json), played on the very bench the game opens
// for it (its catalogue entry, chosen on the screen), each command followed by a frame; at the end the screen has it
// solved. A puzzle the game lists without a solution here fails, so a new puzzle comes with its solution. So Playtest's
// players' failures are about teaching, never about a puzzle that cannot be finished.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <optional>
#include <set>
#include <string>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

std::unique_ptr<lab::Ui> screen() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	ui->frame(1.0 / 60.0);
	return ui;
}

bool solved(lab::Ui &ui, const std::string &id) {
	for (const lab::PuzzleView &p : ui.puzzle_list()) {
		if (p.id == id) {
			return p.solved;
		}
	}
	return false;
}

// what the goals and the vessels came to, where a solution falls short
std::string told(const lab::Lab &l) {
	std::string out;
	for (const lab::Goal &g : l.view().goals) {
		out += (g.game ? "goal " : "player's goal ") + g.id + (g.met ? " met\n" : " not met\n");
	}
	for (const lab::ItemView &it : l.view().items) {
		std::string said;
		for (const lab::SubstanceView &c : it.contents) {
			if (!c.wall && c.g > 1e-4) {
				said += " " + c.species + " " + std::to_string(c.g) + " g;";
			}
		}
		out += it.id + ":" + said + "\n";
	}
	return out;
}

} // namespace

TEST_CASE("puzzles: every puzzle the game lists has a solution, and it plays on the game's own bench to the puzzle solved (Stage 1439, PZ1)") {
	const nlohmann::json solutions = nlohmann::json::parse(pupil::read("native/tests/data/puzzle_solutions.json"));
	REQUIRE(solutions.value("format", "") == "chem-puzzle-solutions/1");
	const nlohmann::json &all = solutions.at("solutions");
	std::unique_ptr<lab::Ui> listed = screen();
	std::set<std::string> ids;
	for (const lab::PuzzleView &p : listed->puzzle_list()) {
		ids.insert(p.id);
		CHECK_MESSAGE(all.contains(p.id), p.title << " (" << p.id << ") has no solution");
	}
	for (const auto &[id, steps] : all.items()) {
		CHECK_MESSAGE(ids.count(id) == 1, id << ": a solution for no puzzle the game lists");
	}
	for (const lab::PuzzleView &p : listed->puzzle_list()) {
		if (!all.contains(p.id)) {
			continue;
		}
		std::unique_ptr<lab::Ui> ui = screen();
		std::string why;
		REQUIRE_MESSAGE(ui->choose(p.id, why), p.id << ": " << why);
		ui->frame(1.0 / 60.0);
		REQUIRE_FALSE_MESSAGE(solved(*ui, p.id), p.title << " solved before it is played");
		bool played = true;
		for (nlohmann::json step : all.at(p.id)) {
			// (a step marked "optional": one a hand takes only where it can, a solid tipped after only if some is left)
			const bool optional = step.value("optional", false);
			step.erase("optional");
			if (!ui->lab().command(step.dump(), why) && !optional) {
				played = false;
				FAIL_CHECK(p.title << ": " << step.dump() << " refused: " << why);
				break;
			}
			ui->frame(1.0 / 60.0);
		}
		for (int f = 0; f < 10; ++f) {
			ui->frame(1.0 / 60.0);
		}
		CHECK_MESSAGE((!played || solved(*ui, p.id)), p.title << " (" << p.id << ") not solved by its solution:\n" << told(ui->lab()));
	}
}

TEST_CASE("puzzles: PZ1 fires: a solution cut short, or a step the bench refuses, does not solve its puzzle (Stage 1439)") {
	const nlohmann::json solutions = nlohmann::json::parse(pupil::read("native/tests/data/puzzle_solutions.json"));
	nlohmann::json cut = solutions.at("solutions").at("pour_apart");
	REQUIRE(cut.size() >= 2);
	cut.erase(cut.end() - 2, cut.end()); // (the last pour and its wait gone)
	std::unique_ptr<lab::Ui> ui = screen();
	std::string why;
	REQUIRE(ui->choose("pour_apart", why));
	for (const nlohmann::json &step : cut) {
		REQUIRE_MESSAGE(ui->lab().command(step.dump(), why), why);
		ui->frame(1.0 / 60.0);
	}
	for (int f = 0; f < 10; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK_FALSE(solved(*ui, "pour_apart"));
	CHECK_FALSE(ui->lab().command(R"({"do": "pour", "from": "no_such_cup", "to": "cup_a", "all": true})", why)); // (refused: the check fails it)
}
