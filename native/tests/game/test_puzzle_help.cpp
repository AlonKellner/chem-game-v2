// The puzzles' help (GAME_SPEC §13.7 Puzzles, Stage 1171): hints one at a time, the walk-through after a question, a
// section's summary once its puzzles are all solved, and puzzle 1's guided steps.
#include "lab/lab.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <array>
#include <nlohmann/json.hpp>

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

nlohmann::json catalogue() {
	return nlohmann::json::parse(pupil::read("data/puzzles.json"));
}

std::unique_ptr<lab::Ui> screen(const nlohmann::json &puzzles = catalogue()) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(puzzles.dump(), why, data_file), why);
	ui->frame(1.0 / 60.0);
	return ui;
}

// a click where the name is, as a hand that jumps makes it
void click(lab::Ui &ui, const std::string &what) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(reach::locate(ui, what, x, y), "not on the screen: " << what);
	ui.pointer(x, y, false);
	ui.pointer(x, y, true);
	ui.pointer(x, y, false);
	ui.frame(1.0 / 60.0);
}

bool there(lab::Ui &ui, const std::string &what) {
	float x = 0.0f, y = 0.0f;
	return ui.locate(what, x, y);
}

// the element's words, as the text player reads them; none where the tree has no such element. (Stage 1382) A puzzle's
// card folds to its tab: the pointer rests on the tab first, as a reader's would, and the card opens
std::optional<std::string> said(lab::Ui &ui, const std::string &name) {
	if (float tx = 0.0f, ty = 0.0f; name != "booknote:help" && ui.locate("booknote:help", tx, ty)) {
		ui.pointer(tx, ty, false);
	}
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

void open_puzzle(lab::Ui &ui, const std::string &id) {
	ui.press("menu:experiments");
	ui.frame(1.0 / 60.0);
	if (!there(ui, "experiment:" + id)) {
		REQUIRE(ui.press("menu:puzzles"));
		ui.frame(1.0 / 60.0);
	}
	REQUIRE(ui.press("experiment:" + id));
	ui.frame(1.0 / 60.0);
}

// puzzle 1 solved by its walkthrough's pours, as commands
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
}

} // namespace

TEST_CASE("puzzle help: hints revealed one at a time and in order, the button gone after the last; none for a puzzle with none (Stage 1171)") {
	std::unique_ptr<lab::Ui> ui = screen();
	CHECK_FALSE(there(*ui, "hint")); // no puzzle open
	open_puzzle(*ui, "pour_apart");
	const std::vector<std::string> hints = ui->puzzle_list()[0].hints;
	REQUIRE(hints.size() == 3);
	CHECK_FALSE(said(*ui, "hint:shown"));
	for (size_t k = 0; k < hints.size(); ++k) {
		click(*ui, "hint");
		const std::optional<std::string> shown = said(*ui, "hint:shown");
		for (size_t j = 0; j < hints.size(); ++j) {
			CHECK_MESSAGE(has(shown, hints[j]) == (j <= k), "after " << k + 1 << " clicks, hint " << j + 1);
		}
		CHECK(has(shown, "hint " + std::to_string(k + 1) + " of 3: " + hints[k]));
	}
	CHECK_FALSE(there(*ui, "hint"));
	CHECK_FALSE(said(*ui, "hint"));
	// opened again: what was revealed stays
	open_puzzle(*ui, "one_cup_short");
	CHECK_FALSE(said(*ui, "hint:shown"));
	open_puzzle(*ui, "pour_apart");
	CHECK(has(said(*ui, "hint:shown"), hints[2]));

	nlohmann::json bare = catalogue();
	bare["experiments"][0].erase("hints");
	std::unique_ptr<lab::Ui> without = screen(bare);
	open_puzzle(*without, "pour_apart");
	CHECK_FALSE(said(*without, "hint")); // (Stage 1382: said opens the folded card first)
	CHECK(said(*without, "walkthrough"));
	bare["experiments"][0].erase("explain");
	std::unique_ptr<lab::Ui> nothing = screen(bare);
	open_puzzle(*nothing, "pour_apart");
	CHECK_FALSE(there(*nothing, "walkthrough"));
}

TEST_CASE("puzzle help: the walk-through asks first; \"not now\" leaves it hidden, \"show\" reveals it (Stage 1171)") {
	std::unique_ptr<lab::Ui> ui = screen();
	open_puzzle(*ui, "pour_apart");
	const std::string explain = ui->puzzle_list()[0].explain;
	click(*ui, "walkthrough");
	CHECK(has(said(*ui, "walkthrough:text"), "This shows the solution. Show it?"));
	CHECK_FALSE(has(said(*ui, "walkthrough:text"), explain));
	click(*ui, "walkthrough:no");
	CHECK_FALSE(said(*ui, "walkthrough:text"));
	click(*ui, "walkthrough");
	click(*ui, "walkthrough:show");
	CHECK(said(*ui, "walkthrough:text") == explain);
	CHECK_FALSE(there(*ui, "walkthrough"));
	CHECK_FALSE(there(*ui, "walkthrough:show"));
}

TEST_CASE("puzzle help: a section's summary once its last puzzle is solved, \"more\" its explanation, offered again in the list; none for an unfinished one (Stage 1171)") {
	std::unique_ptr<lab::Ui> ui = screen();
	const lab::SectionView section = ui->sections().front();
	open_puzzle(*ui, "pour_apart");
	solve_pour_apart(*ui);
	CHECK(ui->puzzle_list()[0].solved);
	CHECK_FALSE(said(*ui, "summary:card")); // one of two
	ui->press("menu:experiments");
	ui->frame(1.0 / 60.0);
	CHECK_FALSE(there(*ui, "summary:" + section.id));
	ui->press("menu:experiments");

	std::string why;
	open_puzzle(*ui, "one_cup_short"); // (the solved bench left first: shown, it would be marked again at once)
	REQUIRE(ui->set_progress(R"({"format": "chem-progress/1", "done": ["one_cup_short"]})", why));
	open_puzzle(*ui, "pour_apart");
	CHECK_FALSE(said(*ui, "summary:card"));
	solve_pour_apart(*ui);
	std::optional<std::string> card = said(*ui, "summary:card");
	CHECK(has(card, section.summary));
	CHECK_FALSE(has(card, section.explain));
	click(*ui, "summary:more");
	CHECK(has(said(*ui, "summary:card"), section.explain));
	CHECK_FALSE(there(*ui, "summary:more"));
	click(*ui, "summary:close");
	CHECK_FALSE(said(*ui, "summary:card"));

	ui->press("menu:experiments");
	ui->frame(1.0 / 60.0);
	CHECK(has(said(*ui, "summary:" + section.id), section.title));
	click(*ui, "summary:" + section.id);
	card = said(*ui, "summary:card");
	CHECK(has(card, section.summary));
	CHECK_FALSE(has(card, section.explain));
}

TEST_CASE("puzzle help: puzzle 1's guided steps point first at the acid, are free of the strict switch, and play to its goals (Stage 1171)") {
	lab::Pupil p;
	p.ui = screen();
	open_puzzle(*p.ui, "pour_apart");
	REQUIRE(p.ui->tutorial() != nullptr);
	REQUIRE_FALSE(p.ui->tutorial()->gestures().empty());
	CHECK(p.ui->tutorial()->gestures().front().what == "item:acid");
	CHECK(p.ui->tutorial()->gestures().front().to == "item:cup_a");
	CHECK_FALSE(there(*p.ui, "tutorial:strict"));
	std::string why;
	REQUIRE_MESSAGE(lab::follow_through(p, 600.0, why), why);
	p.frames(120);
	CHECK(p.ui->puzzle_list()[0].solved);
}

// (the inbox's 1113: new controls played at a person's pace) the cursor carried a frame at a time to each
TEST_CASE("puzzle help: at a person's pace: puzzle 1 opened from the list, two hints and the walk-through asked for (Stage 1171)") {
	std::unique_ptr<lab::Ui> ui = screen();
	float at_x = 960.0f, at_y = 540.0f;
	const auto go = [&](const std::string &what) {
		float x = 0.0f, y = 0.0f;
		if (what == "menu:experiments") { // (Stage 779) its button in the clock's menu: the hand to the clock's pill first, as a person's
			float px = 0.0f, py = 0.0f;
			REQUIRE(ui->locate("booknote:clock", px, py));
			for (int f = 1; f <= 30; ++f) {
				const float s = static_cast<float>(f) / 30.0f;
				ui->pointer(at_x + (px - at_x) * s, at_y + (py - at_y) * s, false);
				ui->frame(1.0 / 60.0);
			}
			at_x = px;
			at_y = py;
		}
		// (Stage 1382) by the way a hand reaches it: the help's card folded to its tab, over the tab and down into it
		std::vector<std::array<float, 2>> way;
		REQUIRE_MESSAGE(reach::way_to(*ui, what, at_x, at_y, false, way), "not on the screen: " << what);
		for (const auto &[wx, wy] : way) {
			for (int f = 1; f <= 30; ++f) {
				const float s = static_cast<float>(f) / 30.0f;
				ui->pointer(at_x + (wx - at_x) * s, at_y + (wy - at_y) * s, false);
				ui->frame(1.0 / 60.0);
			}
			at_x = wx;
			at_y = wy;
		}
		x = at_x;
		y = at_y;
		ui->pointer(x, y, true);
		ui->frame(1.0 / 60.0);
		ui->pointer(x, y, false);
	};
	go("menu:experiments");
	ui->frame(1.0 / 60.0);
	go("menu:puzzles");
	ui->frame(1.0 / 60.0);
	go("experiment:pour_apart");
	ui->frame(1.0 / 60.0);
	const std::vector<std::string> hints = ui->puzzle_list()[0].hints;
	go("hint");
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
		CHECK(has(said(*ui, "hint:shown"), hints[0]));
		CHECK_FALSE(has(said(*ui, "hint:shown"), hints[1]));
	}
	go("hint");
	ui->frame(1.0 / 60.0);
	CHECK(has(said(*ui, "hint:shown"), hints[1]));
	CHECK_FALSE(has(said(*ui, "hint:shown"), hints[2]));
	go("walkthrough");
	ui->frame(1.0 / 60.0);
	CHECK(has(said(*ui, "walkthrough:text"), "Show it?"));
	go("walkthrough:show");
	ui->frame(1.0 / 60.0);
	CHECK(said(*ui, "walkthrough:text") == ui->puzzle_list()[0].explain);
}
