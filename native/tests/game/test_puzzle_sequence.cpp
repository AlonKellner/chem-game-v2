// The puzzles in sequence (Stage 1435, GAME_SPEC §13.7 Puzzles; the user's R-PUZ-SEQ): a mode of the puzzles' list,
// "in order", where a puzzle opens once the one before it is solved; "next" on the puzzle's card opens only once this one is
// solved, "previous" goes back, and the list names each puzzle solved, open or locked. Kept in chem-progress/1.
#include "lab/lab.hpp"
#include "lab/text_player.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <optional>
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
	REQUIRE_MESSAGE(ui->puzzles(pupil::puzzles_from_one(), why, data_file), why);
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
	float x = 0.0f, y = 0.0f, fx = 960.0f, fy = 540.0f;
	reach::rest_on_pill(ui, what, fx, fy); // (Stage 779) the experiments in the clock's menu: its pill first
	reach::rest_on_help(ui, what, fx, fy); // (Stage 1382) next and previous on the puzzle's card, folded to its tab: the tab first
	REQUIRE_MESSAGE(ui.locate(what, x, y), "not on the screen: " << what);
	for (int f = 1; f <= 30; ++f) {
		const float s = static_cast<float>(f) / 30.0f;
		ui.pointer(fx + (x - fx) * s, fy + (y - fy) * s, false);
		frames(ui, 1);
	}
	ui.pointer(x, y, true);
	frames(ui, 1);
	ui.pointer(x, y, false);
	frames(ui, 10);
}

// what the tree says of a name; (Stage 1382) one not on the screen, as a reader reaches it: the focus on it by name (on
// the puzzle's card folded to its tab, next and previous: the focus opens it)
std::optional<std::string> said(lab::Ui &ui, const std::string &name) {
	for (int by_keys = 0; by_keys < 2; ++by_keys) {
		for (const lab::a11y::Element &e : ui.elements()) {
			if (e.name == name) {
				return e.value;
			}
		}
		ui.focus(name);
		frames(ui, 1);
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

// the puzzles' list open, as a hand opens it
void list(lab::Ui &ui) {
	glide_press(ui, "menu:experiments");
	if (!there(ui, "menu:puzzles:order")) {
		glide_press(ui, "menu:puzzles");
	}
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
		std::string why;
		REQUIRE_MESSAGE(ui.lab().command(c.dump(), why), c.dump() << ": " << why);
		ui.frame(1.0 / 60.0);
	}
	frames(ui, 10);
}

// the order turned on from the puzzles' list, and the first puzzle opened from it
std::unique_ptr<lab::Ui> in_order() {
	std::unique_ptr<lab::Ui> ui = screen();
	list(*ui);
	CHECK(has(said(*ui, "menu:puzzles:order"), "off"));
	glide_press(*ui, "menu:puzzles:order");
	CHECK(has(said(*ui, "menu:puzzles:order"), "on"));
	glide_press(*ui, "experiment:pour_apart");
	REQUIRE(ui->experiment() == "pour_apart");
	return ui;
}

} // namespace

TEST_CASE("puzzle sequence: next is locked until this puzzle is solved, then opens the next; previous goes back (Stage 1435)") {
	std::unique_ptr<lab::Ui> ui = in_order();
	ui->take_spoken();
	CHECK(has(said(*ui, "puzzle:next"), "locked: solve this one first"));
	CHECK(has(said(*ui, "puzzle:previous"), "the first puzzle"));
	glide_press(*ui, "puzzle:next");
	CHECK(ui->experiment() == "pour_apart"); // a locked next opens nothing, and says why
	CHECK(has(ui->message(), "solve this one first"));

	solve_pour_apart(*ui);
	REQUIRE(ui->puzzle_list()[0].solved);
	const std::string second = title_of(*ui, "one_cup_short");
	CHECK(has(said(*ui, "puzzle:next"), "open: " + second));
	CHECK(has(ui->take_spoken(), "Solved. Next is open: " + second)); // said once, as it happens
	glide_press(*ui, "puzzle:next");
	CHECK(ui->experiment() == "one_cup_short");
	CHECK(has(ui->take_spoken(), second)); // the new puzzle's number and title, said
	CHECK(has(said(*ui, "puzzle:next"), "locked: solve this one first"));
	CHECK(has(said(*ui, "puzzle:previous"), "open: " + title_of(*ui, "pour_apart")));

	glide_press(*ui, "puzzle:previous");
	CHECK(ui->experiment() == "pour_apart"); // opened fresh, and still solved: its next open
	CHECK(ui->puzzle_list()[0].solved);
	CHECK(has(said(*ui, "puzzle:next"), "open: " + second));
}

TEST_CASE("puzzle sequence: the list names each puzzle solved, open or locked; a locked one says why and opens nothing; an unlocked one opens from anywhere (Stage 1435)") {
	std::unique_ptr<lab::Ui> ui = in_order();
	solve_pour_apart(*ui);
	glide_press(*ui, "puzzle:next");
	REQUIRE(ui->experiment() == "one_cup_short");
	list(*ui);
	CHECK(has(said(*ui, "experiment:pour_apart"), "solved"));
	CHECK(has(said(*ui, "experiment:one_cup_short"), "open"));
	CHECK(has(said(*ui, "experiment:two_in_one"), "locked: solve " + title_of(*ui, "one_cup_short") + " first"));
	glide_press(*ui, "experiment:two_in_one");
	CHECK(ui->experiment() == "one_cup_short");
	CHECK(has(ui->message(), "locked"));
	glide_press(*ui, "experiment:pour_apart"); // the first, solved: open at any time
	CHECK(ui->experiment() == "pour_apart");

	// the order off: every puzzle open, as before, and no next or previous
	list(*ui);
	glide_press(*ui, "menu:puzzles:order");
	CHECK(has(said(*ui, "menu:puzzles:order"), "off"));
	CHECK(has(said(*ui, "experiment:two_in_one"), "open"));
	glide_press(*ui, "experiment:two_in_one");
	CHECK(ui->experiment() == "two_in_one");
	CHECK_FALSE(there(*ui, "puzzle:next"));
	CHECK_FALSE(there(*ui, "puzzle:previous"));
}

TEST_CASE("puzzle sequence: progress keeps the order and where the player was let in; a screen given it opens the same puzzles (Stage 1435)") {
	std::unique_ptr<lab::Ui> ui = in_order();
	solve_pour_apart(*ui);
	const nlohmann::json kept = nlohmann::json::parse(ui->progress());
	CHECK(kept.value("in_order", false));

	std::unique_ptr<lab::Ui> again = screen();
	std::string why;
	REQUIRE_MESSAGE(again->set_progress(kept.dump(), why), why);
	list(*again);
	CHECK(has(said(*again, "menu:puzzles:order"), "on"));
	CHECK(has(said(*again, "experiment:one_cup_short"), "open"));
	CHECK(has(said(*again, "experiment:two_in_one"), "locked"));

	// (for Playtest: a start at puzzle N) "reached": every puzzle up to it open, the next still locked
	nlohmann::json from = kept;
	from["reached"] = "two_in_one";
	std::unique_ptr<lab::Ui> later = screen();
	REQUIRE_MESSAGE(later->set_progress(from.dump(), why), why);
	CHECK(nlohmann::json::parse(later->progress()).value("reached", "") == "two_in_one");
	list(*later);
	CHECK(has(said(*later, "experiment:two_in_one"), "open"));
	CHECK(has(said(*later, "experiment:no_room"), "locked"));
	CHECK(later->puzzle_list()[2].open);
	CHECK_FALSE(later->puzzle_list()[3].open);
}

TEST_CASE("puzzle sequence by text: next and previous by name, their state in words, the solve and the new puzzle said as news (Stage 1435)") {
	std::unique_ptr<lab::Ui> ui = screen();
	std::string why;
	REQUIRE(ui->set_progress(R"({"format": "chem-progress/1", "done": [], "in_order": true})", why));
	REQUIRE_MESSAGE(ui->choose("pour_apart", why), why);
	lab::TextPlayer player(std::move(ui), {}, "test");
	player.act("hover booknote:help"); // (Stage 1382) the card folded to its tab: open, as a hand opens it
	const std::string seen = player.look();
	CHECK(has(seen, "puzzle:next"));
	CHECK(has(seen, "locked: solve this one first"));
	CHECK(has(player.act("click puzzle:next"), "solve this one first"));
	CHECK(player.ui().experiment() == "pour_apart");
	solve_pour_apart(player.ui());
	const std::string second = title_of(player.ui(), "one_cup_short");
	CHECK(has(player.act("wait 1"), "Solved. Next is open: " + second));
	const std::string opened = player.act("click puzzle:next");
	CHECK(player.ui().experiment() == "one_cup_short");
	CHECK(has(opened, second));
}

TEST_CASE("puzzle sequence: on the shipped list 2a, Carry it safely, is the first, open; puzzle 1 is locked until 2a is solved (Stage 1615)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why); // (as shipped: 2a in it)
	REQUIRE(ui->set_progress(R"({"format": "chem-progress/1", "done": [], "in_order": true})", why));
	ui->frame(1.0 / 60.0);
	REQUIRE(ui->puzzle_list().front().id == "carry_safely");
	list(*ui);
	CHECK_FALSE(has(said(*ui, "experiment:carry_safely"), "locked"));
	CHECK(has(said(*ui, "experiment:pour_apart"), "locked: solve " + title_of(*ui, "carry_safely") + " first"));
	REQUIRE(ui->set_progress(R"({"format": "chem-progress/1", "done": ["carry_safely"], "in_order": true})", why));
	ui->frame(1.0 / 60.0);
	CHECK_FALSE(has(said(*ui, "experiment:pour_apart"), "locked"));
}
