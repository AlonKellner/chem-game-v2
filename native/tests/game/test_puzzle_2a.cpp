// (Stage 1615; docs/roadmap/PUZZLE_WALKTHROUGHS.md "Move things, and wear the gear", 2a "Carry it safely"; the user's first puzzle,
// before any pour): it opens the list, its bench puts out the four pieces of gear and three marks, and a person carries each
// beaker to its mark with the four bars whole. The second form (Stage 1645): the bench's rule is that no heat reaches the hands (every bar at least 0.99).
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

void walk(lab::Ui &ui, float &px, float &py, float x, float y, int frames = 24) {
	for (int f = 1; f <= frames; ++f) {
		const float s = static_cast<float>(f) / static_cast<float>(frames);
		ui.pointer(px + (x - px) * s, py + (y - py) * s, false);
		ui.frame(1.0 / 60.0);
	}
	px = x;
	py = y;
}

void click(lab::Ui &ui, float x, float y) {
	ui.pointer(x, y, true);
	ui.frame(1.0 / 60.0);
	ui.pointer(x, y, false);
	ui.frame(1.0 / 60.0);
}

std::optional<lab::a11y::Element> element(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e;
		}
	}
	return std::nullopt;
}

std::unique_ptr<lab::Ui> opened() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/carry_safely.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	return ui;
}

} // namespace

TEST_CASE("puzzle 2a: the game's list opens with it: the first puzzle listed is 2a, in a section of its own before the first pour (Stage 1615)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	const auto listed = ui->puzzle_list();
	REQUIRE(!listed.empty());
	CHECK(listed.front().id == "carry_safely");
	CHECK(listed.front().title == "1. Carry it safely");
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	CHECK(catalogue.at("sections").front().at("id") == "safety");
	CHECK(catalogue.at("experiments").front().at("section") == "safety");
}

TEST_CASE("puzzle 2a: the bench puts out four pieces of gear, none worn, three marks A, B and C, and three beakers told by their words (Stage 1615)") {
	auto ui = opened();
	for (const char *piece : { "goggles", "lab_coat", "gloves", "gas_mask" }) {
		const auto g = element(*ui, std::string("gear:") + piece);
		REQUIRE_MESSAGE(g, piece);
		CHECK_MESSAGE(g->value.rfind("not worn", 0) == 0, g->value); // (Stage 1713: and asked, where a goal asks it)
	}
	for (const char *mark : { "spot_a", "spot_b", "spot_c" }) {
		CHECK(element(*ui, std::string("item:") + mark));
	}
	CHECK(element(*ui, "item:spot_a")->label == "mark A");
	CHECK(element(*ui, "item:spot_c")->label == "mark C");
	CHECK(ui->lab().view().goals.size() == 5); // (Stage 1799: and "bars kept full", met while the bars are whole)
	for (const lab::Goal &g : ui->lab().view().goals) {
		CHECK(g.met == (g.id == "bars_full"));
	}
}

// (Stage 1708) the acid's goal asks the gloves, the coat and the goggles worn while it is carried: put on, each by its pill
void wear_the_gear(lab::Ui &ui, float &px, float &py) {
	for (const char *piece : { "gloves", "lab_coat", "goggles" }) {
		float gx = 0.0f, gy = 0.0f;
		REQUIRE(ui.locate(std::string("gear:") + piece, gx, gy));
		walk(ui, px, py, gx, gy);
		click(ui, gx, gy);
		REQUIRE_MESSAGE(element(ui, std::string("gear:") + piece)->value == "worn", piece);
	}
}

TEST_CASE("puzzle 2a: at a person's pace: gloves put on by the pill, each beaker carried to its mark in turn, the three goals met after their 2 s and the four bars whole (Stage 1615)") {
	auto ui = opened();
	float px = 960.0f, py = 540.0f;
	wear_the_gear(*ui, px, py);
	const struct { const char *item, *mark; } trips[] = { { "empty", "spot_a" }, { "acid", "spot_b" }, { "hot", "spot_c" } };
	for (const auto &t : trips) {
		float ix = 0.0f, iy = 0.0f, mx = 0.0f, my = 0.0f;
		REQUIRE(ui->locate(std::string("item:") + t.item, ix, iy));
		REQUIRE(ui->locate(std::string("item:") + t.mark, mx, my));
		walk(*ui, px, py, ix, iy);
		click(*ui, ix, iy); // picked up
		walk(*ui, px, py, mx, my, 50);
		click(*ui, mx, my); // put down in the rectangle
		ui->frame(1.0 / 60.0);
		CHECK_MESSAGE(element(*ui, std::string("item:") + t.mark)->value == std::string("on it: ") + t.item, t.item);
	}
	for (int f = 0; f < 200; ++f) {
		ui->frame(1.0 / 60.0);
	}
	for (const lab::Goal &g : ui->lab().view().goals) {
		CHECK_MESSAGE(g.met, g.name);
	}
	for (const char *bar : { "safety:eyes", "safety:body", "safety:hands", "safety:lungs" }) {
		const auto b = element(*ui, bar);
		REQUIRE_MESSAGE(b, bar);
		CHECK_MESSAGE(b->value.rfind("100 %", 0) == 0, bar << " reads " << b->value);
	}
}

TEST_CASE("puzzle 2a: set down in the wrong place, a beaker leaves its goal unmet: the acid on A is not the acid on B (Stage 1615)") {
	auto ui = opened();
	float px = 960.0f, py = 540.0f, ix = 0.0f, iy = 0.0f, mx = 0.0f, my = 0.0f;
	REQUIRE(ui->locate("item:acid", ix, iy));
	REQUIRE(ui->locate("item:spot_a", mx, my));
	walk(*ui, px, py, ix, iy);
	click(*ui, ix, iy);
	walk(*ui, px, py, mx, my, 50);
	click(*ui, mx, my);
	ui->frame(1.0 / 60.0);
	CHECK(element(*ui, "item:spot_a")->value == "on it: acid"); // (it did stand there: the goal is unmet for the place)
	for (int f = 0; f < 200; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const auto goals = ui->lab().view().goals;
	const auto acid = std::find_if(goals.begin(), goals.end(), [](const lab::Goal &g) { return g.id == "acid_on_b"; });
	REQUIRE(acid != goals.end());
	CHECK_FALSE(acid->met);
}

// (Stage 1645) the second form: the hot beaker (82 C, Stage 1551) puts heat into a bare hand, and the goals hold the bars whole: "no heat reaches the hands", a lab rule, not a claim that a small reading is an injury
TEST_CASE("puzzle 2a: bare-handed, heat reaches the hands however quickly the hot beaker is carried, and its goal stays unmet; with gloves it is met (Stage 1645)") {
	for (const bool gloves : { false, true }) {
		// std::string, not two literals: a ternary of them is a `const char *`, which doctest streams as the POINTER --
		// this very line logged "0x105d9edf7" beside each of its messages until the fourth review's run was read.
		INFO(std::string(gloves ? "gloves on" : "bare hands"));
		auto ui = opened();
		float px = 960.0f, py = 540.0f, ix = 0.0f, iy = 0.0f, mx = 0.0f, my = 0.0f;
		if (gloves) {
			float gx = 0.0f, gy = 0.0f;
			REQUIRE(ui->locate("gear:gloves", gx, gy));
			walk(*ui, px, py, gx, gy);
			click(*ui, gx, gy);
		}
		REQUIRE(ui->locate("item:hot", ix, iy));
		REQUIRE(ui->locate("item:spot_c", mx, my));
		walk(*ui, px, py, ix, iy);
		click(*ui, ix, iy);
		walk(*ui, px, py, mx, my, 50); // 0.83 s: the quickest a person carries it across the bench
		click(*ui, mx, my);
		ui->frame(1.0 / 60.0);
		CHECK(element(*ui, "item:spot_c")->value == "on it: hot");
		for (int f = 0; f < 600; ++f) { // ten seconds more: the hands' bar heals slowly (1/600 a second); the worst state is Stage 1644's rule, so this test reads right after the carry and ten seconds on
			ui->frame(1.0 / 60.0);
		}
		const auto goals = ui->lab().view().goals;
		const auto hot = std::find_if(goals.begin(), goals.end(), [](const lab::Goal &g) { return g.id == "bars_full"; }); // (Stage 1799: the bars are the last goal's)
		REQUIRE(hot != goals.end());
		const std::string hands = element(*ui, "safety:hands")->value;
		// std::string, not a ternary of two literals: that is a `const char *` either way, and doctest streams it as the
		// POINTER -- this very line printed "0x1053de376hands 88 % of itself" until it was read
		MESSAGE(std::string(gloves ? "gloves: " : "bare: ") << "hands " << hands << ", goal met " << hot->met);
		CHECK(hot->met == gloves);
		CHECK((hands.rfind("100 %", 0) == 0) == gloves);
	}
}

// (Stage 1644) THE ONE THAT CATCHES WHAT STAGE 1551's OWN TEST COULD NOT. 1551 held the beaker for a chosen 12 s and
// then read the BAR it was built around, so it could only confirm the number I already believed. Watch played the
// puzzle instead and read the GOALS: a bare carry of 0.83 to 4 s leaves the hands at 88 to 51 %, never under the
// goal's half, and all three goals were met every time; and after a 12 s carry, which does empty the bar, 330 s of
// waiting heals it to 55 % and the goals pass again. A bar that heals lets a burnt player through by standing still.
//
// So this plays 2a bare-handed at the walk's own pace, reads the GOALS, and reads them again after the heal has had
// its time. The goal is 0.99 -- "no heat reaches the hands", a rule of this bench and not a claim that a small
// reading is an injury (data/burn.json puts reversible injury at a bar of 47 %).
TEST_CASE("puzzle 2a: carried bare-handed at a person's pace, the hot beaker leaves its goal unmet, and waiting for the bar to heal does not meet it (Stage 1644)") {
	auto ui = opened();
	float px = 960.0f, py = 540.0f;
	const struct { const char *item, *mark; } trips[] = { { "empty", "spot_a" }, { "acid", "spot_b" }, { "hot", "spot_c" } };
	for (const auto &t : trips) {
		float ix = 0.0f, iy = 0.0f, mx = 0.0f, my = 0.0f;
		REQUIRE(ui->locate(std::string("item:") + t.item, ix, iy));
		REQUIRE(ui->locate(std::string("item:") + t.mark, mx, my));
		walk(*ui, px, py, ix, iy);
		click(*ui, ix, iy);
		walk(*ui, px, py, mx, my, 50); // (the same 50 frames the gloved case walks: no slower, no faster)
		click(*ui, mx, my);
		ui->frame(1.0 / 60.0);
		CHECK_MESSAGE(element(*ui, std::string("item:") + t.mark)->value == std::string("on it: ") + t.item, t.item);
	}
	for (int f = 0; f < 200; ++f) { // their 2 s on the mark
		ui->frame(1.0 / 60.0);
	}
	const auto hands = element(*ui, "safety:hands");
	REQUIRE_MESSAGE(hands.has_value(), "no hands bar");
	MESSAGE("bare-handed, the carry done: the hands read " << hands->value);
	bool all_now = true;
	for (const lab::Goal &g : ui->lab().view().goals) {
		all_now = all_now && g.met;
	}
	CHECK_FALSE_MESSAGE(all_now, "bare-handed, every goal was met: the gear made no difference");

	// AND THE HEAL DOES NOT UNDO IT. The bar fills at 1/600 a second, so 0.99 returns in minutes of standing still.
	for (int f = 0; f < 60 * 400; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const auto healed = element(*ui, "safety:hands");
	REQUIRE_MESSAGE(healed.has_value(), "no hands bar");
	MESSAGE("after 400 s of standing still, the hands read " << healed->value);
	bool all_healed = true;
	for (const lab::Goal &g : ui->lab().view().goals) {
		all_healed = all_healed && g.met;
	}
	// THE BAR IS WHOLE AGAIN AND THE GOALS ARE STILL UNMET, which is the whole point of the stage: a safety term is
	// judged by the worst its bar has read, so standing still cannot undo what reached the person. (This comment once
	// said the opposite -- it was written for the `spoils` attempt, which was measured and dropped, and it survived
	// the change. Watch caught it saying the reverse of the CHECK beneath it.)
	CHECK_FALSE_MESSAGE(all_healed, "the goals were met again once the bar healed: waiting passed the puzzle");

	// AND THE PLAYER IS TOLD WHY, ONCE. Without this the screen shows four bars at 100 %, every beaker on its mark,
	// three goals "not met" and nothing said at all, which in one of the first puzzles reads as a broken game
	// (Watch played exactly that). The words name the bar, what the goal asks, and the two ways out.
	int told = 0; // (counted, not flagged: one bar carries a term in each of 2a's three goals)
	for (const lab::Notice &n : ui->lab().view().notices) {
		told += (n.says.find("Something reached your hands") != std::string::npos && n.says.find("Start the puzzle again") != std::string::npos) ? 1 : 0;
	}
	MESSAGE("the lab said it " << told << " time(s)");
	CHECK_MESSAGE(told > 0, "nothing on the screen says why the goals cannot be met");
	CHECK_MESSAGE(told == 1, "said once for each of the three goals instead of once for the bench");
}

// (Stage 1644) AN UNDO DOES NOT TAKE IT BACK, MEASURED. Watch expected it would -- `GoalTerm::worst` is saved, so a
// restored bench should remember what it remembered -- and asked for a test. The test says otherwise: after eight
// presses of undo the beaker is still on its mark ("on it: hot") and the worst still reads 0.859, so the undo moves
// nothing here at all. Undoing any action is Stage 1436, which is not built. So the lab's own words promise only what
// exists -- "Start the puzzle again" and no mention of undo -- and this case stands as the proof of that, to be
// rewritten the day undo arrives.
TEST_CASE("puzzle 2a: undo does not take back what reached the hands, so the lab does not offer it (Stage 1644)") {
	auto ui = opened();
	float px = 960.0f, py = 540.0f, ix = 0.0f, iy = 0.0f, mx = 0.0f, my = 0.0f;
	REQUIRE(ui->locate("item:hot", ix, iy));
	REQUIRE(ui->locate("item:spot_c", mx, my));
	walk(*ui, px, py, ix, iy);
	click(*ui, ix, iy);
	walk(*ui, px, py, mx, my, 50);
	click(*ui, mx, my);
	for (int f = 0; f < 200; ++f) {
		ui->frame(1.0 / 60.0);
	}
	for (int i = 0; i < 8; ++i) {
		ui->key(lab::Ui::KeyUndo, 0);
		ui->frame(1.0 / 60.0);
	}
	const lab::LabView after = ui->lab().view();
	double worst = -2.0;
	for (const lab::Goal &g : after.goals) { // (Stage 1713: by id, the front goal is the gear's now)
		for (const lab::GoalTerm &t : g.terms) {
			worst = g.id == "bars_full" && t.quantity.what == "hands" ? t.worst : worst; // (Stage 1799: the bars are the last goal's)
		}
	}
	REQUIRE_MESSAGE(worst >= 0.0, "the hot beaker's goal read no hands term");
	MESSAGE("after eight undos the hands' worst reads " << worst);
	CHECK(worst < 0.99); // (it is NOT taken back; the day undo arrives this check is the one to turn round)
	// (the word itself, strictly: the notice is worded "does not take it back" precisely so that any mention of undo
	// at all is an OFFER of it, and this check can stay strict until Stage 1436 makes the offer true)
	bool told_of_undo = false;
	for (const lab::Notice &n : after.notices) {
		told_of_undo = told_of_undo || n.says.find("undo") != std::string::npos;
	}
	CHECK_FALSE_MESSAGE(told_of_undo, "the lab offered an undo that does not take this back");

}

// (Stage 1644, inbox q1793 with Screen) WHAT THE PLAYER SEES, and the reason this case exists at all. The first test of
// this rule read lab().view().notices and passed while the screen said nothing: the lab held the words, the game drew
// notices only in the clock's menu, and that menu is shut in this puzzle. Watch found it by playing and reading the
// drawn text. So this case reads the DRAWN TEXT and the chip's own state, and nothing the player cannot see.
TEST_CASE("puzzle 2a: the screen says the goal is lost and why, with no menu opened (Stage 1644)") {
	auto ui = opened();
	const auto screen_says = [&](const std::string &words) {
		const lab::DrawList &d = ui->draw();
		std::string all;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				all.append(d.text.data() + c.first, static_cast<size_t>(c.count));
				all += ' '; // (a space, not a bar: the reason is WRAPPED into a line each, and wrapped() cuts at spaces)
			}
		}
		return all.find(words) != std::string::npos;
	};
	float px = 960.0f, py = 540.0f, ix = 0.0f, iy = 0.0f, mx = 0.0f, my = 0.0f;
	REQUIRE(ui->locate("item:hot", ix, iy));
	REQUIRE(ui->locate("item:spot_c", mx, my));
	REQUIRE_FALSE_MESSAGE(screen_says("Something reached your"), "the screen said it before anything had happened");
	walk(*ui, px, py, ix, iy);
	click(*ui, ix, iy);
	walk(*ui, px, py, mx, my, 50);
	// WHILE IT IS STILL IN HAND, NOTHING OF THE VERDICT IS ANYWHERE: not the reason, not the word on a label, not a
	// value in the tree. The first version of this check looked only for the reason's own words, and so passed while
	// the three labels carried the cross and the word "lost" with no reason beside them -- which is the very thing the
	// spec says never happens, and which the stage's own review caught by reading. Both halves are checked now.
	CHECK_FALSE_MESSAGE(screen_says("Something reached your"), "the reason was drawn mid-carry, with the beaker in hand");
	CHECK_FALSE_MESSAGE(screen_says("lost"), "a label said the goal was lost mid-carry, with no reason beside it");
	for (const lab::a11y::Element &e : ui->elements()) {
		CHECK_FALSE_MESSAGE(e.value.find("lost") == 0, "the tree read the verdict mid-carry: " << e.name);
	}
	click(*ui, mx, my);
	for (int f = 0; f < 60; ++f) { // (the line eases in over 0.5 s once the hand is empty)
		ui->frame(1.0 / 60.0);
	}
	CHECK_MESSAGE(screen_says("Something reached your hands"), "nothing on the screen says why the goal cannot be met");
	CHECK_MESSAGE(screen_says("Start the puzzle again"), "the screen does not say what to do about it");
	CHECK_MESSAGE(screen_says("lost"), "no chip says the goal is lost");
	// and the chip itself, as a screen reader hears it: its state, and the reason as part of the chip
	bool heard = false;
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.value.find("lost") == 0) {
			heard = heard || e.value.find("Something reached your hands") != std::string::npos;
			MESSAGE("the label \"" << e.label << "\" is heard as: " << e.value);
		}
	}
	CHECK_MESSAGE(heard, "the tree does not give the reason with the lost chip");
	// gloved, none of it is drawn at all
	auto clean = opened();
	float cgx = 0.0f, cgy = 0.0f;
	float cx0 = 960.0f, cy0 = 540.0f;
	REQUIRE(clean->locate("gear:gloves", cgx, cgy));
	walk(*clean, cx0, cy0, cgx, cgy);
	click(*clean, cgx, cgy);
	REQUIRE(element(*clean, "gear:gloves")->value == "worn");
	float gx = 0.0f, gy = 0.0f, gm = 0.0f, gn = 0.0f;
	REQUIRE(clean->locate("item:hot", gx, gy));
	REQUIRE(clean->locate("item:spot_c", gm, gn));
	float cx = cx0, cy = cy0;
	walk(*clean, cx, cy, gx, gy);
	click(*clean, gx, gy);
	walk(*clean, cx, cy, gm, gn, 50);
	click(*clean, gm, gn);
	for (int f = 0; f < 60; ++f) {
		clean->frame(1.0 / 60.0);
	}
	const lab::DrawList &d = clean->draw();
	std::string all;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text) {
			all.append(d.text.data() + c.first, static_cast<size_t>(c.count));
		}
	}
	CHECK_MESSAGE(all.find("Something reached your") == std::string::npos, "gloved, the screen still said something reached the hands");
}

// (Stage 1644) SAVED AFTER A BURN AND LOADED WITH THE BAR HEALED, the goal is still lost. The spec and the TDD both say
// `worst` is saved for exactly this, and nothing proved it: the stage's own review found the claim standing on no test.
// It is the whole point of keeping the worst -- a player who fails, saves, and comes back must not find the puzzle
// passed by the bars having filled while the file sat on disk.
TEST_CASE("puzzle 2a: a bench saved after a burn and loaded with its bar whole again keeps the goal lost (Stage 1644)") {
	auto ui = opened();
	float px = 960.0f, py = 540.0f;
	float ix = 0.0f, iy = 0.0f;
	REQUIRE(ui->locate("item:hot", ix, iy));
	walk(*ui, px, py, ix, iy);
	click(*ui, ix, iy); // the hot beaker taken bare-handed
	for (int f = 0; f < 120; ++f) {
		ui->frame(1.0 / 60.0);
	}
	float mx = 0.0f, my = 0.0f;
	REQUIRE(ui->locate("item:spot_c", mx, my));
	walk(*ui, px, py, mx, my, 50);
	click(*ui, mx, my);
	for (int f = 0; f < 60; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const auto lost_goals = [](const lab::Lab &l) {
		int n = 0;
		for (const lab::Goal &g : l.view().goals) {
			n += g.lost ? 1 : 0;
		}
		return n;
	};
	REQUIRE_MESSAGE(lost_goals(ui->lab()) > 0, "nothing was lost by carrying the hot beaker bare-handed");
	std::string why;
	// the bars heal in the save's own lab first, so the loaded one opens with them whole
	for (int f = 0; f < 60 * 400; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const std::string healed = ui->lab().save();
	std::unique_ptr<lab::Lab> again = lab::Lab::load(healed, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	const auto hands = element(*ui, "safety:hands");
	REQUIRE(hands.has_value());
	MESSAGE("saved with the hands healed to " << hands->value << ", loaded: " << lost_goals(*again) << " goals still lost");
	// THE BAR REALLY IS WHOLE in the save, checked and not merely printed: under 0.99 the load would mark the goal lost
	// from the reading of the moment, and the case would pass without `worst` having been saved at all (the review)
	REQUIRE_MESSAGE(hands->value.find("100 %") != std::string::npos,
		"the bar had not healed, so this proves nothing about the worst being saved: " << hands->value);
	// the bar is whole again in the save, and the goal is still lost in the bench made from it -- BEFORE a single step,
	// which is what a player meets when they load a failed bench with its clock stopped. MEASURED AGAINST ITS OWN
	// ABSENCE: with `keep_worst` taken out of the load, this reads 0 goals lost where it reads 3, so the case fails
	// without the mend rather than passing either way
	CHECK_MESSAGE(lost_goals(*again) > 0, "loaded with the bar healed, the goal forgot the burn: worst was not kept");
	bool any_met = false;
	for (const lab::Goal &g : again->view().goals) {
		any_met = any_met || (g.met && g.id == "bars_full"); // (Stage 1799: the bars' goal; the beakers' goals hold only where they stand)
	}
	CHECK_FALSE_MESSAGE(any_met, "a goal is met on the loaded bench: the save let waiting undo the burn");
	// and it still says why, from the loaded bench's own reckoning
	for (const lab::Goal &g : again->view().goals) {
		if (g.lost) {
			CHECK_MESSAGE(!g.lost_says.empty(), "the loaded bench knows the goal is lost but has no words for why");
		}
	}
}

// (Stage 1644) A SPOIL THAT NAMES NEITHER AN ITEM NOR A SLOT is about the PERSON, and now holds. Before this stage
// `goal_holds` resolved a vessel before it read anything, so such a spoil -- or such a goal -- could never hold at all:
// a bench could declare "the hands have been hurt" and would be told nothing for ever. No puzzle in `data/` writes one,
// which is why the mend had no test and the stage's own review called that out. The bench is built here rather than
// added to the data, since nothing in the game needs one yet and a puzzle nobody plays is a puzzle nobody maintains.
TEST_CASE("a spoil that names neither item nor slot is read of the person, and spoils the bench when a bar falls (Stage 1644)") {
	const nlohmann::json puzzle = nlohmann::json::parse(pupil::read("data/puzzles/carry_safely.json"));
	nlohmann::json mine = puzzle;
	mine["spoils"] = nlohmann::json::array({ nlohmann::json{
		{ "id", "hands_hurt" },
		{ "name", "something reached the hands" },
		{ "hint", "Hold the hot beaker with the gloves on." },
		{ "terms", nlohmann::json::array({ nlohmann::json{
			{ "quantity", nlohmann::json{ { "what", "hands" }, { "measure", "of itself" } } },
			{ "compare", "below" },
			{ "value", 0.99 } } }) } } });
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(mine.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const auto spoilt = [&]() {
		for (const lab::Goal &g : ui->lab().view().spoils) {
			if (g.id == "hands_hurt" && g.met) {
				return true;
			}
		}
		return false;
	};
	// at the opening, with the hands whole, it is NOT spoilt: a bar at 1 is not below 0.99
	CHECK_FALSE_MESSAGE(spoilt(), "the bench was spoilt before anything was touched");
	float px = 960.0f, py = 540.0f, ix = 0.0f, iy = 0.0f;
	REQUIRE(ui->locate("item:hot", ix, iy));
	walk(*ui, px, py, ix, iy);
	click(*ui, ix, iy); // the hot beaker, bare-handed
	for (int f = 0; f < 120; ++f) {
		ui->frame(1.0 / 60.0);
	}
	MESSAGE("with the hot beaker carried bare-handed, the person's own spoil reads " << (spoilt() ? std::string("spoilt") : std::string("not spoilt")));
	CHECK_MESSAGE(spoilt(), "a spoil of the person's own never fired, though the hands fell past what it names");
}

// (Stage 1644) A PERSON'S OWN GOAL ON THE STRIP, which is the bench Watch built to guard the mend and which this stage
// had no test for. 2a's three goals each name a vessel, so they are drawn on labels and its strip is empty; a goal that
// names neither item nor slot is the person's own, and `strip_goals` puts it on a CHIP. So this is the only bench that
// exercises the chip's own lost state -- the crossed box, the drained bar, the word in the tree -- which is where the
// second round of the review found the gate on the empty hand missing after I had written that all of it asked.
//
// It also asks one goal `between` 0.99 and 1, which the first mend of the spoils fault would have robbed of its worst.
TEST_CASE("at a person's pace: a goal of the person's own is lost on its chip, and never mid-carry (Stage 1644)") {
	const nlohmann::json puzzle = nlohmann::json::parse(pupil::read("data/puzzles/carry_safely.json"));
	nlohmann::json mine = puzzle;
	const auto term = [](const char *compare, const nlohmann::json &how) {
		nlohmann::json t{ { "quantity", nlohmann::json{ { "what", "hands" }, { "measure", "of itself" } } },
			{ "compare", compare } };
		t.update(how); // ("value" for one bound; "values" for `between`, which takes the pair)
		return t;
	};
	// a bench's goal must name a SLOT of the outbox (1 to 6; 2a uses 1, 2 and 3), so "neither item nor slot" is not
	// writable in a bench at all -- only a spoil may leave both out, which the case above this one plays. What IS
	// writable, and what strip_goals puts on a chip, is a goal with a slot and NO ITEM: with nothing handed into that
	// slot its terms are read with no item, which is the very path this stage mended
	mine["goals"].push_back(nlohmann::json{ { "id", "unhurt" }, { "name", "nothing reached your hands" }, { "slot", 4 },
		{ "terms", nlohmann::json::array({ term("at_least", nlohmann::json{ { "value", 0.99 } }) }) } });
	mine["goals"].push_back(nlohmann::json{ { "id", "unhurt_between" }, { "name", "your hands between 0.99 and 1" },
		{ "slot", 5 },
		{ "terms", nlohmann::json::array({ term("between", nlohmann::json{ { "values", nlohmann::json::array({ 0.99, 1.0 }) } }) }) } });
	// (third review) A GOAL ASKING THE BAR TO BE LOW. A worst is the LOWEST a bar has read, so it tells of a FALL only
	// where the term asks the bar to be high. Read for any comparison -- which is where dropping the first round's
	// operator guard left it -- this goal is marked lost at the quiet check on opening with the hands whole at 1, and
	// the screen says "Something reached your hands" of a bench where nothing has. No bench in data/ writes such a goal,
	// so only a bench written here can hold the mend to it.
	mine["goals"].push_back(nlohmann::json{ { "id", "hands_low" }, { "name", "your hands at most half" }, { "slot", 6 },
		{ "terms", nlohmann::json::array({ term("at_most", nlohmann::json{ { "value", 0.5 } }) }) } });
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(mine.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const auto says = [&](const char *what) {
		const lab::DrawList &d = ui->draw();
		std::string all;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				all += std::string(d.text.data() + c.first, static_cast<size_t>(c.count)) + " ";
			}
		}
		return all.find(what) != std::string::npos;
	};
	const auto lost_of = [&](const char *id) {
		for (const lab::Goal &g : ui->lab().view().goals) {
			if (g.id == id) {
				return g.lost;
			}
		}
		FAIL("no goal " << id);
		return false;
	};
	CHECK_FALSE_MESSAGE(lost_of("hands_low"), "a goal asking the hands to be AT MOST half was lost with the bar whole at 1");
	CHECK_FALSE_MESSAGE(says("Something reached your"), "the bench said something reached the hands before anything had");
	// the person's goals are ON THE STRIP, which is what makes this bench worth having
	bool chipped = false;
	for (const lab::a11y::Element &e : ui->elements()) {
		chipped = chipped || e.name == "goals:unhurt";
	}
	CHECK_MESSAGE(chipped, "a goal of the person's own did not reach the strip, so this bench tests nothing of the chip");
	float px = 960.0f, py = 540.0f, ix = 0.0f, iy = 0.0f;
	REQUIRE(ui->locate("item:hot", ix, iy));
	walk(*ui, px, py, ix, iy);
	click(*ui, ix, iy); // the hot beaker, bare-handed, and kept in hand
	for (int f = 0; f < 120; ++f) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE_MESSAGE(lost_of("unhurt"), "the hands never fell past 0.99, so the rest proves nothing");
	CHECK_MESSAGE(lost_of("unhurt_between"), "a `between` goal kept no worst: the spoils mend took the symptom for the cause");
	// MID-CARRY, NOTHING OF IT ANYWHERE: this is the hole the review found, on the one bench that can show it
	CHECK_FALSE_MESSAGE(says("lost"), "the chip said \"lost\" with the hot beaker still in hand");
	CHECK_FALSE_MESSAGE(says("Something reached your"), "the reason was drawn mid-carry");
	for (const lab::a11y::Element &e : ui->elements()) {
		CHECK_FALSE_MESSAGE(e.value.find("lost") == 0, "the tree read the verdict mid-carry: " << e.name);
	}
	float mx = 0.0f, my = 0.0f;
	REQUIRE(ui->locate("item:spot_c", mx, my));
	walk(*ui, px, py, mx, my, 50);
	click(*ui, mx, my); // set down: the hand is empty, and now all of it shows
	for (int f = 0; f < 60; ++f) {
		ui->frame(1.0 / 60.0);
	}
	// NOT a search for "lost" anywhere in the frame: 2a's own three vessel labels say it too, so that would pass with
	// the chip drawing nothing at all. The chip is read through the tree, by its own name, below.
	CHECK_MESSAGE(says("Something reached your hands"), "the reason is not drawn once the hand is empty");
	bool heard = false;
	for (const lab::a11y::Element &e : ui->elements()) {
		heard = heard || (e.name == "goals:unhurt" && e.value.find("lost") != std::string::npos);
	}
	CHECK_MESSAGE(heard, "the chip is not heard as lost in the tree");
}

// (Stage 1644) HOW STRONGLY IT IS DRAWN, every frame, which is Watch's instrument kept as a test: the drawn ALPHA each
// frame, not whether the words are there. A step of more than 0.12 in one frame is a thing that appeared or vanished.
//
// WHAT IT CATCHES, measured by taking each mend out and running it on a runner:
//   - THE CORNER CARD'S FADE, which four earlier tests of mine could not hold and which this one missed twice before
//     it was pointed at the right thing. Without it: "the reason went 1 to 0 in one frame" at taking it again.
//   - the chip's crossfade (Watch's mark: a second "lost" in ink at full strength beside the red one at a set-down),
//     by the opacity of the chip's own state word "open", which is what the `1 - c.lost` factor fades. THIS ONE IS
//     REASONED AND NOT MEASURED, said plainly (found in review: I had written that a run was "owed below", and no
//     such run exists in this file or the TDD). By reading, taking the factor out would cut "open" from full to
//     nothing in the frame `c.lost` reaches 1, which rule 1 would catch; nobody has run it. I HAD WRITTEN that taking the
//     factor out failed with "the word lost went 0 to 1 in one frame", here and in the TDD and the CHANGELOG. The
//     reviewer showed it could not: the faded word is `goal_state(g, false)`, which reads "open" on this bench, and
//     the reading watched the text "lost" alone. Of the counterfactual runs I kept, none holds the line I quoted.
//   - with everything mended it passes, both drawn at full strength, no step over 0.12.
//
// WHY IT MISSED THE CARD TWICE, since that is the lesson and not the mend: first my own walk and click left frames
// unobserved, so a fade crossing them read as a jump and the case failed on the mended tree as well. Then, with that
// put right, it passed with the mend REMOVED -- because the beaker's place was looked up once, before the first
// pick-up, and the second "pick-up" clicked the bare bench where it used to stand. The hand stayed empty and the card
// never had to fade at all. I explained that pass with a story about the lab's step outliving the fade; the story was
// wrong (the alpha only starts falling once the line is empty, ui_goal_strip.cpp:197-200), and Watch read the real
// reason off the code. Hence the two checks at the end that the hand really did take it up again.
TEST_CASE("at a person's pace: nothing of a lost goal appears or vanishes in one frame (Stage 1644)") {
	const nlohmann::json puzzle = nlohmann::json::parse(pupil::read("data/puzzles/carry_safely.json"));
	nlohmann::json mine = puzzle;
	mine["goals"].push_back(nlohmann::json{ { "id", "unhurt" }, { "name", "nothing reached your hands" }, { "slot", 4 },
		{ "terms", nlohmann::json::array({ nlohmann::json{ { "quantity", nlohmann::json{ { "what", "hands" }, { "measure", "of itself" } } },
			{ "compare", "at_least" }, { "value", 0.99 } } }) } });
	std::string why;
	std::unique_ptr<lab::Ui> shown_ui = lab::Ui::open(mine.dump(), why);
	REQUIRE_MESSAGE(shown_ui != nullptr, why);
	lab::Ui &ui = *shown_ui;
	// what is drawn of the two things this stage puts on the screen, 0 to 1: the chip's word and the corner's reason
	float was_word = -1.0f, was_reason = -1.0f, most_word = 0.0f, most_reason = 0.0f, was_label = 0.0f;
	// (found in review) AND THE CHIP'S STATE WORD, the one the loss fades OUT. Watching "lost" alone held `with_loss`
	// and nothing else: the chip's `1 - c.lost` factor fades the word `goal_state(g, false)`, which reads "open" on
	// this bench, so no reading of "lost" could ever catch it. I had claimed in the comment here, in the TDD's table
	// and in the CHANGELOG that taking that factor out failed this test; the reviewer showed it could not, and of the
	// counterfactual runs I kept, none holds the line I quoted. The claim was mine and it was unchecked.
	int jumps = 0;
	const auto look = [&](const char *phase) {
		float word = 0.0f, reason = 0.0f, label = 0.0f;
		const lab::DrawList &d = ui.draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type != lab::DrawCommand::Text) {
				continue;
			}
			const std::string s(d.text.data() + c.first, static_cast<size_t>(c.count));
			const float a = static_cast<float>(c.color & 0xffu) / 255.0f;
			// the strip stands in the room's top-left corner (goal_strip_y() is 76) and the bench's own labels are
			// down at the vessels, so a word above 200 is the chip's. 2a's three vessel labels draw "lost" as well,
			// and without this the reading was the strongest "lost" ANYWHERE in the frame -- the reviewer's point.
			const bool of_chip = c.y < 200.0f;
			if (s == "lost" && of_chip) {
				word = std::max(word, a);
			}
			if (s == "lost" && !of_chip) { // (Stage 1772) a bench label's own word, outside the strip: held to its own ease
				label = std::max(label, a);
			}
			if (s.find("omething reached") != std::string::npos) {
				reason = std::max(reason, a);
			}
		}
		if (was_word >= 0.0f && std::fabs(word - was_word) > 0.12f) {
			++jumps;
			MESSAGE("JUMP (" << std::string(phase) << "): the word \"lost\" went " << was_word << " to " << word << " in one frame");
		}
		if (was_reason >= 0.0f && std::fabs(reason - was_reason) > 0.12f) {
			++jumps;
			MESSAGE("JUMP (" << std::string(phase) << "): the reason went " << was_reason << " to " << reason << " in one frame");
		}
		// (Stage 1772) a label's word takes its row's shares (Stage 1772), eased at dt / 0.25 = 0.067 a frame; the limit 0.14 holds the old own ease (dt / 0.15 = 0.111) as well, and from nothing its first frame is one step at most
		if (std::fabs(label - was_label) > 0.14f) {
			++jumps;
			MESSAGE("JUMP (" << std::string(phase) << "): a label's word \"lost\" went " << was_label << " to " << label << " in one frame");
		}
		was_label = label;
		was_word = word;
		was_reason = reason;
		most_word = std::max(most_word, word);
		most_reason = std::max(most_reason, reason);
	};
	// EVERY FRAME IS LOOKED AT, including the ones a walk and a click run. The file's own walk() and click() step the
	// lab themselves, so using them here left frames unobserved -- and a fade crossing those frames then read as a
	// jump. The test failed on the mended tip as well as on the counterfactual, which is how I know: Watch's own play
	// of this bench was clean, and their reader looked at every frame. The fault was in my hand, not in the game.
	float px = 0.0f, py = 0.0f, ix = 0.0f, iy = 0.0f;
	const auto step = [&](const char *phase) {
		ui.frame(1.0 / 60.0);
		look(phase);
	};
	const auto walk_seen = [&](float x, float y, int frames, const char *phase) {
		for (int f = 1; f <= frames; ++f) {
			const float s = static_cast<float>(f) / static_cast<float>(frames);
			ui.pointer(px + (x - px) * s, py + (y - py) * s, false);
			step(phase);
		}
		px = x;
		py = y;
	};
	const auto click_seen = [&](float x, float y, const char *phase) {
		ui.pointer(x, y, true);
		step(phase);
		ui.pointer(x, y, false);
		step(phase);
	};
	for (int f = 0; f < 30; ++f) {
		step("before");
	}
	REQUIRE(ui.locate("item:hot", ix, iy));
	walk_seen(ix, iy, 24, "reaching for it");
	click_seen(ix, iy, "taking it"); // the hot beaker bare-handed: the goal is lost, and nothing may show while carried
	for (int f = 0; f < 120; ++f) {
		step("carried");
	}
	float mx = 0.0f, my = 0.0f;
	REQUIRE(ui.locate("item:spot_c", mx, my));
	walk_seen(mx, my, 50, "carrying it over");
	click_seen(mx, my, "setting it down"); // all of it comes in, and must come in by fading
	for (int f = 0; f < 90; ++f) {
		step("set down");
	}
	// pick it up again: the fade the other way, which is the mend that had no test. ITS PLACE IS LOOKED UP AGAIN --
	// the beaker now stands on spot_c, and walking to where it used to stand clicked bare bench, so the hand stayed
	// empty and the card never had to fade at all. That is why the counterfactual passed, and Watch read it off the
	// code while I was busy explaining it with a wrong story about the lab's step.
	REQUIRE(ui.locate("item:hot", ix, iy));
	walk_seen(ix, iy, 30, "reaching again");
	click_seen(ix, iy, "taking it again");
	for (int f = 0; f < 90; ++f) {
		step("picked up again");
	}
	MESSAGE("the strongest each was drawn: the word " << most_word << ", the reason " << most_reason << "; jumps " << jumps);
	// and a run where neither was ever drawn would pass every check above it
	CHECK_MESSAGE(most_word > 0.9f, "the chip's word was never drawn at full strength: this run proves nothing");
	// (Stage 1722: a row tells its state by its bar and its box, not by the word "open": the box's crossfade is held by the "pill" case below, whose box reading takes its strongest alpha and counts its jumps)
	CHECK_MESSAGE(most_reason > 0.9f, "the reason was never drawn at full strength: this run proves nothing");
	CHECK_MESSAGE(jumps == 0, jumps << " things appeared or vanished in a single frame (SM1: nothing on the bench changes at once)");
	// and the hand really did take it up again at the end: both are gone from the screen. Without this a pick-up that
	// grasped nothing leaves everything standing and the whole case passes, which is exactly what it did.
	CHECK_MESSAGE(was_reason < 0.05f, "the reason is still drawn with the beaker in hand: the pick-up took nothing");
	CHECK_MESSAGE(was_word < 0.05f, "the chip still says lost with the beaker in hand: the pick-up took nothing");
}

// THE RESET, which this stage left carrying the last bench's loss (found in review, and a fault of mine that only this
// round could have: the card's words are REMEMBERED now, in `goal_lost_said`, so that they can outlive the line while
// the fade runs. The frame a bench opens takes its own branch of ease_goal_strip and returns before the card's easing,
// so the remembered words and the alpha stood -- and a player obeying the card's own "Start the puzzle again" met the
// old loss on the fresh bench, fading away over half a second. Before the words were remembered the empty line hid it,
// which is why no earlier stage shows it.) The reviewer named the branch; this plays it.
TEST_CASE("at a person's pace: a bench opened again carries nothing of the last one's loss (Stage 1644)") {
	std::string why;
	const nlohmann::json puzzle = nlohmann::json::parse(pupil::read("data/puzzles/carry_safely.json"));
	std::unique_ptr<lab::Ui> shown_ui = lab::Ui::open(puzzle.dump(), why);
	REQUIRE_MESSAGE(shown_ui != nullptr, why);
	lab::Ui &ui = *shown_ui;
	ui.frame(1.0 / 60.0);

	const auto card_alpha = [&]() {
		float most = 0.0f;
		const lab::DrawList &d = ui.draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type != lab::DrawCommand::Text) {
				continue;
			}
			const std::string s(d.text.data() + c.first, static_cast<size_t>(c.count));
			if (s.find("omething reached") != std::string::npos) {
				most = std::max(most, static_cast<float>(c.color & 0xffu) / 255.0f);
			}
		}
		return most;
	};

	// LOSE IT: the hot beaker in a bare hand, which is what this puzzle asks nobody to do -- and then SET IT DOWN,
	// since nothing of a loss is shown while the thing is carried (`lost_shown()`), so the card appears at the
	// set-down and not at the pick-up. My first version of this case waited 240 frames with the beaker still in hand
	// and failed on "the goal was never lost", which is the case telling me the truth about the screen.
	// through the file's own walk and click: a press where the pointer has not walked takes nothing, which my own
	// two-frame click found out the hard way, twice (the hand follows the pointer over frames, it does not teleport)
	float px = 960.0f, py = 540.0f;
	float ix = 0.0f, iy = 0.0f;
	REQUIRE(ui.locate("item:hot", ix, iy));
	walk(ui, px, py, ix, iy);
	click(ui, ix, iy);
	float mx = 0.0f, my = 0.0f;
	REQUIRE(ui.locate("item:spot_c", mx, my));
	walk(ui, px, py, mx, my, 50);
	click(ui, mx, my);
	bool told = false;
	for (int f = 0; f < 240 && !told; ++f) {
		ui.frame(1.0 / 60.0);
		told = card_alpha() > 0.9f;
	}
	REQUIRE_MESSAGE(told, "the goal was never lost, so a reset proves nothing");

	// AND START AGAIN, as the card itself tells the player to. The reset button is not on the screen until the
	// clock's menu card is out (Stage 779), so its pill is hovered first -- the same thing Stage 1663's own reset
	// case had to learn an hour ago, which is twice I have written a case that looked for a button in a shut panel.
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(ui.locate("booknote:clock", cx, cy));
	ui.pointer(cx, cy, false);
	for (int f = 0; f < 30; ++f) {
		ui.frame(1.0 / 60.0);
	}
	float rx = 0.0f, ry = 0.0f;
	REQUIRE(ui.locate("reset", rx, ry));
	ui.pointer(rx, ry, true);
	ui.frame(1.0 / 60.0);
	ui.pointer(rx, ry, false);
	ui.frame(1.0 / 60.0);
	CHECK_MESSAGE(card_alpha() < 0.05f, "the fresh bench opened with the last one's loss still on it, at " << card_alpha());
	float worst = 0.0f;
	for (int f = 0; f < 120; ++f) {
		ui.frame(1.0 / 60.0);
		worst = std::max(worst, card_alpha());
	}
	CHECK_MESSAGE(worst < 0.05f, "the old card came back on the fresh bench over the next two seconds, at " << worst);
}

// A PUZZLE SOLVED IS NOT UNSOLVED BY A BURN (Stage 1644, found in review twice). The player solves 2a in gloves,
// takes the gloves off and lifts the hot beaker: their hand is scalded, the safety goal falls and is said to have
// fallen -- but they are NOT told to start the puzzle again, because they have already done the puzzle.
//
// The first round of this read the goals as they stood at the fall, and the reviewer showed that can never be true:
// lifting the beaker takes it off its mark in the SAME command that scalds the hand, so `hot_on_c` is already unmet
// when the loss is worded. The mend is a latch, `solved_once`, set at any detection where every game goal is met and
// never cleared. This case plays exactly the path the reviewer named, and it is the counterfactual too: with the
// latch read as the goals again, the lift's words carry "Start the puzzle again." and the case fails.
TEST_CASE("puzzle 2a: a puzzle solved in gloves, then a bare hand on the hot beaker: the loss is said, and no start again (Stage 1644)") {
	auto ui = opened();
	float px = 960.0f, py = 540.0f, gx = 0.0f, gy = 0.0f;
	wear_the_gear(*ui, px, py);
	const struct { const char *item, *mark; } trips[] = { { "empty", "spot_a" }, { "acid", "spot_b" }, { "hot", "spot_c" } };
	for (const auto &t : trips) {
		float ix = 0.0f, iy = 0.0f, mx = 0.0f, my = 0.0f;
		REQUIRE(ui->locate(std::string("item:") + t.item, ix, iy));
		REQUIRE(ui->locate(std::string("item:") + t.mark, mx, my));
		walk(*ui, px, py, ix, iy);
		click(*ui, ix, iy);
		walk(*ui, px, py, mx, my, 50);
		click(*ui, mx, my);
		ui->frame(1.0 / 60.0);
	}
	for (int f = 0; f < 200; ++f) { // (their 2 s: the goals are met and the puzzle is solved)
		ui->frame(1.0 / 60.0);
	}
	for (const lab::Goal &g : ui->lab().view().goals) {
		REQUIRE_MESSAGE(g.met, "the puzzle was not solved first: " << g.name);
	}
	// the gloves come off, and the hot beaker is lifted bare-handed
	REQUIRE(ui->locate("gear:gloves", gx, gy));
	walk(*ui, px, py, gx, gy);
	click(*ui, gx, gy);
	REQUIRE(element(*ui, "gear:gloves")->value != "worn");
	float hx = 0.0f, hy = 0.0f;
	REQUIRE(ui->locate("item:hot", hx, hy));
	walk(*ui, px, py, hx, hy);
	click(*ui, hx, hy); // picked up bare-handed: the heat goes into the hand
	for (int f = 0; f < 400; ++f) {
		ui->frame(1.0 / 60.0);
	}
	// the loss happened, and it is worded
	std::string says;
	bool lost = false;
	for (const lab::Goal &g : ui->lab().view().goals) {
		if (g.lost) {
			lost = true;
			if (!g.lost_says.empty()) {
				says = g.lost_says;
			}
		}
	}
	std::string noticed;
	for (const lab::Notice &n : ui->lab().view().notices) {
		if (n.says.find("reached your") != std::string::npos) {
			noticed = n.says;
		}
	}
	MESSAGE("after the burn: lost=" << lost << ", the goal says [" << says << "], the notice says [" << noticed << "]");
	CHECK_MESSAGE(lost, "a bare hand on the 82 C beaker did not lose the goal, so this case proves nothing");
	CHECK_MESSAGE(!says.empty(), "the lost goal said nothing at all");
	CHECK_MESSAGE(says.find("reached your") != std::string::npos, "the loss is still said: " << says);
	CHECK_MESSAGE(says.find("Start the puzzle again") == std::string::npos,
			  "a player who solved the puzzle was told to start it again: " << says);
	CHECK_MESSAGE(noticed.find("Start the puzzle again") == std::string::npos,
			  "the notice told a player who solved the puzzle to start it again: " << noticed);
}

// THE GOALS PILL, which this round gave a red cross and a red name and no easing at all (Stage 1644, found in review:
// "the pill's ring turns to a red cross and its name from INK to BAD in one frame at a set-down, and back in one frame
// at every pick-up"). The chips were eased for the same toggle and the pill was not, and the one-frame case above never
// looked at it. The mend is one eased share per goal id, `goal_lost_eased`, which the chip, the Storage slot and the
// pill all read; this case watches the row's box through a loss and a pick-up, frame by frame.
//
// (Stage 1722: the pill is a row's box now.) The row's 14 px box takes its lost mark by an alpha, which this case reads
// frame by frame (the name stays in INK; the box is what crossfades).
TEST_CASE("at a person's pace: the goal row's box eases its lost mark (the case that holds the box's crossfade; formerly the pill), and never crosses in one frame (Stage 1644)") {
	const nlohmann::json puzzle = nlohmann::json::parse(pupil::read("data/puzzles/carry_safely.json"));
	std::string why;
	std::unique_ptr<lab::Ui> shown_ui = lab::Ui::open(puzzle.dump(), why);
	REQUIRE_MESSAGE(shown_ui != nullptr, why);
	lab::Ui &ui = *shown_ui;
	float was_red = -1.0f, most_red = 0.0f, least_red = 1.0f;
	int jumps = 0, between = 0; // between: frames where the mark was part way, which a one-frame switch never has
	// THE READING IS THE CROSS'S OWN ALPHA, which IS the eased share: the cross is drawn `faded(BAD, lost)`, so its
	// opacity runs 0 to 1 as the share does. The name's colour was tried first and it cannot be read as a share --
	// `mix(INK, BAD, 1)` is BAD, whose own (red - blue) is 0.588, so a full cross read 0.588 and no threshold near 1
	// could ever pass. (The pill's goals are the STORAGE SLOTS' goals: 2a's safety goal carries an `item`, so
	// `strip_goals` leaves it out and no chip draws it at all -- the pill and Storage are all a player has of it,
	// which is why the pill's one-frame cross mattered.)
	const auto look = [&](const char *phase) {
		float red = 0.0f;
		const lab::DrawList &d = ui.draw();
		for (const lab::DrawCommand &c : d.commands) {
			// (Stage 1772) the row's tab, 40 x 22, blue open and red lost, the colour mixed by the lost share: how red it is, 0 to 1
			if (c.type != lab::DrawCommand::Rect || c.x > 340.0f || c.y < 70.0f || c.y > 200.0f || c.w < 39.0f || c.w > 41.0f || c.h < 21.0f || c.h > 23.0f) {
				continue;
			}
			const float r = static_cast<float>((c.color >> 24) & 0xffu);
			red = std::max(red, std::clamp((r - 0x1f) / static_cast<float>(0xc0 - 0x1f), 0.0f, 1.0f));
		}
		if (was_red >= 0.0f && std::fabs(red - was_red) > 0.12f) {
			++jumps;
			MESSAGE("JUMP (" << std::string(phase) << "): the row's box went " << was_red << " to " << red << " in one frame");
		}
		if (red > 0.1f && red < 0.9f) {
			++between;
		}
		was_red = red;
		most_red = std::max(most_red, red);
		least_red = std::min(least_red, red);
	};
	float px = 0.0f, py = 0.0f, ix = 0.0f, iy = 0.0f;
	const auto step = [&](const char *phase) {
		ui.frame(1.0 / 60.0);
		look(phase);
	};
	const auto walk_seen = [&](float x, float y, int frames, const char *phase) {
		for (int f = 1; f <= frames; ++f) {
			const float s = static_cast<float>(f) / static_cast<float>(frames);
			ui.pointer(px + (x - px) * s, py + (y - py) * s, false);
			step(phase);
		}
		px = x;
		py = y;
	};
	const auto click_seen = [&](float x, float y, const char *phase) {
		ui.pointer(x, y, true);
		step(phase);
		ui.pointer(x, y, false);
		step(phase);
	};
	for (int f = 0; f < 30; ++f) {
		step("before");
	}
	REQUIRE(ui.locate("item:hot", ix, iy));
	walk_seen(ix, iy, 24, "reaching for it");
	click_seen(ix, iy, "taking it"); // bare-handed: the goal is lost, but nothing of it shows while carried
	for (int f = 0; f < 120; ++f) {
		step("carried");
	}
	float mx = 0.0f, my = 0.0f;
	REQUIRE(ui.locate("item:spot_c", mx, my));
	walk_seen(mx, my, 50, "carrying it over");
	click_seen(mx, my, "setting it down"); // the cross comes in here, and must come in by easing
	for (int f = 0; f < 90; ++f) {
		step("set down");
	}
	REQUIRE(ui.locate("item:hot", ix, iy));
	walk_seen(ix, iy, 30, "reaching again");
	click_seen(ix, iy, "taking it again"); // and goes out again, the same way
	for (int f = 0; f < 90; ++f) {
		step("picked up again");
	}
	MESSAGE("the row box's mark: least " << least_red << ", most " << most_red << ", part-way frames " << between << ", jumps " << jumps);
	CHECK_MESSAGE(most_red > 0.9f, "the row box never showed the loss at all: this run proves nothing");
	CHECK_MESSAGE(least_red < 0.1f, "the row box showed the loss from the first frame: the run never had a before");
	CHECK_MESSAGE(between >= 8, "the row box's mark was never part way (" << between << " frames): it switched, it did not ease");
	CHECK_MESSAGE(jumps == 0, jumps << " one-frame changes in the goals row box (SM1: nothing on the bench changes at once)");
	CHECK_MESSAGE(was_red < 0.1f, "the row box still says lost with the beaker in hand: the pick-up took nothing");
}

// STORAGE'S SLOTS AND THE CORNER CARD WITH STORAGE OPEN (Stage 1644, found in review: "not the slot's lost and red now,
// nor the card's fade when Storage opens with no chips"; the comment at ui_goal_strip.cpp claimed a gap this round
// closed, and no test ever opened Storage). A lost goal's slot says "lost", not "open" or "not met", and the corner
// card saying why fades away with the strip as Storage comes over it.
TEST_CASE("at a person's pace: with Storage open a lost slot says lost, and the corner card fades away (Stage 1644)") {
	const nlohmann::json puzzle = nlohmann::json::parse(pupil::read("native/tests/data/carry_safely_main_1799.json"));
	std::string why;
	std::unique_ptr<lab::Ui> shown_ui = lab::Ui::open(puzzle.dump(), why);
	REQUIRE_MESSAGE(shown_ui != nullptr, why);
	lab::Ui &ui = *shown_ui;
	// the loss first: the hot beaker lifted bare-handed and set down again, so the loss is shown and not mid-carry
	float px = 960.0f, py = 540.0f, ix = 0.0f, iy = 0.0f, mx = 0.0f, my = 0.0f;
	REQUIRE(ui.locate("item:hot", ix, iy));
	walk(ui, px, py, ix, iy);
	click(ui, ix, iy);
	for (int f = 0; f < 120; ++f) {
		ui.frame(1.0 / 60.0);
	}
	REQUIRE(ui.locate("item:spot_c", mx, my));
	walk(ui, px, py, mx, my, 50);
	click(ui, mx, my);
	for (int f = 0; f < 90; ++f) {
		ui.frame(1.0 / 60.0);
	}
	const auto words = [&](float below, float above) {
		std::vector<std::pair<std::string, float>> out;
		const lab::DrawList &d = ui.draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && c.y > below && c.y < above) {
				out.emplace_back(std::string(d.text.data() + c.first, static_cast<size_t>(c.count)),
						static_cast<float>(c.color & 0xffu) / 255.0f);
			}
		}
		return out;
	};
	const auto reason_alpha = [&]() {
		float a = 0.0f;
		for (const auto &[s, share] : words(0.0f, 2000.0f)) {
			if (s.find("omething reached") != std::string::npos) {
				a = std::max(a, share);
			}
		}
		return a;
	};
	REQUIRE_MESSAGE(reason_alpha() > 0.9f, "the corner card was not up before Storage opened: this case proves nothing");
	// Storage opens: its booknote, pressed
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui.locate("booknote:storage", bx, by));
	walk(ui, px, py, bx, by);
	ui.pointer(bx, by, true);
	ui.frame(1.0 / 60.0);
	ui.pointer(bx, by, false);
	// (Stage 1698) the slot's "lost" word, frame by frame over the first 0.5 s: it eases in over a quarter second, and
	// where its word is not drawn at all by the 0.25 s the case says so
	const auto lost_alpha = [&]() {
		float a = 0.0f;
		for (const auto &[s, share] : words(0.0f, 2000.0f)) {
			if (s == "lost") {
				a = std::max(a, share);
			}
		}
		return a;
	};
	float lost_was = lost_alpha(), lost_worst = 0.0f, lost_most = lost_was;
	float was = reason_alpha();
	int jumps = 0;
	for (int f = 0; f < 90; ++f) {
		ui.frame(1.0 / 60.0);
		const float lost_now = lost_alpha();
		lost_worst = std::max(lost_worst, std::fabs(lost_now - lost_was));
		lost_most = std::max(lost_most, lost_now);
		lost_was = lost_now;
		const float now = reason_alpha();
		if (std::fabs(now - was) > 0.12f) {
			++jumps;
			MESSAGE("JUMP: the corner card went " << was << " to " << now << " in one frame as Storage opened");
		}
		was = now;
	}
	// the slot's own word, among Storage's cards: "lost", and never "open" or "not met" of a goal that cannot be met
	bool said_lost = false, said_open = false;
	for (const auto &[s, share] : words(0.0f, 2000.0f)) {
		said_lost = said_lost || s == "lost";
		said_open = said_open || s == "open";
	}
	MESSAGE("with Storage open: the card at " << was << ", lost=" << said_lost << ", open=" << said_open << ", jumps " << jumps);
	CHECK_MESSAGE(lost_worst <= 0.2f, "the slot's lost word changed by " << lost_worst << " of 1 in one frame (SM1): it is to ease over a quarter second");
	CHECK_MESSAGE(said_lost, "no slot said lost with Storage open: the drawer did not open, or the slot kept its old word");
	CHECK_MESSAGE(!said_open, "a slot still says open of a goal that can never be met again");
	CHECK_MESSAGE(was < 0.05f, "the corner card still stands at " << was << " with Storage open over it");
	CHECK_MESSAGE(jumps == 0, jumps << " one-frame changes in the corner card as Storage opened (SM1)");
}

// A LOST GOAL'S BAR, which this stage's `goal_way` mend holds empty and which I twice said could not be tested
// (Stage 1644, found in review: "2a plus a slot-only goal, with card values hidden and a vessel handed in, should show
// the segments"). My six earlier runs read no chip at all and I blamed the spoilt card's fade -- but 2a declares no
// spoils, `spoil_shown()` reads only a bench's declared spoils, and this stage's own one-frame case needs the chip's
// words at full strength. The reviewer was right: the chip is there, and the reading is its bar.
//
// The bench is 2a with a slot-only safety goal, which `strip_goals` keeps (no `item`) and so draws a chip for. The
// goal is lost by a bare hand on the hot beaker; then a vessel is handed into its slot and the bars heal, past what the term asks (about 255 s of the lab's clock, `breath.json`, read by the loop below). The
// bar's row is read by counting the rectangles drawn in it: a track for each term always, and a fill over it only
// where that term's share is above nothing. Without the mend `goal_way` reads the healed bar and fills again, against
// the card's own "Waiting does not take it back".
TEST_CASE("at a person's pace: a lost goal's bar stays empty while its bars heal (Stage 1644)") {
	nlohmann::json mine = nlohmann::json::parse(pupil::read("data/puzzles/carry_safely.json"));
	// (Stage 1644, found in the second review) THREE things this case lacked, each of which made it pass with the mend
	// taken out: card values hidden, so `goal_counted` takes the by-terms path at all; a vessel handed into the slot,
	// without which `goal_way` reads no term and counts none met; and the hands healed past the 0.99 the term asks, so
	// that the present readings DO meet it and an unmended `goal_way` has something to fill the bar with.
	mine["limits"] = nlohmann::json{ { "card_values", false } };
	mine["goals"].push_back(nlohmann::json{ { "id", "unhurt" }, { "name", "nothing reached your hands" }, { "slot", 4 },
		{ "terms", nlohmann::json::array({ nlohmann::json{ { "quantity", nlohmann::json{ { "what", "hands" } } },
			{ "compare", "at_least" }, { "value", 0.99 } } }) } });
	std::string why;
	std::unique_ptr<lab::Ui> shown_ui = lab::Ui::open(mine.dump(), why);
	REQUIRE_MESSAGE(shown_ui != nullptr, why);
	lab::Ui &ui = *shown_ui;
	// the bar's row of the chip: rectangles drawn between the strip's rows, counted. The strip stands at the top left
	// and each chip is 56 tall, so a window of the whole strip is enough: what matters is the count before and after.
	const auto bars = [&]() {
		int n = 0;
		const lab::DrawList &d = ui.draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Rect && c.x < 260.0f && c.y > 76.0f && c.y < 400.0f && c.h < 12.0f) {
				++n;
			}
		}
		return n;
	};
	const auto says = [&](const char *word) {
		const lab::DrawList &d = ui.draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && c.y < 400.0f && c.x < 364.0f
					&& std::string(d.text.data() + c.first, static_cast<size_t>(c.count)) == word) {
				return static_cast<float>(c.color & 0xffu) / 255.0f;
			}
		}
		return 0.0f;
	};
	float px = 960.0f, py = 540.0f, ix = 0.0f, iy = 0.0f, mx = 0.0f, my = 0.0f;
	for (int f = 0; f < 30; ++f) {
		ui.frame(1.0 / 60.0);
	}
	const int before = bars();
	REQUIRE_MESSAGE(before > 0, "no chip was drawn at all before the loss: this case proves nothing");
	// the hot beaker, bare-handed, and set down again so the loss may be shown
	REQUIRE(ui.locate("item:hot", ix, iy));
	walk(ui, px, py, ix, iy);
	click(ui, ix, iy);
	for (int f = 0; f < 120; ++f) {
		ui.frame(1.0 / 60.0);
	}
	REQUIRE(ui.locate("item:spot_c", mx, my));
	walk(ui, px, py, mx, my, 50);
	click(ui, mx, my);
	// the vessel handed into the slot: with the slot empty `goal_way` reads no term at all and counts none met, so the
	// bar is empty whatever the mend does, which is how this case passed without it.
	std::string why_in;
	REQUIRE_MESSAGE(ui.lab().command(R"({"do": "submit", "item": "empty", "slot": 4})", why_in), why_in);
	// and the hands healed PAST what the term asks (1/600 a second, data/breath.json), waited for by the reading
	// itself rather than a guessed count of frames. The bar is read from the lab, not from the screen.
	int healing = 0;
	for (; healing < 60 * 60 * 20 && ui.lab().view().hands < 0.995; ++healing) {
		ui.frame(1.0 / 60.0);
	}
	const double healed = ui.lab().view().hands;
	REQUIRE_MESSAGE(healed >= 0.995, "the hands never healed past what the goal asks: " << healed << " after "
										<< healing / 60 << " s, so an unmended goal_way would have nothing to fill with");
	// `view()` HANDS BACK A VALUE: a pointer into the vector a range-for bound would dangle the moment the loop ended,
	// and reading it gave `lost=false, progress=0` of a goal the screen was drawing as lost in the same frame.
	const std::vector<lab::Goal> goals_now = ui.lab().view().goals;
	const auto found = std::find_if(goals_now.begin(), goals_now.end(), [](const lab::Goal &g) { return g.id == "unhurt"; });
	REQUIRE_MESSAGE(found != goals_now.end(), "the slot-only goal is not on the bench");
	const lab::Goal *lost = &*found;
	const int after = bars();
	MESSAGE("the slot-only goal: lost=" << lost->lost << ", progress=" << lost->progress << ", hands " << healed
					 << " after " << healing / 60 << " s of healing; bar rectangles " << before << " before, " << after
					 << " after; the chip says lost at " << says("lost"));
	// what the term itself now reads, so the counterfactual is named in the record and not only in the TDD: this term
	// IS met by the present reading, and only `goal_way`'s own `g.lost` branch keeps it out of the bar.
	REQUIRE_MESSAGE(found->terms.size() == 1, "the slot-only goal lost its term");
	CHECK_MESSAGE(lost->lost, "a bare hand on the 82 C beaker did not lose the slot-only goal");
	CHECK_MESSAGE(lost->progress == 0.0, "the lab still gives a lost goal progress: " << lost->progress);
	CHECK_MESSAGE(says("lost") > 0.9f, "the chip never said lost: the strip was not drawn, and the bar below proves nothing");
	CHECK_MESSAGE(after <= before, "the lost goal's bar filled again as the hands healed: " << before << " rectangles to " << after);
}

// (Stage 1713, the user 2026-12-28: "the puzzle doesn't say anywhere to put on my gear") The first goal asks the gear on, and the
// screen points at each piece it asks until it is on: a goal that reads what is worn (`worn`), a ring on what a goal asks.
TEST_CASE("puzzle 2a: the first goal is to put on the gloves, coat and goggles, each piece pointed at until it is on (Stage 1713)") {
	auto ui = opened();
	const auto goal = [&](const char *id) {
		for (const lab::Goal &g : ui->lab().view().goals) {
			if (g.id == id) {
				return g;
			}
		}
		FAIL("no goal " << id);
		return lab::Goal{};
	};
	CHECK(ui->lab().view().goals.front().id == "gear_on"); // the first of the list
	CHECK(goal("gear_on").name == "gloves, coat and goggles on");
	CHECK_FALSE(goal("gear_on").met);
	for (const char *piece : { "gloves", "lab_coat", "goggles" }) {
		CHECK(element(*ui, std::string("gear:") + piece)->value == "not worn, a goal asks it");
	}
	CHECK(element(*ui, "gear:gas_mask")->value == "not worn"); // no goal asks the mask
	float px = 960.0f, py = 540.0f;
	for (const char *piece : { "gloves", "lab_coat", "goggles" }) {
		CHECK_FALSE(goal("gear_on").met);
		float gx = 0.0f, gy = 0.0f;
		REQUIRE(ui->locate(std::string("gear:") + piece, gx, gy));
		walk(*ui, px, py, gx, gy);
		click(*ui, gx, gy);
		ui->frame(1.0 / 60.0);
		CHECK(element(*ui, std::string("gear:") + piece)->value == "worn"); // pointed at no more
	}
	CHECK(goal("gear_on").met);
	// taken off again: unmet, and pointed at again
	float gx = 0.0f, gy = 0.0f;
	REQUIRE(ui->locate("gear:goggles", gx, gy));
	walk(*ui, px, py, gx, gy);
	click(*ui, gx, gy);
	ui->frame(1.0 / 60.0);
	CHECK_FALSE(goal("gear_on").met);
	CHECK(element(*ui, "gear:goggles")->value == "not worn, a goal asks it");
}

namespace {

// what a person can read: drawn text, inside the screen, at half strength or more, in the order drawn
std::string readable(lab::Ui &ui) {
	const lab::DrawList &d = ui.draw();
	std::string all;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type != lab::DrawCommand::Text || (c.color & 0xffu) < 0x80u || c.x < 0.0f || c.y < 0.0f || c.y > 1080.0f || c.x + 0.5f * c.h * static_cast<float>(c.count) > 1920.0f) {
			continue;
		}
		all.append(d.text.data() + c.first, static_cast<size_t>(c.count));
		all += " | ";
	}
	return all;
}

} // namespace

// (Stage 1713, Judge 2026-12-28) the gear goal is the FIRST of the top bar's goals with the others, and has no chip of its own
// (its press would open Storage, where a goal of the person has no place)
TEST_CASE("puzzle 2a: the top bar's first goal is the gear, and a goal of the person is a row with no slot to open (Stage 1713, Stage 1722)") {
	auto ui = opened();
	const std::string all = readable(*ui);
	const size_t gear = all.find("gloves, coat, goggles on"), beaker = gear == std::string::npos ? gear : all.find("| empty beaker on A", gear); // (Stage 1722: the row's label; Stage 1772: the bench's own label of it is drawn first, so the row's is the one after the gear's)
	REQUIRE(gear != std::string::npos);
	REQUIRE(beaker != std::string::npos);
	CHECK_MESSAGE(gear < beaker, "the gear goal is not the bar's first: " << all.substr(0, 300));
	// (Stage 1799: the look is MEANT to change: the gear goal's plate stands under the bars' panel, pointing at them, besides its row: twice, not three times)
	const size_t again = all.find("gloves, coat, goggles on", gear + 1);
	CHECK_MESSAGE((again == std::string::npos || all.find("gloves, coat, goggles on", again + 1) == std::string::npos), "the gear goal is drawn three times: a row and the plate under the panel, no more");
	REQUIRE(element(*ui, "goals:gear_on"));
	CHECK_FALSE(element(*ui, "goals:gear_on")->value.starts_with("0 %")); // (a goal of the person has no vessel to read a share from: open or met alone; review of 1722)
	CHECK(all.find("gloves, coat and goggles on") == std::string::npos); // (the old pill's full name is not drawn)
	CHECK(element(*ui, "goals:gear_on")); // (Stage 1722: a goal of the person is a row of the goal list, with no slot to open)
}

// (Stage 1713, Judge) the words about the person's gear are read with every panel shut: lift the acid bare-handed, then the
// lift's words are on the screen whole; put it down and the put-down's are
TEST_CASE("puzzle 2a: lifting the acid bare-handed says what is missing on the screen, whole, every panel shut (Stage 1713)") {
	auto ui = opened();
	CHECK(readable(*ui).find("You lifted") == std::string::npos);
	float px = 960.0f, py = 540.0f, ix = 0.0f, iy = 0.0f, mx = 0.0f, my = 0.0f;
	REQUIRE(ui->locate("item:acid", ix, iy));
	REQUIRE(ui->locate("item:spot_b", mx, my));
	walk(*ui, px, py, ix, iy);
	click(*ui, ix, iy);
	bool whole = false;
	for (int f = 0; f < 90 && !whole; ++f) {
		ui->frame(1.0 / 60.0);
		whole = readable(*ui).find("You lifted \"acid, dangerous\" without: gloves, goggles, lab coat. Holding it asks these worn.") != std::string::npos;
	}
	CHECK_MESSAGE(whole, "the lift's words never stood whole on the screen: " << readable(*ui).substr(0, 400));
	walk(*ui, px, py, mx, my, 50);
	click(*ui, mx, my);
	for (int f = 0; f < 600; ++f) { // the first line eases out, the put-down's eases in after it
		ui->frame(1.0 / 60.0);
		if (readable(*ui).find("While you carried \"acid, dangerous\", worn: nothing; not worn: gloves, goggles, lab coat.") != std::string::npos) {
			return;
		}
	}
	FAIL("the put-down's words never stood whole on the screen: " << readable(*ui).substr(0, 400));
}

// (Stage 1713, review) THE RING ITSELF, drawn: the outline round the gloves' icon (3 px wide, 3 px outside it), its alpha read frame by frame.
// It rises over 0.4 s without one jump above a third of the whole (SM1), stands whole while the gear is off, and falls away over 0.4 s once it is on.
TEST_CASE("puzzle 2a: the ring round an asked piece is drawn, eased in and out frame by frame (Stage 1713)") {
	std::unique_ptr<lab::Ui> ui;
	{
		std::string why;
		ui = lab::Ui::open(pupil::read("data/puzzles/carry_safely.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
	}
	float gx = 0.0f, gy = 0.0f;
	REQUIRE(ui->locate("gear:gloves", gx, gy));
	const auto ring = [&]() { // the alpha of the outline round the gloves' icon, or -1 where none is drawn
		for (const lab::DrawCommand &c : ui->draw().commands) {
			if (c.type == lab::DrawCommand::Outline && c.width == 3.0f && std::fabs(c.x + c.w / 2.0f - gx) < 2.0f && std::fabs(c.y + c.h / 2.0f - gy) < 2.0f) {
				return static_cast<int>(c.color & 0xffu);
			}
		}
		return -1;
	};
	std::vector<int> rise;
	for (int f = 0; f < 60; ++f) {
		ui->frame(1.0 / 60.0);
		rise.push_back(ring());
	}
	CHECK_MESSAGE(rise.front() < 80, "the ring stood at once on the first frames: " << rise.front());
	int biggest = 0;
	for (size_t f = 1; f < rise.size(); ++f) {
		CHECK_MESSAGE(rise[f] >= rise[f - 1], "the ring fell while it should rise, frame " << f);
		biggest = std::max(biggest, rise[f] - std::max(rise[f - 1], 0));
	}
	CHECK_MESSAGE(biggest <= 30, "the ring rose by " << biggest << " of 255 in one frame");
	CHECK_MESSAGE(rise.back() == 255, "the ring never stood whole: " << rise.back());
	float px = 960.0f, py = 540.0f;
	walk(*ui, px, py, gx, gy);
	click(*ui, gx, gy); // the gloves on
	std::vector<int> fall;
	for (int f = 0; f < 40; ++f) {
		ui->frame(1.0 / 60.0);
		fall.push_back(ring());
	}
	CHECK_MESSAGE(fall.front() > 0, "the ring went at once when the gloves went on");
	CHECK_MESSAGE(fall.back() == -1, "the ring still stands with the gloves on: " << fall.back());
	for (size_t f = 1; f < fall.size(); ++f) {
		CHECK_MESSAGE((fall[f] <= fall[f - 1] || fall[f - 1] < 0), "the ring rose while it should fall, frame " << f);
	}
}

namespace {
nlohmann::json worn_goal(const char *id, const char *piece, const char *compare, double value) {
	return nlohmann::json{ { "id", id }, { "name", id },
		{ "terms", nlohmann::json::array({ nlohmann::json{ { "quantity", nlohmann::json{ { "what", "worn" }, { "measure", piece } } },
			{ "compare", compare }, { "value", value } } }) } };
}
} // namespace

// (Stage 1713, review) a goal of the person is general: any number stand, each judged on its own; and a goal asking a piece OFF rings nothing
TEST_CASE("puzzle 2a: two goals of the person stand, each judged alone, and one asking a piece off rings nothing (Stage 1713)") {
	nlohmann::json mine = nlohmann::json::parse(pupil::read("data/puzzles/carry_safely.json"));
	mine["goals"].push_back(worn_goal("coat_on", "lab_coat", "at_least", 1.0));
	mine["goals"].push_back(worn_goal("gloves_off", "gloves", "at_most", 0.0));
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(mine.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why); // (two more slotless goals: the old slot check refused the second)
	for (int f = 0; f < 90; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const lab::LabView v = ui->lab().view();
	int person = 0;
	for (const lab::Goal &g : v.goals) {
		person += g.slot <= 0 && g.item.empty() ? 1 : 0;
	}
	CHECK(person == 4); // (Stage 1799: the gear's, the bars', and these two)
	const auto ringed = [&](const char *piece) {
		float x = 0.0f, y = 0.0f;
		REQUIRE(ui->locate(std::string("gear:") + piece, x, y));
		for (const lab::DrawCommand &c : ui->draw().commands) {
			if (c.type == lab::DrawCommand::Outline && c.width == 3.0f && std::fabs(c.x + c.w / 2.0f - x) < 2.0f && std::fabs(c.y + c.h / 2.0f - y) < 2.0f) {
				return true;
			}
		}
		return false;
	};
	CHECK(ringed("lab_coat"));
	CHECK(ringed("goggles")); // (gear_on's)
	for (const lab::Goal &g : v.goals) { // each judged alone: only gloves_off holds from the start
		CHECK_MESSAGE((g.id == "coat_on" || g.id == "gear_on" || g.id == "gloves_off" ? g.met == (g.id == "gloves_off") : true), g.id << " met = " << g.met);
	}
	// one UNMET goal with two terms: the gloves at most 0 (holds with them off: no ring) and the goggles at least 1 (ring)
	std::unique_ptr<lab::Ui> alone;
	nlohmann::json off = nlohmann::json::parse(pupil::read("data/puzzles/carry_safely.json"));
	off["goals"].erase(off["goals"].begin()); // (gear_on leaves)
	nlohmann::json two = worn_goal("goggles_on_gloves_off", "goggles", "at_least", 1.0);
	two["terms"].push_back(worn_goal("x", "gloves", "at_most", 0.0)["terms"][0]);
	off["goals"].insert(off["goals"].begin(), two);
	alone = lab::Ui::open(off.dump(), why);
	REQUIRE_MESSAGE(alone != nullptr, why);
	for (int f = 0; f < 90; ++f) {
		alone->frame(1.0 / 60.0);
	}
	float gx = 0.0f, gy = 0.0f;
	REQUIRE(alone->locate("gear:gloves", gx, gy));
	bool ring = false;
	for (const lab::DrawCommand &c : alone->draw().commands) {
		ring = ring || (c.type == lab::DrawCommand::Outline && c.width == 3.0f && std::fabs(c.x + c.w / 2.0f - gx) < 2.0f);
	}
	CHECK_FALSE(ring);
	float kx = 0.0f, ky = 0.0f;
	REQUIRE(alone->locate("gear:goggles", kx, ky));
	bool goggles = false;
	for (const lab::DrawCommand &c : alone->draw().commands) {
		goggles = goggles || (c.type == lab::DrawCommand::Outline && c.width == 3.0f && std::fabs(c.x + c.w / 2.0f - kx) < 2.0f);
	}
	CHECK(goggles);
}

// (Stage 1721, 1713's review minor) the coat put on alone: its goal is met and the gear goal is not, and the three names are drawn
TEST_CASE("puzzle 2a: the coat put on alone meets coat_on and not gear_on, and all three goals of the person are drawn (Stage 1721)") {
	nlohmann::json mine = nlohmann::json::parse(pupil::read("data/puzzles/carry_safely.json"));
	mine["goals"].push_back(worn_goal("coat_on", "lab_coat", "at_least", 1.0));
	mine["goals"].push_back(worn_goal("gloves_off", "gloves", "at_most", 0.0));
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(mine.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "wear", "gear": "lab_coat"})", why), why);
	for (int f = 0; f < 120; ++f) {
		ui->frame(1.0 / 60.0);
	}
	for (const lab::Goal &g : ui->lab().view().goals) {
		if (g.id == "coat_on") {
			CHECK(g.met);
		} else if (g.id == "gear_on") {
			CHECK_FALSE(g.met);
		}
	}
	const std::string all = readable(*ui);
	for (const char *name : { "gloves, coat, goggles on", "coat_on", "gloves_off" }) {
		CHECK_MESSAGE(all.find(name) != std::string::npos, name << " is not drawn: " << all.substr(0, 400));
	}
}

// (Stage 1721, 1713's owed) a thing with no cell (a mark) is reported by its id, kind and place, and the report returns
TEST_CASE("puzzle 2a: the report of a lab with marks returns, naming a mark and no cell of it (Stage 1721)") {
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(pupil::read("data/puzzles/carry_safely.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const nlohmann::json r = nlohmann::json::parse(l->report());
	bool found = false;
	for (const nlohmann::json &it : r["items"]) {
		if (it["id"] == "spot_a") {
			found = true;
			CHECK(it["kind"] == "mark");
			CHECK_FALSE(it.contains("contents"));
			CHECK_FALSE(it.contains("celsius"));
		}
	}
	CHECK(found);
}

// (Stage 1713, review) a hitch of a whole second does not put the ring up in one frame: the step is clamped like the goal strip's
TEST_CASE("puzzle 2a: after a long frame the ring is still only a step up (Stage 1713)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/carry_safely.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	float gx = 0.0f, gy = 0.0f;
	REQUIRE(ui->locate("gear:gloves", gx, gy));
	ui->frame(1.0);
	int alpha = -1;
	for (const lab::DrawCommand &c : ui->draw().commands) {
		if (c.type == lab::DrawCommand::Outline && c.width == 3.0f && std::fabs(c.x + c.w / 2.0f - gx) < 2.0f) {
			alpha = static_cast<int>(c.color & 0xffu);
		}
	}
	CHECK_MESSAGE((alpha > 0 && alpha < 128), "one second-long frame left the ring at " << alpha << " (a step of it, not none, not whole)");
}

namespace {

// (Stage 1799) the colour the dashes of the rectangle drawn at a mark are painted in, as drawn: the dashed lines (3 px wide) inside
// the mark's own square; 0 where none is drawn
uint32_t dashes_of(lab::Ui &ui, const std::string &mark) {
	float mx = 0.0f, my = 0.0f;
	if (!ui.locate("item:" + mark, mx, my)) {
		return 0;
	}
	const lab::DrawList &d = ui.draw();
	for (size_t k = static_cast<size_t>(std::max(d.above, 0)); k < d.commands.size(); ++k) { // (over the optical pass: under it the colours are lit, and came out grey)
		const lab::DrawCommand &c = d.commands[k];
		if (c.type == lab::DrawCommand::Line && c.width >= 2.0f && c.width <= 4.5f && std::min(c.x, c.w) <= mx + 200.0f && std::max(c.x, c.w) >= mx - 200.0f && std::min(c.y, c.h) <= my + 200.0f && std::max(c.y, c.h) >= my - 200.0f) {
			return c.color;
		}
	}
	return 0;
}

// red, green, blue of 0xRRGGBBAA, and how far it is from grey (the fallback's)
int chroma(uint32_t c) {
	const int r = static_cast<int>(c >> 24) & 0xff, g = static_cast<int>(c >> 16) & 0xff, b = static_cast<int>(c >> 8) & 0xff;
	return std::max({ r, g, b }) - std::min({ r, g, b });
}

} // namespace

// (Stage 1799, the user 2026-12-31: "the goal colour, blue open, green completed"; Judge 2027-01-01: the dashes came out grey) the
// rectangles A, B, C are drawn in their goal's colour: blue while it is open, green once the beaker stands whole inside A, blue
// again when it is lifted off; never the grey of a rectangle with no goal
TEST_CASE("puzzle 2a: the dashes of A, B and C are blue while their goal is open, green when it is met (Stage 1799)") {
	auto ui = opened();
	ui->frame(1.0 / 60.0);
	for (const char *m : { "spot_a", "spot_b", "spot_c" }) {
		const uint32_t c = dashes_of(*ui, m);
		INFO(m << " dashes " << std::hex << c);
		REQUIRE(c != 0);
		CHECK(chroma(c) > 60); // a grey (fallback) has none: this fails it
		CHECK((((c >> 8) & 0xff) > ((c >> 24) & 0xff) && ((c >> 8) & 0xff) > ((c >> 16) & 0xff) - 40)); // blue leads red
	}
	const uint32_t open = dashes_of(*ui, "spot_a");
	float px = 960.0f, py = 540.0f, ix = 0.0f, iy = 0.0f, mx = 0.0f, my = 0.0f;
	REQUIRE(ui->locate("item:empty", ix, iy));
	REQUIRE(ui->locate("item:spot_a", mx, my));
	walk(*ui, px, py, ix, iy);
	click(*ui, ix, iy);
	click(*ui, mx, my);
	for (int f = 0; f < 400; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const uint32_t done = dashes_of(*ui, "spot_a");
	INFO("after: " << std::hex << done);
	CHECK(chroma(done) > 60);
	CHECK((((done >> 16) & 0xff) > ((done >> 8) & 0xff) && ((done >> 16) & 0xff) > ((done >> 24) & 0xff))); // green leads
	CHECK(done != open);
	// (Stage 1804) and blue again when the beaker is lifted off
	click(*ui, mx, my);
	click(*ui, px, py + 200.0f);
	for (int f = 0; f < 400; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const uint32_t lifted = dashes_of(*ui, "spot_a");
	INFO("lifted: " << std::hex << lifted);
	CHECK(lifted == open);
	// the self-test: a grey fails the chroma check
	CHECK(chroma(0x8a8a8affu) <= 60);
}
