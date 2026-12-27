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

// NX1: where the button stands, against what else stands on the top strip and the bench: wholly below the pills (y 64, the
// room's top), above the bench (y 440), and clear of every goal chip, the help tab and the booknotes; "" where it does
const float ROOM_TOP = 64.0f, BENCH_TOP = 440.0f;
std::string nx1(const lab::a11y::Element &b, const std::vector<lab::a11y::Element> &tree) {
	if (b.y < ROOM_TOP) {
		return "the button is over the pills (y " + std::to_string(b.y) + ")";
	}
	if (b.y + b.h > BENCH_TOP) {
		return "the button reaches the bench (to y " + std::to_string(b.y + b.h) + ")";
	}
	for (const lab::a11y::Element &e : tree) {
		const bool apart = e.name.rfind("goals:", 0) == 0 || e.name.rfind("booknote:", 0) == 0;
		if (apart && e.name != b.name && b.x < e.x + e.w && e.x < b.x + b.w && b.y < e.y + e.h && e.y < b.y + b.h) {
			return "the button is over " + e.name;
		}
	}
	return {};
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
	ui->take_spoken();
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

TEST_CASE("puzzle next: the last puzzle's reads \"back to the puzzles\" and opens the puzzles' list (Stage 1670)") {
	std::unique_ptr<lab::Ui> ui = screen(true);
	std::string why;
	REQUIRE(ui->set_progress(R"({"format": "chem-progress/1", "done": ["copper_round"]})", why));
	REQUIRE_MESSAGE(ui->choose("copper_round", why), why);
	frames(*ui, 30);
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
	// the help card opened by a hand on its tab: it is over the button's place, which fades without a jump
	float fx = 960.0f, fy = 540.0f;
	REQUIRE(reach::rest_on_help(*ui, "puzzle:next", fx, fy));
	frames(*ui, 40);
	CHECK_FALSE(there(*ui, "puzzle:next_solved"));
	CHECK(drawn_share(*ui, "next puzzle") == 0.0f);
}

TEST_CASE("puzzle next: NX1, it stands in the top strip, over no pill, goal chip, help tab or the bench, in each state of the screen (Stage 1670)") {
	for (const bool in_order : { false, true }) {
		std::unique_ptr<lab::Ui> ui = opened(in_order);
		solve_pour_apart(*ui);
		const std::optional<lab::a11y::Element> b = element(*ui, "puzzle:next_solved");
		REQUIRE(b);
		CHECK_MESSAGE(nx1(*b, ui->elements()).empty(), nx1(*b, ui->elements()));
		CHECK(b->x == doctest::Approx(NEXT_X));
		CHECK(b->y == doctest::Approx(NEXT_Y));
		// the supplies' panel open on the left, as a hand opens it: still clear (it stands left of the button)
		float fx = 960.0f, fy = 540.0f;
		reach::rest_on_note(*ui, "booknote:supplies", "", fx, fy);
		frames(*ui, 20);
		if (const std::optional<lab::a11y::Element> again = element(*ui, "puzzle:next_solved")) {
			CHECK_MESSAGE(nx1(*again, ui->elements()).empty(), nx1(*again, ui->elements()));
		}
	}
	// the tree puts it after the goal strip's chips
	std::unique_ptr<lab::Ui> ui = opened(false);
	solve_pour_apart(*ui);
	int chip = -1, button = -1, k = 0;
	for (const lab::a11y::Element &e : ui->elements()) {
		chip = e.name.rfind("goals:", 0) == 0 ? k : chip;
		button = e.name == "puzzle:next_solved" ? k : button;
		++k;
	}
	CHECK(button > chip);
}

TEST_CASE("puzzle next: NX1 fires on a button over the bench, over the pills, or over a goal chip (Stage 1670)") {
	std::unique_ptr<lab::Ui> ui = opened(false);
	solve_pour_apart(*ui);
	const std::optional<lab::a11y::Element> found = element(*ui, "puzzle:next_solved");
	REQUIRE(found);
	lab::a11y::Element b = *found;
	const std::vector<lab::a11y::Element> tree = ui->elements();
	REQUIRE(nx1(b, tree).empty());
	lab::a11y::Element on_bench = b;
	on_bench.y = 420.0f; // a corrupted layout: the button's foot on the bench
	CHECK_FALSE(nx1(on_bench, tree).empty());
	lab::a11y::Element on_pills = b;
	on_pills.y = 30.0f;
	CHECK_FALSE(nx1(on_pills, tree).empty());
	for (const lab::a11y::Element &e : tree) {
		if (e.name.rfind("goals:", 0) == 0) {
			lab::a11y::Element on_chip = b;
			on_chip.x = e.x + 4.0f;
			on_chip.y = e.y + 4.0f;
			CHECK_FALSE(nx1(on_chip, tree).empty());
			break;
		}
	}
}
