// A solved puzzle shows its way on (Stage 1670, GAME_SPEC §13.7 "In sequence"; the user's play note 13: "After I complete a puzzle
// successfully, I want the 'next' button to appear on screen somewhere"). The button "puzzle:next_solved" stands in the room's
// top strip (outside the help card, folded to its tab), never before the goals hold, never over the bench; it fades in (SM1);
// pressed it opens the next puzzle in the catalogue's order (the last puzzle's reads "back to the puzzles" and opens the list).
// The hand is a person's: it glides 0.5 s to the button and presses.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

std::unique_ptr<lab::Ui> screen(bool shipped = false) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(shipped ? pupil::read("data/puzzles.json") : pupil::puzzles_from_one(), why, data_file), why);
	ui->frame(1.0 / 60.0);
	return ui;
}

// the hand taken off the clock's menu and over the bench, until the menu has folded: the next glide goes by the pill again
void away(lab::Ui &ui) {
	ui.pointer(960.0f, 700.0f, false);
	for (int f = 0; f < 60; ++f) {
		ui.frame(1.0 / 60.0);
	}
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

constexpr float NEXT_X = 860.0f, NEXT_Y = 66.0f; // the button's card, at the design's 1920 x 1080

// the share its words are drawn at, 0 where nothing of it is drawn (the words, or its card at its place)
float drawn_share(lab::Ui &ui, const std::string &words) {
	const lab::DrawList &d = ui.draw();
	float share = 0.0f;
	for (const lab::DrawCommand &c : d.commands) {
		const bool its_words = c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == words;
		const bool its_card = c.type == lab::DrawCommand::Rect && std::abs(c.x - NEXT_X) < 1.0f && std::abs(c.y - NEXT_Y) < 1.0f && std::abs(c.w - 220.0f) < 1.0f;
		if (its_words || its_card) {
			share = std::max(share, static_cast<float>(c.color & 0xffu));
		}
	}
	return share;
}

std::optional<lab::a11y::Element> element(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e;
		}
	}
	return std::nullopt;
}

// the hand glides 0.5 s from (fx, fy) to the name, presses one frame, lets go, rests 10 frames
void glide_from(lab::Ui &ui, const std::string &what, float fx, float fy) {
	float x = 0.0f, y = 0.0f;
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

// the same from the screen's middle, by the clock's pill or the help tab where the name is in a panel behind one
void glide_press(lab::Ui &ui, const std::string &what) {
	float fx = 960.0f, fy = 540.0f;
	reach::rest_on_pill(ui, what, fx, fy);
	reach::rest_on_help(ui, what, fx, fy);
	glide_from(ui, what, fx, fy);
}

// puzzle 1 solved by its walk-through's pours, frame by frame; the button's share (of 255) after each frame
std::vector<float> solve_pour_apart(lab::Ui &ui) {
	const auto pour = [](const char *from, const char *to, double ml) {
		nlohmann::json c{ { "do", "pour" }, { "from", from }, { "to", to } };
		c[ml > 0.0 ? "ml" : "all"] = ml > 0.0 ? nlohmann::json(ml) : nlohmann::json(true);
		return c;
	};
	const nlohmann::json wait{ { "do", "wait" }, { "seconds", 60 } };
	std::vector<float> shares;
	for (const nlohmann::json &c : { pour("acid", "cup_a", 0), wait, pour("layers", "cup_c", 28), pour("layers", "cup_b", 0), wait }) {
		std::string why;
		REQUIRE_MESSAGE(ui.lab().command(c.dump(), why), c.dump() << ": " << why);
		ui.frame(1.0 / 60.0);
		shares.push_back(drawn_share(ui, "next puzzle"));
	}
	for (int f = 0; f < 40; ++f) {
		ui.frame(1.0 / 60.0);
		shares.push_back(drawn_share(ui, "next puzzle"));
	}
	return shares;
}

// SM1 on the button: from nothing, rising by no more than a frame's part of its 0.25 s, to all of it
std::string rises_smoothly(const std::vector<float> &shares) {
	float last = 0.0f;
	for (size_t f = 0; f < shares.size(); ++f) {
		const float step = std::abs(shares[f] - last);
		if (step > 255.0f / 15.0f + 2.0f) {
			return "frame " + std::to_string(f) + " moved the button by " + std::to_string(step) + " of 255";
		}
		last = shares[f];
	}
	return last >= 254.0f ? std::string() : "it did not come to all of its share: " + std::to_string(last);
}

std::unique_ptr<lab::Ui> opened(bool in_order) {
	std::unique_ptr<lab::Ui> ui = screen();
	std::string why;
	REQUIRE(ui->set_progress(in_order ? R"({"format": "chem-progress/1", "done": [], "in_order": true})" : R"({"format": "chem-progress/1", "done": []})", why));
	REQUIRE_MESSAGE(ui->choose("pour_apart", why), why);
	frames(*ui, 30);
	return ui;
}

// NX1: where the button stands, against what else the tree says stands on the screen: it is over no goal chip, no booknote
// or help tab and no item of the bench, as the screen is laid out at its first view (a bench zoomed in may lie under it: a
// card over the room is how a floating card behaves); "" where it does. Compared with the elements as drawn, never with a
// constant of the layout.
bool overlaps(const lab::a11y::Element &a, const lab::a11y::Element &e) {
	return a.x < e.x + e.w && e.x < a.x + a.w && a.y < e.y + e.h && e.y < a.y + a.h;
}
std::string nx1(const lab::a11y::Element &b, const std::vector<lab::a11y::Element> &tree) {
	for (const lab::a11y::Element &e : tree) {
		const bool apart = e.name.rfind("goals:", 0) == 0 || e.name.rfind("booknote:", 0) == 0 || e.name.rfind("item:", 0) == 0 || e.name.rfind("label:", 0) == 0;
		if (apart && e.name != b.name && overlaps(b, e)) {
			return "the button is over " + e.name;
		}
	}
	return {};
}

// the HUD labels of one tree that the other no longer has: what the button, told after them, took out of it
std::vector<std::string> lost_labels(const std::vector<lab::a11y::Element> &before, const std::vector<lab::a11y::Element> &after) {
	std::vector<std::string> lost;
	for (const lab::a11y::Element &e : before) {
		if (e.name.rfind("label:", 0) == 0 && std::none_of(after.begin(), after.end(), [&](const lab::a11y::Element &o) { return o.name == e.name; })) {
			lost.push_back(e.name);
		}
	}
	return lost;
}

// how many of the tree's elements are goal chips
int chips_in(const std::vector<lab::a11y::Element> &tree) {
	return static_cast<int>(std::count_if(tree.begin(), tree.end(), [](const lab::a11y::Element &e) { return e.name.rfind("goals:", 0) == 0; }));
}

// the last puzzle's solution replayed on its own bench, a command and a frame at a time (native/tests/data/puzzle_solutions.json)
std::unique_ptr<lab::Ui> copper_round_solved() {
	std::unique_ptr<lab::Ui> ui = screen(true);
	std::string why;
	REQUIRE_MESSAGE(ui->choose("copper_round", why), why);
	ui->frame(1.0 / 60.0);
	const nlohmann::json solutions = nlohmann::json::parse(pupil::read("native/tests/data/puzzle_solutions.json"));
	for (const nlohmann::json &step : solutions.at("solutions").at("copper_round")) {
		REQUIRE_MESSAGE(ui->lab().command(step.dump(), why), step.dump() << ": " << why);
		ui->frame(1.0 / 60.0);
	}
	frames(*ui, 40);
	return ui;
}

// a bench with goals on the strip (the last puzzle; one handed in to a slot: "copper_from_blue", Stage 1802), solved by progress: the strip's place shows
std::unique_ptr<lab::Ui> slotted(const std::string &id = "copper_round") {
	std::unique_ptr<lab::Ui> ui = screen(true);
	std::string why;
	REQUIRE(ui->set_progress(R"({"format": "chem-progress/1", "done": [")" + id + "\"]}", why));
	REQUIRE_MESSAGE(ui->choose(id, why), why);
	frames(*ui, 60);
	return ui;
}

void sequence_case(bool in_order) {
	std::unique_ptr<lab::Ui> ui = opened(in_order);
	REQUIRE(ui->experiment() == "pour_apart");
	CHECK_FALSE(there(*ui, "puzzle:next_solved")); // the goals do not hold yet: nothing of it, in the tree or the picture
	CHECK(drawn_share(*ui, "next puzzle") == 0.0f);
	const std::vector<float> shares = solve_pour_apart(*ui);
	REQUIRE(ui->puzzle_list()[0].solved);
	const auto first = std::find_if(shares.begin(), shares.end(), [](float s) { return s > 0.0f; });
	REQUIRE(first != shares.end());
	CHECK(*first < 255.0f / 15.0f + 2.0f); // it begins from nothing
	CHECK_MESSAGE(rises_smoothly(shares).empty(), rises_smoothly(shares));
	REQUIRE(there(*ui, "puzzle:next_solved"));
	const std::string second = [&] {
		for (const lab::PuzzleView &p : ui->puzzle_list()) {
			if (p.id == "one_cup_short") {
				return p.title;
			}
		}
		return std::string();
	}();
	const std::optional<lab::a11y::Element> b = element(*ui, "puzzle:next_solved");
	REQUIRE(b);
	CHECK(b->label == "next puzzle");
	CHECK(b->value == "opens " + second);
	CHECK(b->role == lab::a11y::Role::Button);
	CHECK(ui->take_spoken().find("Solved. Next is open: " + second) != std::string::npos); // said in both modes: the button shows in both
	glide_press(*ui, "puzzle:next_solved");
	CHECK(ui->experiment() == "one_cup_short");
	CHECK(ui->take_spoken().find(second) != std::string::npos); // its number and title, said (the order's switch only locks)
	CHECK_FALSE(there(*ui, "puzzle:next_solved")); // the new puzzle is not solved: no stale button
	CHECK(drawn_share(*ui, "next puzzle") == 0.0f);
}

} // namespace

TEST_CASE("puzzle next: with the order off, a solved puzzle fades in a next button; pressed at a person's pace it opens the next puzzle (Stage 1670)") {
	sequence_case(false);
}

TEST_CASE("puzzle next: with the order on, the same button, and the next puzzle is open because this one is solved (Stage 1670)") {
	sequence_case(true);
}

TEST_CASE("puzzle next: an unsolved puzzle never shows it, a solved one reopened shows it again from nothing, and a kept hand reaches it by the keys (Stage 1670)") {
	std::unique_ptr<lab::Ui> ui = screen();
	std::string why;
	REQUIRE(ui->set_progress(R"({"format": "chem-progress/1", "done": ["pour_apart"]})", why)); // a later one solved before this
	REQUIRE_MESSAGE(ui->choose("one_cup_short", why), why);
	frames(*ui, 90);
	CHECK_FALSE(there(*ui, "puzzle:next_solved")); // this one's goals do not hold, though an earlier one is solved
	CHECK(drawn_share(*ui, "next puzzle") == 0.0f);
	REQUIRE_MESSAGE(ui->choose("pour_apart", why), why);
	std::vector<float> shares;
	for (int f = 0; f < 40; ++f) {
		ui->frame(1.0 / 60.0);
		shares.push_back(drawn_share(*ui, "next puzzle"));
	}
	CHECK(shares.front() < 255.0f / 15.0f + 2.0f); // a bench opened solved: it too begins from nothing
	CHECK_MESSAGE(rises_smoothly(shares).empty(), rises_smoothly(shares));
	REQUIRE(there(*ui, "puzzle:next_solved"));
	// the keys: the focus on it, Enter
	ui->focus("puzzle:next_solved");
	frames(*ui, 2);
	ui->key(lab::Ui::KeyEnter);
	frames(*ui, 10);
	CHECK(ui->experiment() == "one_cup_short");
}

TEST_CASE("puzzle next: the last puzzle, solved by its replayed solution, says so, reads \"back to the puzzles\" and opens the puzzles' list (Stage 1670)") {
	std::unique_ptr<lab::Ui> ui = copper_round_solved();
	REQUIRE(ui->puzzle_list().back().solved);
	CHECK(ui->take_spoken().find("Solved: the last puzzle. Back to the puzzles opens the list") != std::string::npos);
	REQUIRE(there(*ui, "puzzle:next_solved"));
	const std::optional<lab::a11y::Element> b = element(*ui, "puzzle:next_solved");
	REQUIRE(b);
	CHECK(b->label == "back to the puzzles");
	CHECK(b->value.find("last puzzle") != std::string::npos);
	CHECK(drawn_share(*ui, "back to the puzzles") == 255.0f);
	CHECK_FALSE(there(*ui, "menu:puzzles:order"));
	glide_press(*ui, "puzzle:next_solved");
	CHECK(there(*ui, "menu:puzzles:order")); // the puzzles' page of the menu
	CHECK(ui->experiment() == "copper_round"); // nothing opened
	CHECK_FALSE(there(*ui, "puzzle:next_solved")); // the menu covers the strip
	CHECK(drawn_share(*ui, "back to the puzzles") == 0.0f);
}

TEST_CASE("puzzle next: a menu or the notebook covers it; the open help card does not (Stage 1670)") {
	std::unique_ptr<lab::Ui> ui = opened(false);
	solve_pour_apart(*ui);
	REQUIRE(there(*ui, "puzzle:next_solved"));
	glide_press(*ui, "menu:experiments");
	CHECK_FALSE(there(*ui, "puzzle:next_solved"));
	CHECK(drawn_share(*ui, "next puzzle") == 0.0f);
	ui->key(lab::Ui::KeyEscape); // shut again
	frames(*ui, 10);
	away(*ui);
	REQUIRE(there(*ui, "puzzle:next_solved"));
	glide_press(*ui, "notebook");
	CHECK_FALSE(there(*ui, "puzzle:next_solved"));
	CHECK(drawn_share(*ui, "next puzzle") == 0.0f);
	away(*ui);
	glide_press(*ui, "notebook");
	away(*ui);
	REQUIRE(there(*ui, "puzzle:next_solved"));
	// the help card opened by a hand on its tab is no cover: the button stands over it, unfaded (Stage 1941: the card moved down under it)
	float fx = 960.0f, fy = 540.0f;
	REQUIRE(reach::rest_on_help(*ui, "puzzle:next", fx, fy));
	frames(*ui, 40);
	CHECK(there(*ui, "hint")); // the card is open
	CHECK(there(*ui, "puzzle:next_solved"));
	CHECK(drawn_share(*ui, "next puzzle") == 255.0f);
}

TEST_CASE("puzzle next: NX1, on a bench with a goal chip, the button stands clear of it, with Supplies shut and open (Stage 1670)") {
	for (const bool supplies : { false, true }) {
		std::unique_ptr<lab::Ui> ui = slotted();
		if (supplies) {
			float fx = 960.0f, fy = 540.0f;
			REQUIRE(reach::rest_on_note(*ui, "booknote:supplies", "", fx, fy));
			frames(*ui, 40); // the strip eased right of the cabinet
		}
		const std::vector<lab::a11y::Element> tree = ui->elements();
		const std::optional<lab::a11y::Element> b = element(*ui, "puzzle:next_solved");
		REQUIRE(b);
		REQUIRE(chips_in(tree) == 3); // the chips are there to be cleared
		CHECK_MESSAGE(nx1(*b, tree).empty(), nx1(*b, tree));
		for (const lab::a11y::Element &e : tree) {
			if (e.name.rfind("goals:", 0) == 0) {
				CHECK(b->x >= e.x + e.w); // right of the strip's real extent
				if (supplies) {
					CHECK(e.x > 500.0f); // the strip stood right of the cabinet: where the home would have been under it
				}
			}
		}
		CHECK(drawn_share(*ui, "back to the puzzles") == 255.0f);
	}
}

TEST_CASE("puzzle next: NX1 on a bench without a chip, in each order, and with one both are in the tree (Stage 1670)") {
	for (const bool in_order : { false, true }) {
		std::unique_ptr<lab::Ui> ui = opened(in_order);
		solve_pour_apart(*ui);
		const std::optional<lab::a11y::Element> b = element(*ui, "puzzle:next_solved");
		REQUIRE(b);
		CHECK_MESSAGE(nx1(*b, ui->elements()).empty(), nx1(*b, ui->elements()));
		CHECK(b->x == doctest::Approx(NEXT_X));
		CHECK(b->y == doctest::Approx(NEXT_Y));
	}
	std::unique_ptr<lab::Ui> ui = slotted();
	int chip = -1, button = -1, k = 0;
	for (const lab::a11y::Element &e : ui->elements()) {
		chip = e.name.rfind("goals:", 0) == 0 ? k : chip;
		button = e.name == "puzzle:next_solved" ? k : button;
		++k;
	}
	REQUIRE(chip >= 0);
	REQUIRE(button >= 0);
	CHECK(button < chip); // the tree is in reading order: the button's row (y 66) comes before the chips' (y 76)
}

TEST_CASE("puzzle next: NX1 fires on a button over a goal chip, a booknote or an item of the bench (Stage 1670)") {
	std::unique_ptr<lab::Ui> ui = slotted();
	const std::vector<lab::a11y::Element> tree = ui->elements();
	const std::optional<lab::a11y::Element> found = element(*ui, "puzzle:next_solved");
	REQUIRE(found);
	const lab::a11y::Element b = *found;
	REQUIRE(nx1(b, tree).empty());
	int entered = 0;
	for (const char *family : { "goals:", "booknote:", "item:" }) {
		for (const lab::a11y::Element &e : tree) {
			if (e.name.rfind(family, 0) == 0 && e.w > 0.0f && e.h > 0.0f) {
				lab::a11y::Element on = b; // a corrupted layout: the button laid on it
				on.x = e.x + 1.0f;
				on.y = e.y + 1.0f;
				CHECK_MESSAGE(!nx1(on, tree).empty(), "NX1 did not fire on " << e.name);
				++entered;
				break;
			}
		}
	}
	CHECK(entered == 3); // each family's branch was entered
	// a HUD label laid under the button (no shipped bench has one there): the label family's branch
	lab::a11y::Element label;
	label.name = "label:synthetic";
	label.x = b.x + 4.0f;
	label.y = b.y + 4.0f;
	label.w = 40.0f;
	label.h = 20.0f;
	std::vector<lab::a11y::Element> with_label = tree;
	with_label.push_back(label);
	CHECK_MESSAGE(!nx1(b, with_label).empty(), "NX1 did not fire on a label");
	// and the labels lost to it: a label told before the button stood and not after is reported
	CHECK(lost_labels(with_label, tree) == std::vector<std::string>{ "label:synthetic" });
	CHECK(lost_labels(tree, tree).empty());
}

TEST_CASE("puzzle next: the card pinned open does not hide the button; the hand reaching Storage's booknote or a chip pinning it does not drop it (Stage 1670)") {
	// the card pinned by a press on its tab, the hand taken away
	std::unique_ptr<lab::Ui> ui = opened(false);
	solve_pour_apart(*ui);
	glide_press(*ui, "booknote:help");
	away(*ui);
	CHECK(there(*ui, "hint")); // still open: pinned
	REQUIRE(there(*ui, "puzzle:next_solved"));
	CHECK(drawn_share(*ui, "next puzzle") == 255.0f);
	glide_press(*ui, "puzzle:next_solved"); // and it opens the next puzzle from there
	CHECK(ui->experiment() == "one_cup_short");

	// the hand to Storage's booknote at a person's pace: no frame moves the button by more than its ease's step
	std::unique_ptr<lab::Ui> solved = slotted();
	float x = 0.0f, y = 0.0f;
	REQUIRE(solved->locate("booknote:storage", x, y));
	std::vector<float> shares{ drawn_share(*solved, "back to the puzzles") };
	for (int f = 1; f <= 30; ++f) {
		const float s = static_cast<float>(f) / 30.0f;
		solved->pointer(960.0f + (x - 960.0f) * s, 540.0f + (y - 540.0f) * s, false);
		solved->frame(1.0 / 60.0);
		shares.push_back(drawn_share(*solved, "back to the puzzles"));
	}
	for (int f = 0; f < 40; ++f) { // rested on: the drawer opens
		solved->frame(1.0 / 60.0);
		shares.push_back(drawn_share(*solved, "back to the puzzles"));
	}
	bool storage = false;
	for (const lab::a11y::Element &e : solved->elements()) {
		storage = storage || e.group == "storage";
	}
	CHECK(storage); // Storage is open
	float last = shares.front();
	for (const float share : shares) {
		CHECK(std::abs(share - last) <= 255.0f / 15.0f + 2.0f);
		last = share;
	}
	CHECK(last == 255.0f); // Storage lies nowhere near the button: it stands
	// a goal's chip pressed pins Storage; the solved puzzle still shows its way on
	std::unique_ptr<lab::Ui> pinned = slotted("copper_from_blue");
	std::string chip;
	for (const lab::a11y::Element &e : pinned->elements()) {
		chip = e.name.rfind("goals:", 0) == 0 ? e.name : chip;
	}
	REQUIRE(!chip.empty());
	glide_press(*pinned, chip);
	away(*pinned);
	bool open = false;
	for (const lab::a11y::Element &e : pinned->elements()) {
		open = open || e.group == "storage";
	}
	CHECK(open);
	CHECK(there(*pinned, "puzzle:next_solved"));
	CHECK(drawn_share(*pinned, "next puzzle") == 255.0f);
}

// the button's share after each frame, from the hand's move to the end
std::vector<float> fade_series(lab::Ui &ui, int n) {
	std::vector<float> out;
	for (int f = 0; f < n; ++f) {
		ui.frame(1.0 / 60.0);
		out.push_back(drawn_share(ui, "next puzzle"));
	}
	return out;
}

std::string falls_smoothly(const std::vector<float> &shares, float from) {
	float last = from;
	for (size_t f = 0; f < shares.size(); ++f) {
		if (std::abs(shares[f] - last) > 255.0f / 9.0f + 2.0f) {
			return "frame " + std::to_string(f) + " moved the button by " + std::to_string(std::abs(shares[f] - last));
		}
		last = shares[f];
	}
	return {};
}

TEST_CASE("puzzle next: the goal editor opened over it (Storage's slot 4) fades it by the ease's step, takes it out of the tree and gives it no press (Stage 1670)") {
	std::unique_ptr<lab::Ui> ui = opened(false);
	solve_pour_apart(*ui);
	REQUIRE(there(*ui, "puzzle:next_solved"));
	float fx = 960.0f, fy = 540.0f;
	REQUIRE(reach::rest_on_note(*ui, "booknote:storage", "goal:4", fx, fy));
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("goal:4", x, y));
	for (int f = 1; f <= 30; ++f) { // the hand to slot 4's "+ goal" and a press: the editor opens over the strip
		const float t = static_cast<float>(f) / 30.0f;
		ui->pointer(fx + (x - fx) * t, fy + (y - fy) * t, false);
		frames(*ui, 1);
	}
	ui->pointer(x, y, true);
	std::vector<float> shares = fade_series(*ui, 1); // (the press frame counts: the fade begins in it)
	ui->pointer(x, y, false);
	for (const float s : fade_series(*ui, 30)) {
		shares.push_back(s);
	}
	bool editor = false;
	for (const lab::a11y::Element &e : ui->elements()) {
		editor = editor || e.group == "editor";
	}
	REQUIRE(editor); // the cover is real: the editor is up
	CHECK_FALSE(there(*ui, "puzzle:next_solved"));
	CHECK(shares.back() == 0.0f);
	CHECK_MESSAGE(falls_smoothly(shares, 255.0f).empty(), falls_smoothly(shares, 255.0f));
	// a press where the button stood is the editor's, not the puzzle's
	ui->pointer(970.0f, 83.0f, true);
	frames(*ui, 1);
	ui->pointer(970.0f, 83.0f, false);
	frames(*ui, 10);
	CHECK(ui->experiment() == "pour_apart");
}

TEST_CASE("puzzle next: pushed right by the goal list (Supplies pinned open), it stands right of the rows and clear of the notices panel's left edge, whichever puzzle is open (Stage 1670; Stage 1722: the list is one column of rows, so no puzzle brings the button under the panel, though next_under keeps its notices branch for an opened circuit)") {
	std::unique_ptr<lab::Ui> ui = screen(true);
	std::string why;
	nlohmann::json progress{ { "format", "chem-progress/1" }, { "done", nlohmann::json::array() } };
	std::vector<std::string> ids;
	for (const lab::PuzzleView &p : ui->puzzle_list()) {
		ids.push_back(p.id);
		progress["done"].push_back(p.id);
	}
	REQUIRE(ids.size() >= 60);
	REQUIRE(ui->set_progress(progress.dump(), why));
	REQUIRE_MESSAGE(ui->choose(ids.front(), why), why);
	frames(*ui, 40);
	glide_press(*ui, "booknote:supplies"); // pinned open: the strip stands from x 584, as far right as it goes with the circuit and the debug panel closed
	away(*ui);
	float most = 0.0f;
	for (const std::string &id : ids) {
		REQUIRE_MESSAGE(ui->choose(id, why), id << ": " << why);
		frames(*ui, 45);
		const std::optional<lab::a11y::Element> b = element(*ui, "puzzle:next_solved");
		REQUIRE_MESSAGE(b, id << ": no button");
		const int rows = chips_in(ui->elements());
		CHECK_MESSAGE(rows <= 24, id << ": " << rows << " rows: a second column would push the button right");
		CHECK_MESSAGE(b->x > 584.0f + 312.0f, id << ": the button is not right of the list's one column of rows");
		most = std::max(most, b->x + b->w);
		CHECK_MESSAGE(nx1(*b, ui->elements()).empty(), id << ": " << nx1(*b, ui->elements()));
	}
	CHECK_MESSAGE(most < 1340.0f, "the button reaches " << most << ": the notices panel (opening from x 1340) could lie over it");
	glide_press(*ui, "notices");
	frames(*ui, 30);
	CHECK(there(*ui, "puzzle:next_solved")); // (and with the panel open the last puzzle's button stands)
}

// (Stage 1722, review round 3) no shipped puzzle has the goals for a second column, so the notices branch of `next_under` is reached by
// a bench made here: make_solids with its five goals copied to thirty (two columns of rows), Supplies pinned: the button stands right
// of both, under the notices panel's left edge, which fades it and takes its press, as before the list
TEST_CASE("puzzle next: a goal list of two columns (Supplies pinned open) puts the button under the notices panel, which fades it and takes its press, the puzzle staying open (Stage 1670; Stage 1722)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	const auto long_list = [](const std::string &path) -> std::optional<std::string> {
		std::optional<std::string> text = data_file(path);
		if (text && path == "puzzles/make_solids.json") {
			nlohmann::json j = nlohmann::json::parse(*text);
			const nlohmann::json five = j["goals"];
			for (int k = 0; j["goals"].size() < 30; ++k) {
				nlohmann::json g = five[static_cast<size_t>(k) % five.size()];
				g["id"] = g["id"].get<std::string>() + "_" + std::to_string(k);
				g.erase("slot"); // (a slot is one goal's)
				j["goals"].push_back(g);
			}
			return j.dump();
		}
		return text;
	};
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, long_list), why);
	frames(*ui, 1);
	REQUIRE(ui->set_progress(R"({"format": "chem-progress/1", "done": ["make_solids"]})", why));
	REQUIRE_MESSAGE(ui->choose("make_solids", why), why);
	frames(*ui, 40);
	glide_press(*ui, "booknote:supplies"); // pinned open: the list stands from x 584, its second column right of the first
	away(*ui);
	const std::optional<lab::a11y::Element> b = element(*ui, "puzzle:next_solved");
	REQUIRE(b);
	CHECK(b->x > 584.0f + 2.0f * 312.0f); // right of both columns
	REQUIRE(chips_in(ui->elements()) == 30); // (every goal of the made bench is a row)
	CHECK_MESSAGE(nx1(*b, ui->elements()).empty(), nx1(*b, ui->elements()));
	glide_press(*ui, "notices");
	const std::vector<float> shares = fade_series(*ui, 30);
	CHECK_MESSAGE(b->x + b->w > 1340.0f, "the button is not under the notices panel's edge: it ends at " << b->x + b->w);
	CHECK_FALSE(there(*ui, "puzzle:next_solved"));
	CHECK(shares.back() == 0.0f);
	const float bx = b->x + b->w / 2.0f, by = b->y + b->h / 2.0f; // a press where the button stood (under the panel) is the panel's
	ui->pointer(bx, by, true);
	frames(*ui, 1);
	ui->pointer(bx, by, false);
	frames(*ui, 10);
	CHECK(ui->experiment() == "make_solids");
}

TEST_CASE("puzzle next: NX1 over every shipped puzzle, each opened with all of them solved (Stage 1670)") {
	std::unique_ptr<lab::Ui> ui = screen(true);
	nlohmann::json progress{ { "format", "chem-progress/1" }, { "done", nlohmann::json::array() } };
	std::vector<std::string> ids;
	for (const lab::PuzzleView &p : ui->puzzle_list()) {
		ids.push_back(p.id);
		progress["done"].push_back(p.id);
	}
	REQUIRE(ids.size() >= 60);
	std::string why;
	REQUIRE(ui->set_progress(progress.dump(), why));
	int labelled = 0; // the puzzles with a label told before the button: what the comparison compared
	for (const std::string &id : ids) {
		REQUIRE_MESSAGE(ui->choose(id, why), id << ": " << why);
		// the labels told while the button is not yet (its share starts from nothing in the first frame after the puzzle opens,
		// and it is told from half): what the button, told after them, may not take out
		frames(*ui, 1);
		std::vector<lab::a11y::Element> before; // the tree's labels over the frames the button was not told
		int kept = 0;
		for (int f = 0; f < 12 && !there(*ui, "puzzle:next_solved"); ++f) {
			for (const lab::a11y::Element &e : ui->elements()) {
				if (e.name.rfind("label:", 0) == 0 && std::none_of(before.begin(), before.end(), [&](const lab::a11y::Element &o) { return o.name == e.name; })) {
					before.push_back(e);
				}
			}
			++kept;
			frames(*ui, 1);
		}
		REQUIRE_MESSAGE(kept > 0, id << ": the button was told at once, nothing to compare with");
		labelled += before.empty() ? 0 : 1;
		frames(*ui, 45);
		const std::vector<std::string> lost = lost_labels(before, ui->elements());
		CHECK_MESSAGE(lost.empty(), id << ": a label the button took out: " << (lost.empty() ? std::string() : lost.front()));
		const std::optional<lab::a11y::Element> b = element(*ui, "puzzle:next_solved");
		REQUIRE_MESSAGE(b, id << ": no button");
		CHECK_MESSAGE(nx1(*b, ui->elements()).empty(), id << ": " << nx1(*b, ui->elements()));
	}
	CHECK_MESSAGE(labelled > 0, "no shipped puzzle showed a label before its button: the comparison compared nothing (" << labelled << " of " << ids.size() << ")");
}

TEST_CASE("puzzle next: a bench item panned under the button is told covered, not offered, and a press there is the button's (Stage 1670)") {
	std::unique_ptr<lab::Ui> ui = slotted();
	std::string name;
	float cx = 0.0f, cy = 0.0f;
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name.rfind("item:", 0) == 0 && e.w > 0.0f && (name.empty() || e.y < cy)) {
			name = e.name;
			cx = e.x + e.w / 2.0f;
			cy = e.y + e.h / 2.0f;
		}
	}
	REQUIRE(!name.empty());
	// zoomed about the point that carries the item's middle to the button's (a zoom about p moves c to p + f (c - p)): 4 times, in two wheel steps
	const float f = 4.0f, px = (f * cx - 970.0f) / (f - 1.0f), py = (f * cy - 83.0f) / (f - 1.0f);
	ui->zoom(px, py, 2.0f);
	frames(*ui, 40);
	ui->zoom(px, py, 2.0f);
	frames(*ui, 60);
	float x = 0.0f, y = 0.0f;
	for (int round = 0; round < 3; ++round) { // the zoom's rest by the pan, as far as the room lets it go
		if (!ui->locate(name, x, y)) {
			break; // (under the button already: told covered)
		}
		ui->pan(970.0f - x, 83.0f - y);
		frames(*ui, 60);
	}
	REQUIRE(there(*ui, "puzzle:next_solved"));
	const bool placed = std::abs(x - 970.0f) < 130.0f && std::abs(y - 83.0f) < 60.0f; // (where it was last seen: the pan had brought it under the button)
	CHECK_MESSAGE(placed, name << " was last at " << x << ", " << y << ": the view did not carry it under the button");
	CHECK_FALSE(ui->covered(name).empty()); // told covered, as under the help card
	CHECK(element(*ui, name) == std::nullopt); // and not offered by the keys
	ui->pointer(970.0f, 83.0f, true);
	frames(*ui, 1);
	ui->pointer(970.0f, 83.0f, false);
	frames(*ui, 10);
	CHECK(there(*ui, "menu:puzzles:order")); // the press on the button wins: the last puzzle's list
}

TEST_CASE("puzzle next: on a zoomed view a vessel carried over its place is dropped where the pointer is, not at the raw screen point (Stage 1670)") {
	std::unique_ptr<lab::Ui> ui = opened(false);
	solve_pour_apart(*ui);
	ui->zoom(300.0f, 200.0f, 1.2f); // (Stage 1727: puzzle 1 opens at 3.3x, so a lesser factor; Stage 1669: about a point high on the screen, so the button's place maps into the grid) zoomed: the room's layout is not the screen's; the button's place maps to the bench, above its floor
	frames(*ui, 60);
	REQUIRE(there(*ui, "puzzle:next_solved"));
	std::string held;
	for (const lab::a11y::Element &e : ui->elements()) {
		float x = 0.0f, y = 0.0f;
		if (held.empty() && e.name.rfind("item:", 0) == 0 && e.w > 0.0f && ui->locate(e.name, x, y) && y > 300.0f) {
			held = e.name;
		}
	}
	REQUIRE(!held.empty());
	glide_press(*ui, held); // taken up
	float x = 970.0f, y = 83.0f;
	for (int f = 1; f <= 30; ++f) { // carried to the button's place
		float hx = 0.0f, hy = 0.0f;
		ui->locate(held, hx, hy);
		const float t = static_cast<float>(f) / 30.0f;
		ui->pointer(hx + (x - hx) * t, hy + (y - hy) * t, false);
		frames(*ui, 1);
	}
	ui->pointer(x, y, true);
	frames(*ui, 1);
	ui->pointer(x, y, false);
	frames(*ui, 36);
	CHECK(ui->experiment() == "pour_apart"); // the press was not the button's
	// it came to rest under the pointer, that is under the button (so it is not offered by the keys); its name card stands
	// beside it, at the pointer (at the raw point the room's layout carried it back to x 499, y 904)
	const std::optional<lab::a11y::Element> card = element(*ui, "card:" + held.substr(5));
	REQUIRE(card);
	const bool at_pointer = std::abs(card->x - x) < 300.0f && card->y < 300.0f;
	CHECK_MESSAGE(at_pointer, held << "'s card is at " << card->x << ", " << card->y << ", the pointer at " << x << ", " << y);
}

// the catalogue's first puzzle on another bench (a syringe's, Boyle's), solved by progress or not: the same room, with the button or without
static std::unique_ptr<lab::Ui> on_bench(const std::string &bench, bool solved) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	nlohmann::json catalogue = nlohmann::json::parse(pupil::puzzles_from_one());
	for (nlohmann::json &e : catalogue.at("experiments")) {
		if (e.at("id") == "pour_apart") {
			e["bench"] = bench;
			e["tutorial"] = nullptr;
		}
	}
	REQUIRE_MESSAGE(ui->puzzles(catalogue.dump(), why, data_file), why);
	REQUIRE(ui->set_progress(solved ? R"({"format": "chem-progress/1", "done": ["pour_apart"]})" : R"({"format": "chem-progress/1", "done": []})", why));
	REQUIRE_MESSAGE(ui->choose("pour_apart", why), why);
	frames(*ui, 60);
	return ui;
}

// the syringe's plunger's target (mL) as the lab holds it
static double plunger_target(lab::Ui &ui) {
	const lab::LabView view = ui.lab().view();
	for (const lab::ItemView &v : view.items) {
		if (v.id == "s") {
			return v.plunger_target_ml;
		}
	}
	return -1.0;
}

// a press-and-hold drag of a syringe's plunger (set part way in, 60 mL) outward across the button's place, on a zoomed view:
// read WHILE it is still held over the place (the lab's target), it is where the same drag takes it with no button (the
// puzzle unsolved), not at the clamp the raw screen point gives (the room's layout under the pointer is not the screen's)
static double plunged_across(bool solved, double &start_ml) {
	std::unique_ptr<lab::Ui> ui = on_bench("benches/boyle.json", solved);
	std::string why;
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "plunger", "item": "s", "ml": 60})", why), why);
	frames(*ui, 120);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("plunger:s", x, y));
	ui->zoom(x, y, 2.0f); // zoomed about the handle: it stays in view
	frames(*ui, 60);
	REQUIRE(ui->locate("plunger:s", x, y));
	ui->pan(400.0f - x, 140.0f - y); // the handle carried to just under the button's row, clear of it (the press is the plunger's)
	frames(*ui, 60);
	REQUIRE(ui->locate("plunger:s", x, y));
	CHECK(there(*ui, "puzzle:next_solved") == solved);
	start_ml = plunger_target(*ui);
	ui->pointer(x, y, false);
	frames(*ui, 1);
	ui->pointer(x, y, true);
	frames(*ui, 1);
	for (int f = 1; f <= 30; ++f) { // held down, across to the button's place
		const float t = static_cast<float>(f) / 30.0f;
		ui->pointer(x + (970.0f - x) * t, y + (83.0f - y) * t, true);
		frames(*ui, 1);
	}
	frames(*ui, 5);
	const double held_ml = plunger_target(*ui); // still held, over the button's place
	ui->pointer(970.0f, 83.0f, false);
	frames(*ui, 10);
	CHECK(ui->experiment() == "pour_apart");
	return held_ml;
}

TEST_CASE("puzzle next: a plunger held down and dragged outward across its place on a zoomed view follows the pointer as it does with no button (Stage 1670)") {
	double start_a = 0.0, start_b = 0.0;
	const double with_button = plunged_across(true, start_a);
	const double without = plunged_across(false, start_b);
	CHECK(start_a == doctest::Approx(60.0));
	CHECK(start_b == doctest::Approx(60.0));
	CHECK_MESSAGE(without > 60.5, "the drag moved the plunger at all: " << without); // it moved outward
	CHECK_MESSAGE(without < 99.0, "and not to the end of its scale (a clamp tells nothing): " << without);
	CHECK(with_button == doctest::Approx(without));
}

// the same with a marquee drawn from an empty place of the bench across the button's place: what it takes is what it takes with no
// button. The view is zoomed 1.5 times about x 340, so that the pointer's own point at the button (x 970) is the room's x 760,
// between the second vessel and the third, and the raw screen point the fault takes for the room's (x 970) lies past the third:
// the fault takes one vessel more, which the marquee must leave out
TEST_CASE("puzzle next: a marquee held down and dragged across its place on a zoomed view takes the vessels the pointer encloses and leaves the next out, as with no button (Stage 1670)") {
	std::vector<std::string> taken[2];
	std::vector<std::string> expected, left_out;
	std::string geometry;
	for (int k = 0; k < 2; ++k) {
		std::unique_ptr<lab::Ui> ui = on_bench("puzzles/pour_apart.json", k == 0);
		struct Box {
			std::string id;
			float x, y, w, h;
		};
		const auto boxes = [&]() {
			std::vector<Box> out;
			for (const lab::a11y::Element &e : ui->elements()) {
				if (e.name.rfind("item:", 0) == 0 && e.w > 0.0f) {
					out.push_back(Box{ e.name.substr(5), e.x, e.y, e.w, e.h });
				}
			}
			std::sort(out.begin(), out.end(), [](const Box &l, const Box &r) { return l.x < r.x; });
			return out;
		};
		const std::vector<Box> flat = boxes(); // as the room is laid out (the view's first, unzoomed)
		REQUIRE(flat.size() >= 5); // acid, layers and the three cups
		float my = 0.0f, top = 1.0e9f;
		for (const Box &o : flat) {
			my += o.y + o.h / 2.0f;
			top = std::min(top, o.y);
		}
		my /= static_cast<float>(flat.size());
		// the point the pointer means at the button, read in the room, is to fall between the second vessel and the third,
		// and above them all: the view is zoomed, then moved so
		const float gap = (flat[1].x + flat[1].w + flat[2].x) / 2.0f, above = top - 20.0f;
		ui->zoom(340.0f, my, 1.5f);
		frames(*ui, 60);
		const auto map_of = [&](float &ax, float &bx, float &ay, float &by) { // screen = a * room + b, from the first and the last vessel
			std::vector<Box> now = boxes();
			const auto find = [&](const std::string &id) { return std::find_if(now.begin(), now.end(), [&](const Box &o) { return o.id == id; }); };
			const auto f0 = std::find_if(flat.begin(), flat.end(), [&](const Box &o) { return find(o.id) != now.end(); });
			const auto f1 = std::find_if(flat.rbegin(), flat.rend(), [&](const Box &o) { return find(o.id) != now.end(); });
			REQUIRE(f0 != flat.end());
			REQUIRE(f1 != flat.rend());
			REQUIRE(f0->id != f1->id);
			const Box &n0 = *find(f0->id), &n1 = *find(f1->id);
			ax = (n1.x - n0.x) / (f1->x - f0->x);
			bx = n0.x - ax * f0->x;
			ay = ax;
			by = n0.y - ay * f0->y;
		};
		float ax = 1.0f, bx = 0.0f, ay = 1.0f, by = 0.0f;
		map_of(ax, bx, ay, by);
		ui->pan((970.0f - ax * gap) - bx, (83.0f - ay * above) - by);
		frames(*ui, 60);
		map_of(ax, bx, ay, by);
		const float fault_x = ax * 970.0f + bx; // the raw point 970, read as the room's, shown on the screen
		const std::vector<Box> now = boxes();
		float lowest = 0.0f, leftmost = 1.0e9f;
		for (const Box &o : now) {
			lowest = std::max(lowest, o.y + o.h);
			leftmost = std::min(leftmost, o.x);
		}
		// (Stage 1790) the start is a truly empty place: 12 px under the lowest vessel or label (its foot labels stand there), else 12 px left of the leftmost
		float low_all = lowest, left_all = leftmost;
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name.rfind("label:", 0) == 0 && e.w > 0.0f) {
				low_all = std::max(low_all, e.y + e.h);
				left_all = std::min(left_all, e.x);
			}
		}
		float sx = std::max(30.0f, leftmost - 30.0f), sy = std::min(1040.0f, lowest + 30.0f);
		if (low_all + 12.0f <= 1040.0f) {
			sy = low_all + 12.0f;
		} else {
			sx = std::max(30.0f, left_all - 12.0f);
		}
		for (const lab::a11y::Element &e : ui->elements()) { // nothing drawn at the start
			if ((e.name.rfind("label:", 0) == 0 || e.name.rfind("item:", 0) == 0) && e.w > 0.0f) {
				REQUIRE_MESSAGE(!(sx >= e.x && sx <= e.x + e.w && sy >= e.y && sy <= e.y + e.h), "something lies at the marquee's start: " << e.name);
			}
		}
		if (k == 1) {
			std::string dump;
			for (const Box &o : flat) {
				dump += " flat " + o.id + " " + std::to_string(static_cast<int>(o.x)) + "," + std::to_string(static_cast<int>(o.y)) + " " + std::to_string(static_cast<int>(o.w)) + "x" + std::to_string(static_cast<int>(o.h)) + ";";
			}
			for (const Box &o : now) {
				dump += " now " + o.id + " " + std::to_string(static_cast<int>(o.x)) + "," + std::to_string(static_cast<int>(o.y)) + " " + std::to_string(static_cast<int>(o.w)) + "x" + std::to_string(static_cast<int>(o.h)) + ";";
			}
			geometry = dump + " gap " + std::to_string(gap) + " above " + std::to_string(above) + " a " + std::to_string(ax) + " b " + std::to_string(bx) + " ay " + std::to_string(ay) + " by " + std::to_string(by) + " fault " + std::to_string(fault_x) + " press " + std::to_string(sx) + "," + std::to_string(sy);
		}
		expected.clear();
		left_out.clear();
		for (const Box &o : now) {
			if (o.x >= sx && o.x + o.w <= 970.0f && o.y >= 83.0f && o.y + o.h <= sy) {
				expected.push_back(o.id);
			} else if (o.x >= 970.0f && o.x < fault_x) { // (the fault's marquee reaches into it: it takes it)
				left_out.push_back(o.id);
			}
		}
		ui->pointer(sx, sy, false);
		frames(*ui, 1);
		ui->pointer(sx, sy, true);
		frames(*ui, 1);
		for (int f = 1; f <= 30; ++f) {
			const float t = static_cast<float>(f) / 30.0f;
			ui->pointer(sx + (970.0f - sx) * t, sy + (83.0f - sy) * t, true);
			frames(*ui, 1);
		}
		ui->pointer(970.0f, 83.0f, false);
		frames(*ui, 10);
		taken[k] = ui->selection();
		std::sort(taken[k].begin(), taken[k].end());
	}
	std::sort(expected.begin(), expected.end());
	REQUIRE_MESSAGE(expected.size() >= 2, "the vessels the marquee encloses: " << expected.size() << "; " << geometry);
	REQUIRE_MESSAGE(!left_out.empty(), "a vessel between the pointer's point and the fault's: none; " << geometry); // so that the fault takes one more
	CHECK(taken[1] == expected); // with no button: exactly the vessels in it, and not the one left out
	CHECK(taken[0] == taken[1]); // with the button, the same
}
