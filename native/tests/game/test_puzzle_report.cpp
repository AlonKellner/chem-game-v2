// A puzzle's report at its close, and the puzzle's own journal (Stage 1482, GAME_SPEC §13.7 "A puzzle's report";
// docs/TDD_1482_PUZZLE_REPORT.md; Playtest's items 6 and 7). A puzzle closed (solved, or left for another) tells what was
// solved, each goal and its reading, the time on the bench and the steps, refusals and undos. Each lab placed names its
// puzzle in the one journal, so a puzzle's own journal is its runs of records, and replays alone.
#include "lab/journal.hpp"
#include "lab/lab.hpp"
#include "lab/text_player.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

// a screen that records, as the game's host and the text player do
std::unique_ptr<lab::Ui> screen() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	ui->record("test_puzzle_report");
	ui->frame(1.0 / 60.0);
	return ui;
}

void frames(lab::Ui &ui, int n) {
	for (int f = 0; f < n; ++f) {
		ui.frame(1.0 / 60.0);
	}
}

bool there(lab::Ui &ui, const std::string &what) {
	float x = 0.0f, y = 0.0f;
	return ui.locate(what, x, y);
}

// at a person's pace: the hand glides from the middle of the screen to the name over half a second, then presses
void glide_press(lab::Ui &ui, const std::string &what) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(ui.locate(what, x, y), "not on the screen: " << what);
	for (int f = 1; f <= 30; ++f) {
		const float s = static_cast<float>(f) / 30.0f;
		ui.pointer(960.0f + (x - 960.0f) * s, 540.0f + (y - 540.0f) * s, false);
		frames(ui, 1);
	}
	ui.pointer(x, y, true);
	frames(ui, 1);
	ui.pointer(x, y, false);
	frames(ui, 10);
}

std::optional<std::string> said(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e.value;
		}
	}
	return std::nullopt;
}

bool has(const std::optional<std::string> &s, const std::string &part) {
	return s && s->find(part) != std::string::npos;
}

std::string title_of(lab::Ui &ui, const std::string &id) {
	for (const lab::PuzzleView &p : ui.puzzle_list()) {
		if (p.id == id) {
			return p.title;
		}
	}
	return {};
}

// a puzzle opened from the puzzles' list, as a hand opens it
void open_by_hand(lab::Ui &ui, const std::string &id) {
	glide_press(ui, "menu:experiments");
	if (!there(ui, "experiment:" + id)) {
		glide_press(ui, "menu:puzzles");
	}
	glide_press(ui, "experiment:" + id);
	REQUIRE(ui.experiment() == id);
}

bool command(lab::Ui &ui, const nlohmann::json &c) {
	std::string why;
	const bool ok = ui.lab().command(c.dump(), why);
	ui.frame(1.0 / 60.0);
	return ok;
}

// puzzle 1 solved by its walk-through's pours, as commands
void solve_pour_apart(lab::Ui &ui) {
	const auto pour = [](const char *from, const char *to, double ml) {
		nlohmann::json c{ { "do", "pour" }, { "from", from }, { "to", to } };
		c[ml > 0.0 ? "ml" : "all"] = ml > 0.0 ? nlohmann::json(ml) : nlohmann::json(true);
		return c;
	};
	const nlohmann::json wait{ { "do", "wait" }, { "seconds", 60 } };
	for (const nlohmann::json &c : { pour("acid", "cup_a", 0), wait, pour("layers", "cup_c", 28), pour("layers", "cup_b", 0), wait }) {
		REQUIRE_MESSAGE(command(ui, c), c.dump());
	}
	frames(ui, 10);
}

// the journal's records, parsed, the header first
std::vector<nlohmann::json> records(const std::string &journal) {
	std::vector<nlohmann::json> out;
	std::istringstream in(journal);
	std::string line;
	while (std::getline(in, line)) {
		if (!line.empty()) {
			out.push_back(nlohmann::json::parse(line, nullptr, false));
		}
	}
	return out;
}

} // namespace

TEST_CASE("puzzle report: a solve closes the puzzle with a report: solved, each goal and its reading, the time on the bench, the steps; its card says it and closes (Stage 1482)") {
	std::unique_ptr<lab::Ui> ui = screen();
	open_by_hand(*ui, "pour_apart");
	CHECK(ui->puzzle_reports().empty());
	ui->take_spoken();

	solve_pour_apart(*ui);
	const std::vector<lab::PuzzleReport> reports = ui->puzzle_reports();
	REQUIRE(reports.size() == 1);
	const lab::PuzzleReport &r = reports[0];
	CHECK(r.puzzle == "pour_apart");
	CHECK(r.title == title_of(*ui, "pour_apart"));
	CHECK(r.closed == "solved");
	CHECK(r.solved);
	REQUIRE(r.goals.size() == 3);
	for (const lab::PuzzleReport::GoalLine &g : r.goals) {
		CHECK_MESSAGE(g.met, g.name);
		CHECK_MESSAGE(!g.readings.empty(), g.name);
		for (const std::string &reading : g.readings) {
			CHECK_MESSAGE(reading.rfind("now ", 0) == 0, g.name << ": " << reading);
		}
	}
	CHECK(r.bench_s >= 120.0); // the solve's two waits of a minute, on the lab's clock
	CHECK(r.screen_s > 0.0);
	CHECK(r.steps >= 5);
	CHECK(r.refused == 0);
	CHECK(r.undos == 0);

	// the card over the bench, in words, and said once
	CHECK(has(said(*ui, "puzzle-report"), "Solved"));
	CHECK(has(said(*ui, "puzzle-report"), r.title));
	CHECK(has(said(*ui, "puzzle-report"), "Goals"));
	CHECK(has(ui->take_spoken(), "Report: "));
	CHECK(ui->take_spoken().find("Report: ") == std::string::npos);
	frames(*ui, 30);
	CHECK(ui->puzzle_reports().size() == 1); // solved still: one report a visit
	glide_press(*ui, "puzzle-report:close");
	CHECK_FALSE(there(*ui, "puzzle-report"));
}

TEST_CASE("puzzle report: a puzzle left unsolved for another reports it: left, a goal not met, its steps; a refusal counts as refused and a restore as an undo; the card stands over the new bench (Stage 1482)") {
	std::unique_ptr<lab::Ui> ui = screen();
	open_by_hand(*ui, "one_cup_short");
	CHECK(command(*ui, { { "do", "trash" }, { "item", "cup_c" } }));
	CHECK_FALSE(command(*ui, { { "do", "pour" }, { "from", "no_such_cup" }, { "to", "cup_a" }, { "all", true } }));
	CHECK(command(*ui, { { "do", "restore" } })); // the undo key's command: cup C back from the trash
	frames(*ui, 10);
	CHECK(ui->puzzle_reports().empty()); // a puzzle open, not solved: nothing to report yet

	open_by_hand(*ui, "two_in_one");
	const std::vector<lab::PuzzleReport> reports = ui->puzzle_reports();
	REQUIRE(reports.size() == 1);
	const lab::PuzzleReport &r = reports[0];
	CHECK(r.puzzle == "one_cup_short");
	CHECK(r.closed == "left");
	CHECK_FALSE(r.solved);
	CHECK(std::any_of(r.goals.begin(), r.goals.end(), [](const lab::PuzzleReport::GoalLine &g) { return !g.met; }));
	CHECK(r.steps >= 3);
	CHECK(r.refused == 1);
	CHECK(r.undos == 1);
	CHECK(has(said(*ui, "puzzle-report"), "Left"));
	CHECK(has(said(*ui, "puzzle-report"), r.title));
	CHECK(ui->experiment() == "two_in_one"); // over the bench just opened
	glide_press(*ui, "puzzle-report:close");
	CHECK_FALSE(there(*ui, "puzzle-report"));
	CHECK(ui->experiment() == "two_in_one");
}

TEST_CASE("puzzle journal: each puzzle keeps its own: only its records, opened at its own bench, replayed alone; the procedure names only the shown puzzle (Stage 1482)") {
	std::unique_ptr<lab::Ui> ui = screen();
	std::string why;
	REQUIRE_MESSAGE(ui->choose("pour_apart", why), why);
	frames(*ui, 2);
	CHECK(command(*ui, { { "do", "pour" }, { "from", "acid" }, { "to", "cup_a" }, { "all", true } }));
	REQUIRE_MESSAGE(ui->choose("one_cup_short", why), why);
	frames(*ui, 2);
	CHECK(command(*ui, { { "do", "trash" }, { "item", "cup_c" } }));
	frames(*ui, 2);

	const auto held_to = [&](const std::string &id, const std::string &own, const std::string &other) {
		const std::string journal = ui->puzzle_journal(id);
		const std::vector<nlohmann::json> rs = records(journal);
		REQUIRE_MESSAGE(rs.size() >= 3, id);
		CHECK(rs[0].value("format", "") == "chem-journal/1");
		REQUIRE(rs[1].value("r", "") == "open"); // it begins where its bench was placed
		bool did = false;
		for (size_t k = 1; k < rs.size(); ++k) {
			if (rs[k].value("r", "") == "open") {
				CHECK_MESSAGE(rs[k].value("puzzle", "") == id, rs[k].value("why", ""));
			}
			if (rs[k].value("r", "") == "cmd" && rs[k].contains("do")) {
				const std::string verb = rs[k]["do"].value("do", "");
				did = did || verb == own;
				CHECK_MESSAGE(verb != other, id << " holds the other puzzle's " << other);
			}
		}
		CHECK_MESSAGE(did, id << " holds its own " << own);
		std::string unread;
		std::unique_ptr<lab::Replay> replay = lab::Replay::open(journal, unread);
		REQUIRE_MESSAGE(replay != nullptr, unread);
		CHECK_MESSAGE(replay->verify(), id << ": " << replay->difference());
	};
	held_to("pour_apart", "pour", "trash");
	held_to("one_cup_short", "trash", "pour");
	CHECK(ui->puzzle_journal("two_in_one").empty()); // never opened

	// the one journal names both; the lab report's procedure, only the puzzle shown
	const std::string whole = ui->take_journal();
	CHECK(whole.find("\"puzzle\":\"pour_apart\"") != std::string::npos);
	CHECK(whole.find("\"puzzle\":\"one_cup_short\"") != std::string::npos);
	const std::vector<lab::ProcedureEntry> steps = ui->procedure();
	REQUIRE_FALSE(steps.empty());
	for (const lab::ProcedureEntry &e : steps) {
		CHECK_MESSAGE(e.puzzle == "one_cup_short", e.command);
	}
}

TEST_CASE("puzzle report by text: the line that solves says the report as news, and the card is read (Stage 1482)") {
	std::unique_ptr<lab::Ui> ui = screen();
	std::string why;
	REQUIRE_MESSAGE(ui->choose("pour_apart", why), why);
	lab::TextPlayer player(std::move(ui), {}, "test");
	solve_pour_apart(player.ui());
	const std::string news = player.act("wait 1");
	CHECK(has(news, "Report: "));
	CHECK(has(news, "Solved"));
	CHECK(has(player.read(), title_of(player.ui(), "pour_apart")));
	CHECK(has(player.look(), "puzzle-report:close"));
}
