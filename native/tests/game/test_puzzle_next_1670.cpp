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

// the hand glides 0.5 s from the screen's middle to the name, presses one frame, lets go, rests 10 frames
void glide_press(lab::Ui &ui, const std::string &what) {
	float x = 0.0f, y = 0.0f, fx = 960.0f, fy = 540.0f;
	reach::rest_on_pill(ui, what, fx, fy);
	reach::rest_on_help(ui, what, fx, fy);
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
		const bool apart = e.name.rfind("goals:", 0) == 0 || e.name.rfind("booknote:", 0) == 0 || e.name.rfind("item:", 0) == 0;
		if (apart && e.name != b.name && overlaps(b, e)) {
			return "the button is over " + e.name;
		}
	}
	return {};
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

// a bench with a goal handed in to a slot (its chip on the strip), solved by progress: the strip's place shows
std::unique_ptr<lab::Ui> slotted() {
	std::unique_ptr<lab::Ui> ui = screen(true);
	std::string why;
	REQUIRE(ui->set_progress(R"({"format": "chem-progress/1", "done": ["copper_round"]})", why));
	REQUIRE_MESSAGE(ui->choose("copper_round", why), why);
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

TEST_CASE("puzzle next: a menu, the notebook or the open help card covers it (it fades, as the card comes) (Stage 1670)") {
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
	// the help card opened by a hand on its tab is no cover: the button stands over its blank tab row, unfaded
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
		REQUIRE(chips_in(tree) == 1); // the chip is there to be cleared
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
	REQUIRE(button >= 0); // (the tree is in reading order: the strip's top row, the button's, comes first)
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
	std::unique_ptr<lab::Ui> pinned = slotted();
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
	CHECK(drawn_share(*pinned, "back to the puzzles") == 255.0f);
}
