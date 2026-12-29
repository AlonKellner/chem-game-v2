// The game played by text (Stage 686, GAME_SPEC §13.21, §18 D35; lab/text_player.hpp)
#include "lab/a11y.hpp"
#include "lab/conditions.hpp"
#include "lab/hand.hpp"
#include "lab/hand_player.hpp"
#include "lab/screen_replay.hpp"
#include "lab/text_player.hpp"
#include "lab/tutorial.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

void catalogued(lab::Ui &ui) {
	std::string why;
	REQUIRE_MESSAGE(ui.experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
}

// an experiment opened as chem_tool play opens it: the catalogue given, the row chosen
std::unique_ptr<lab::TextPlayer> played(const std::string &id, lab::TextLimits limits = {}) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/" + id + ".json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	catalogued(*ui);
	REQUIRE_MESSAGE(ui->choose(id, why), why);
	return std::make_unique<lab::TextPlayer>(std::move(ui), limits, "test");
}

// a line that has to be taken: what it said
std::string took(lab::TextPlayer &t, const std::string &line) {
	const int before = t.actions();
	const std::string out = t.act(line);
	REQUIRE_MESSAGE(t.actions() == before + 1, line << ": " << out);
	return out;
}

bool has(const std::string &text, const std::string &part) {
	return text.find(part) != std::string::npos;
}

// D35: every line of a look names an element of the tree, and one the screen finds; what is wrong, "" where it holds
std::string names_wrong(lab::Ui &ui, const std::string &look) {
	const std::vector<lab::a11y::Element> tree = ui.elements();
	size_t lines = 0;
	std::istringstream in(look);
	for (std::string line; std::getline(in, line);) {
		if (line.empty() || line[0] == '[') {
			continue;
		}
		++lines;
		const bool known = std::any_of(tree.begin(), tree.end(), [&](const lab::a11y::Element &e) { return line.rfind(e.name, 0) == 0; });
		if (!known) {
			return "not in the tree: " + line;
		}
	}
	return lines == tree.size() ? std::string() : std::to_string(lines) + " lines for " + std::to_string(tree.size()) + " elements";
}

} // namespace

TEST_CASE("text player: D35: fizz played to its end by the names the screen shows, and its journal replays through a screen record for record (Stage 686)") {
	auto t = played("fizz");
	const std::string first = t->look();
	CHECK(has(first, "tutorial:card \"Step 1 of 3: Malachite into the acid\""));
	CHECK(has(first, "item:jar \"jar, beaker\", item, at square:"));
	CHECK(names_wrong(t->ui(), first) == "");
	CHECK(names_wrong(t->ui(), "item:nowhere, item\n") != ""); // (the check fires)
	took(*t, "click item:jar");
	CHECK(has(t->look(), "[in your hand]"));
	CHECK(has(took(*t, "right item:flask"), "+ panel:tip:malachite"));
	CHECK(has(took(*t, "click panel:tip:malachite"), "Step 2 of 3: Close it with the balloon"));
	CHECK(!has(t->look(), "item:balloon")); // (Stage 679: Supplies shut behind its booknote; hovered, it opens, as a hand opens it)
	CHECK(has(took(*t, "hover booknote:supplies"), "item:balloon"));
	took(*t, "click item:balloon");
	CHECK(has(took(*t, "click item:flask"), "Step 3 of 3"));
	CHECK(t->act("report confused: which powder is green?") == "Noted. Play on.\n");
	took(*t, "hover item:balloon");
	CHECK(has(t->read(), "balloon"));
	took(*t, "hover booknote:clock"); // (Stage 779: the clock's controls in its menu)
	took(*t, "click speed:10");
	std::string last;
	for (int i = 0; i < 40 && t->ui().tutorial()->view().state == lab::TutorialView::Running; ++i) {
		last = took(*t, "wait 60");
	}
	MESSAGE("the last wait: " << last);
	CHECK(t->ui().tutorial()->view().state == lab::TutorialView::Complete);
	CHECK(has(last, "Tutorial complete"));
	REQUIRE(t->reports().size() == 1);
	CHECK(t->reports()[0].kind == "confused");
	CHECK(t->reports()[0].step == "Step 3 of 3: It fizzes and fills");
	CHECK(t->reports()[0].action == 6); // (Stage 679: Supplies hovered open before the balloon is taken)

	const int64_t told_at = t->reports()[0].frame, frames = t->frames();
	std::string why;
	std::unique_ptr<lab::ScreenReplay> r = lab::ScreenReplay::open(t->journal(), why, [](lab::Ui &ui) { catalogued(ui); });
	REQUIRE_MESSAGE(r != nullptr, why);
	CHECK_MESSAGE(r->verify(), r->difference());
	CHECK(r->frames() == frames);
	REQUIRE(r->seek(told_at)); // (a report opens in the replay at the moment it was told)
	REQUIRE(r->ui().tutorial() != nullptr);
	CHECK(r->ui().tutorial()->view().title == "It fizzes and fills");
}

TEST_CASE("text player: D35: a name off the screen, a wrong line and a look change nothing and cost no action; no answer holds a tutorial's stored gestures (Stage 686)") {
	auto t = played("titration");
	const std::string before = t->ui().lab().digest();
	const int64_t frames = t->frames();
	for (const char *line : { "click item:nowhere", "right panel:pour", "drag item:pipette", "drag item:nowhere to item:flask", "click panel:tip:malachite", "hover valve:burner@0.5", "click ", "wheel cabinet", "wait", "wait -3",
				 "key space", "type", "dance", "report: x", "report happy: x", "report stuck:", "", "help", "look", "read" }) {
		const std::string out = t->act(line);
		CHECK_MESSAGE(!out.empty(), line);
		CHECK_MESSAGE(t->actions() == 0, line << ": " << out);
	}
	CHECK(t->frames() == frames);
	CHECK(t->ui().lab().digest() == before);
	CHECK(t->reports().empty());
	CHECK(has(t->act("click item:nowhere"), "There is no \"item:nowhere\" on the screen now"));
	// what is in the tutorial's file for a test's hands is not for a player's eyes
	const std::string shown = t->look() + t->read() + t->act("help");
	CHECK(has(t->look(), "tutorial:card"));
	CHECK(!has(shown, "panel:pour")); // (its first step's: no menu is open)
	CHECK(!has(shown, "scale_ml"));
}

TEST_CASE("text player: a play ends at its limit of actions, and a wait ends at the first notice or step, or where it was told to (Stage 686)") {
	auto t = played("fizz", { 3, 5.0 });
	CHECK(has(took(*t, "wait 100"), "Waited 5.0 s"));
	took(*t, "click item:jar");
	CHECK(!t->over());
	CHECK(has(took(*t, "right item:flask"), "The play is over"));
	CHECK(t->over());
	CHECK(t->act("click panel:tip:malachite") == "The play is over.\n");
	CHECK(t->ui().tutorial()->view().step == 0);
}

TEST_CASE("text player: a bottle pointed at reads its label and its instruments, never a button's word; a pour typed, a refusal said, a tap opened (Stage 686)") {
	auto t = played("titration");
	CHECK(!has(took(*t, "hover item:base"), "Step 1")); // (said by the look)
	const std::string look = t->look();
	CHECK(has(look, "item:base \"base, bottle\", item: \"sodium hydroxide, 0.100 M\"; thermometer 20."));
	took(*t, "click item:base");
	CHECK(!has(t->look(), "item: stir"));
	CHECK(has(took(*t, "click item:burette"), "The screen says: Not now."));
	CHECK(has(took(*t, "click item:burette"), "It still says: Not now.")); // (refused again in the same words)
	CHECK(has(took(*t, "right item:burette"), "+ panel:amount"));
	CHECK(has(took(*t, "type 55"), "55 mL"));
	CHECK(has(took(*t, "click panel:pour"), "the burette filled\", row: done"));
	const std::string right = took(*t, "right item:burette"); // (Stage 1028: the right button opens its details itself)
	CHECK(has(right + took(*t, "hover booknote:details"), "cap:burette@0")); // (Stage 679: what is told of the chosen item, behind its booknote)
	CHECK(!has(t->look(), "item: tap"));
	CHECK(has(took(*t, "click record:burette:scale_ml"), "Step 2 of 12")); // (Stage 697: its titration one step more, "Stirred")
}

TEST_CASE("text player: no button of the pour menu or of a chosen item in the element tree that is not drawn: a powder's, a guided pour's, a burette's (Stage 686)") {
	// a button of the tree has its words drawn in it
	const auto undrawn = [](lab::Ui &ui) {
		std::string out;
		for (const lab::a11y::Element &e : ui.elements()) {
			if ((e.name.rfind("panel:", 0) == 0 || e.group == "readout") && e.role == lab::a11y::Role::Button && e.label == lab::a11y::words_of(e.name)) {
				out += e.name + " ";
			}
		}
		return out;
	};
	auto fizz = played("fizz"); // (a powder over an acid: nothing to pour, no mark, no turning over asked for)
	took(*fizz, "click item:jar");
	const std::string menu = took(*fizz, "right item:flask");
	CHECK(has(menu, "panel:tip:malachite"));
	CHECK(undrawn(fizz->ui()) == "");
	for (const char *none : { "panel:pour", "panel:gentle", "panel:slider", "panel:mark", "panel:invert" }) {
		CHECK_MESSAGE(!has(menu, none), none);
	}
	auto t = played("titration");
	took(*t, "click item:base");
	CHECK(has(took(*t, "right item:burette"), "panel:pour"));
	CHECK(undrawn(t->ui()) == "");
	took(*t, "type 55");
	took(*t, "click panel:pour");
	const std::string right = took(*t, "right item:burette"); // (Stage 1028: the right button opens its details itself)
	const std::string chosen = right + took(*t, "hover booknote:details"); // (Stage 679: its controls behind the booknote)
	CHECK(has(chosen, "cap:burette@0"));
	CHECK(!has(chosen, "stir:burette")); // (it lay under the word "tap")
	CHECK(!has(chosen, "divider:burette"));
	CHECK(undrawn(t->ui()) == "");
}

TEST_CASE("text player: the clock says how it is set, and a click on the card's words says it did nothing (Stage 688)") {
	auto t = played("fizz"); // (a model clicked the card's line about the clock a hundred times: "Click 10x on the clock")
	took(*t, "hover booknote:clock"); // (Stage 779: the clock's controls in its menu)
	CHECK(has(t->look(), "speed:1, slider: 1x (it slides from a millionth to a million times; click speed:60"));
	CHECK(has(t->look(), "tutorial:clock \"about the clock\""));
	CHECK(has(took(*t, "click tutorial:clock"), "Those are words to read: a click on them does nothing."));
	CHECK(has(took(*t, "click tutorial:check:0"), "Those are words to read"));
	CHECK(!has(took(*t, "click tutorial:strict"), "Those are words to read")); // (a button)
	CHECK(!has(took(*t, "click item:jar"), "Those are words to read"));
	took(*t, "hover booknote:clock");
	CHECK(has(took(*t, "click speed:10"), "slider: 10x"));
}

TEST_CASE("text player: a vessel is said as the glassware it is, and right-click is right (Stage 688)") {
	auto t = played("buffer"); // ("Click the volumetric flask": a model looked for one among nine "vessel"s, and gave up)
	const std::string look = t->look();
	CHECK(has(look, "item:buffer \"buffer, volumetric flask\""));
	CHECK(has(look, "item:a \"a, beaker\""));
	CHECK(has(look, "item:scale \"scale, balance\""));
	CHECK(!has(look, ", vessel\""));
	CHECK(has(took(*t, "right-click item:scale"), "scale"));
}

TEST_CASE("text player: a thing put down and refused in the same words again is said again (Stage 688)") {
	auto t = played("titration"); // (the guided first step fills the burette: no bottle is set aside)
	took(*t, "click item:base");
	CHECK(has(took(*t, "click square:20,20"), "The screen says: Not now."));
	CHECK(has(took(*t, "click item:base"), "[in your hand]"));
	CHECK(has(took(*t, "click square:20,20"), "The screen still says: Not now."));
}

TEST_CASE("text player: a plunger set by the tutorial's own name, plunger:co2@65, as henry's play says it (Stage 1025)") {
	// (Playtest, through the inbox, 2026-12-23) henry's step 7 wants the CO2's plunger at 65 mL; by squares it reached 57
	// or 86 mL, and plunger:co2@65, the name the tutorial's own play uses, was refused: no text player could finish henry
	auto t = played("henry");
	CHECK(has(t->act("help"), "drag plunger:co2 to plunger:co2@65"));
	CHECK(has(t->look(), "plunger:co2, slider: 20 mL (drag plunger:co2 to plunger:co2@65 sets it at 65 mL)"));
	CHECK(has(t->act("drag plunger:nothing to plunger:nothing@65"), "There is no"));
	// (step 1 holds the bench still while strict: the tutorial's strict off, free; a plunger is pushed only locked, as
	// henry's own steps 3 and 7 do it: a free one floats back on its gas)
	for (const char *line : { "click booknote:details", "click tutorial:strict", "click item:co2", "click lock:co2", "click item:co2" }) {
		took(*t, line);
	}
	const std::string said = took(*t, "drag plunger:co2 to plunger:co2@65");
	INFO(said);
	const std::string look = t->look();
	const size_t at = look.find("plunger:co2, slider: ");
	REQUIRE(at != std::string::npos);
	const double ml = std::stod(look.substr(at + 21));
	CHECK(ml >= 61.0); // (its graduation's few mL either side: the gas pushes on the plunger as it is let go)
	CHECK(ml <= 69.0);
}

TEST_CASE("text player: a gesture whose change is only drawn is not said to change nothing: the first lead of a meter (Stage 1104)") {
	auto t = played("galvanic_cell");
	for (const char *line : { "click item:zinc", "click item:zinc_beaker", "click item:copper", "click item:copper_beaker", "click jack:meter.com" }) {
		took(*t, line);
	}
	const std::string clipped = took(*t, "click clip:zinc"); // (the lead laid: drawn, and in no element yet)
	CHECK(!has(clipped, "Nothing on the screen changed"));
	took(*t, "click jack:meter.v");
	CHECK(has(took(*t, "click clip:copper"), "Step 3 of 5")); // (the first lead was on)
}

TEST_CASE("text player: a cup behind the storage panel, pinned open, is said to be under it, not gone; its booknote pressed again, the cup is there (Stage 1230)") {
	// (puzzle 2's beginner, 2026-12-24: "There is no item:cup_b on the screen", while look listed it, and gave up)
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/one_cup_short.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::TextPlayer t(std::move(ui), {}, "test");
	took(t, "click booknote:storage");
	const std::string covered = t.act("hover item:cup_b");
	CHECK_MESSAGE(has(covered, "\"item:cup_b\" is under the open storage panel"), covered);
	CHECK(!has(covered, "There is no"));
	CHECK(has(t.act("click item:cup_b"), "is under the open storage panel"));
	CHECK(has(t.act("hover item:nothing"), "There is no \"item:nothing\""));
	took(t, "click booknote:storage"); // (let go; the pointer still on it, so it stays open until the pointer leaves)
	CHECK(has(took(t, "hover item:cup_b"), "cup B")); // (Stage 1247: its label as relabelled)
	took(t, "hover booknote:storage"); // (looked at alone, never pinned)
	took(t, "hover item:cup_a");
	CHECK(has(t.look(), "cup A")); // (Stage 1247: its label as relabelled; its reading told already, the pointer over it on its way to the booknote)
	CHECK(!has(t.look(), "slot:1")); // (off the panel, which shut)
	took(t, "hover booknote:storage");
	took(t, "wheel item:cup_b up 1");
}

TEST_CASE("text player: a square under a puzzle's help card is said to be under it (Stage 1230)") {
	std::string why;
	const auto beside = [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); };
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/pour_apart.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, beside), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, beside), why);
	REQUIRE_MESSAGE(ui->choose("pour_apart", why), why);
	lab::TextPlayer t(std::move(ui), {}, "test");
	took(t, "click booknote:help"); // (Stage 1382) its card folded to its tab: pinned open by a click
	REQUIRE(has(t.look(), "walkthrough \"walk-through\", button")); // the help's card is up
	int under = 0; // (the card stands at the top of the screen: some squares of the grid are behind it at any view)
	for (int r = 0; r < 30; ++r) { // (the opening view is the rectangle round the things, Stage 1727: the squares in it are the middle ones)
		under += has(t.act("hover square:28," + std::to_string(r)), "is under the open puzzle help") ? 1 : 0;
	}
	CHECK(under >= 1);
	CHECK(under <= 6);
}

TEST_CASE("text player: hold keeps the button down: what is in hand pours by hand while it is held, the longer the more, and a click pours none so; a hold with no time is refused (Stage 1201)") {
	const auto poured = [](const std::string &line) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format":"chem-bench/2","seed":1,"grid":[56,30],"room":{"celsius":20,"air_mol":1000},"items":[
			{"id":"full","kind":"vessel","glassware":"beaker","volume_ml":250,"wall":"glass","wall_g":80,"at":[14,22],"celsius":20,"contents":{"water":{"g":200}}},
			{"id":"empty","kind":"vessel","glassware":"beaker","volume_ml":250,"wall":"glass","wall_g":80,"at":[30,22]}]})",
				why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		lab::TextPlayer t(std::move(ui), {}, "test");
		took(t, "click item:full");
		took(t, line);
		took(t, "wait 3"); // (it turns back upright, and what fell lands)
		for (const lab::ItemView &v : t.ui().lab().view().items) {
			if (v.id == "empty") {
				return v.liquid_ml;
			}
		}
		return -1.0;
	};
	// (a second is spent in turning it until its liquid is at its lip)
	const double shorter = poured("hold item:empty 1.25"), longer = poured("hold item:empty 1.75"); // (Stage 1673: a pour twice as quick, the user, 2026-12-27, play note 8: the same pours in half the seconds, past its half second to the lip)
	INFO("held 1.25 s " << shorter << " mL, 1.75 s " << longer << " mL");
	CHECK(shorter > 0.0);
	CHECK(longer > shorter + 5.0);
	CHECK(poured("click item:empty") == 0.0);
	auto t = played("fizz");
	for (const char *line : { "hold item:jar", "hold item:jar 0", "hold item:jar long", "hold item:jar 61", "hold" }) {
		CHECK_MESSAGE(has(t->act(line), "Say it as: hold NAME SECONDS"), line);
	}
	CHECK(has(t->act("hold item:nothing 2"), "There is no \"item:nothing\""));
	CHECK(t->actions() == 0);
}

TEST_CASE("text player: what an open panel lies over is not told as there to press, and a press on it says what covers it (D35) (Stage 1151)") {
	auto t = played("galvanic_cell");
	CHECK(has(t->look(), "\nitem:meter "));
	took(*t, "hover booknote:clock"); // (Stage 779: the notices' button in the clock's menu)
	took(*t, "click notices");
	const std::string look = t->look(); // (the notices are open over the meter; the zinc stands beside them)
	CHECK(!has(look, "\nitem:meter "));
	CHECK(!has(look, "\njack:meter.com"));
	CHECK(has(look, "\nitem:zinc "));
	CHECK(has(look, "\nsquare:"));
	const int before = t->actions();
	const std::string said = t->act("right item:meter");
	CHECK_MESSAGE(has(said, "\"item:meter\" is under the open notices"), said);
	CHECK(t->actions() == before); // (nothing was pressed)
	took(*t, "click notices:close");
	CHECK(has(t->look(), "\nitem:meter "));
	const std::string chosen = took(*t, "right item:meter"); // (the press meets the meter now: its controls come up, Stage 1028)
	CHECK_MESSAGE(has(chosen, "record:meter:volts"), chosen);
}

namespace {

// a person at the screen, frame by frame at 60 a second: the pointer moved as a hand moves it (lab/hand.hpp), a button held
// some six frames, a key every fifth of a second; every place asked of Ui::locate as it is then
struct Person {
	lab::Ui &ui;
	lab::hand::Point at{ 700.0f, 1000.0f };
	uint32_t nth = 0;

	void frames(int n) {
		for (int i = 0; i < n; ++i) {
			ui.frame(lab::hand::FRAME_S);
		}
	}
	void press_at(float x, float y) {
		for (const lab::hand::Point &p : lab::hand::reach(at, { x, y }, { 24.0f, 0.0, nth++ })) {
			ui.pointer(p.x, p.y, false);
			frames(1);
			at = p;
		}
		frames(8);
		ui.pointer(at.x, at.y, true);
		frames(6);
		ui.pointer(at.x, at.y, false);
		frames(20);
	}
	void press(const std::string &name) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(ui.locate(name, x, y), name);
		press_at(x, y);
	}
	void hover(const std::string &name) { // (Stage 779) the pointer gone to it, and rested there
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(ui.locate(name, x, y), name);
		for (const lab::hand::Point &p : lab::hand::reach(at, { x, y }, { 24.0f, 0.0, nth++ })) {
			ui.pointer(p.x, p.y, false);
			frames(1);
			at = p;
		}
		frames(20);
	}
	void key(lab::Ui::Key k) {
		ui.key(k);
		frames(12);
	}
	const lab::a11y::Element *find(const std::string &name) {
		tree = ui.elements();
		const auto it = std::find_if(tree.begin(), tree.end(), [&](const lab::a11y::Element &e) { return e.name == name; });
		return it == tree.end() ? nullptr : &*it;
	}
	bool held(const std::string &name) {
		const lab::a11y::Element *e = find(name);
		return e != nullptr && (e->state & lab::a11y::Held) != 0;
	}
	// by the keys alone: Tab to the bench's grid, the arrows towards the square (col, row), across and then up or down, and
	// Tab through what stands there; whether the focus came to `name`, and the squares it stood on that a panel covers
	bool reaches(const std::string &name, int col, int row, int &covered) {
		const auto on_square = [&]() { return ui.focused().rfind("square:", 0) == 0; };
		// (Stage 779) into the squares by Tab from off them: a focus left on one from a walk before (as the stops round the
		// screen fall) is not a way in, and a square an open panel covers is never Tab's way in
		for (int i = 0; i < 80 && on_square(); ++i) {
			key(lab::Ui::KeyTab);
		}
		for (int i = 0; i < 80 && !on_square(); ++i) {
			key(lab::Ui::KeyTab);
		}
		REQUIRE(on_square());
		bool met = false;
		walked.clear();
		const auto stood = [&]() {
			met = met || ui.focused() == name || ui.focus_means() == name;
			walked += ui.focused() + " ";
			covered += on_square() && !ui.covered(ui.focused()).empty() ? 1 : 0;
		};
		const auto where = [&](bool across) {
			const std::string s = ui.focused();
			return std::atoi(s.c_str() + (across ? 7 : s.find(',') + 1));
		};
		stood();
		for (const bool across : { true, false }) {
			const int to = across ? col : row;
			for (int i = 0; i < 60 && where(across) != to; ++i) {
				const std::string was = ui.focused();
				key(across ? (where(true) < to ? lab::Ui::KeyRight : lab::Ui::KeyLeft) : (where(false) < to ? lab::Ui::KeyDown : lab::Ui::KeyUp));
				stood();
				if (ui.focused() == was) {
					break; // (nowhere further that way)
				}
			}
		}
		for (int i = 0; i < 40; ++i) { // (what stands on the square, then on round the screen)
			key(lab::Ui::KeyTab);
			stood();
		}
		return met;
	}

	std::vector<lab::a11y::Element> tree{};
	std::string walked{};
};

} // namespace

TEST_CASE("text player: at a person's pace, a stopper in a flask's neck under the open notices: the keys pass it by, a click there meets the panel, the text player names the panel; the notices shut, the keys and a click reach it again (D28, D35) (Stage 1151)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format":"chem-bench/2","seed":1,"grid":[56,30],"room":{"celsius":20,"air_mol":1000},"items":[
		{"id":"beaker","kind":"vessel","glassware":"beaker","volume_ml":250,"wall":"glass","wall_g":80,"at":[8,22]},
		{"id":"flask","kind":"vessel","glassware":"conical_flask","volume_ml":250,"wall":"glass","wall_g":100,"at":[20,22]},
		{"id":"stopper","kind":"stopper","at":[30,27],"wall":"latex","wall_g":8,"hold_n":30,"loss":0.1}]})",
			why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::TextPlayer t(std::move(ui), {}, "test");
	Person p{ t.ui() };
	p.frames(30);
	if (p.find("view:whole") != nullptr) {
		p.press("view:whole"); // (all the bench: the view stands still as the focus moves over it)
	}
	// the flask carried to where the notices open, and stoppered there
	p.press("item:flask");
	REQUIRE(p.held("item:flask"));
	p.press_at(1500.0f, 560.0f);
	REQUIRE_FALSE(p.held("item:flask"));
	p.press("item:stopper");
	REQUIRE(p.held("item:stopper"));
	p.press("item:flask");
	REQUIRE_FALSE(p.held("item:stopper"));
	const lab::a11y::Element *s = p.find("item:stopper"); // (into the person's list, which the next find makes again)
	REQUIRE(s != nullptr);
	const lab::a11y::Element stopper = *s;
	const float x = stopper.x + stopper.w / 2, y = stopper.y + stopper.h / 2;
	float x0 = 0.0f, y0 = 0.0f, x1 = 0.0f, y1 = 0.0f; // the squares, by two of them
	REQUIRE(t.ui().locate("square:20,12", x0, y0));
	REQUIRE(t.ui().locate("square:21,13", x1, y1));
	const int col = 20 + static_cast<int>(std::lround((x - x0) / (x1 - x0))), row = 12 + static_cast<int>(std::lround((y - y0) / (y1 - y0)));
	INFO("the stopper at " << x << "," << y << ", square " << col << "," << row);
	int covered = 0;
	CHECK_MESSAGE(p.reaches("item:stopper", col, row, covered), p.walked);
	CHECK(covered == 0);

	p.hover("booknote:clock"); // (Stage 779: the notices' button in the clock's menu)
	p.press("notices");
	REQUIRE(p.find("notices:close") != nullptr);
	float now_x = 0.0f, now_y = 0.0f;
	REQUIRE(t.ui().locate("item:stopper", now_x, now_y));
	INFO("with the notices open it is at " << now_x << "," << now_y);
	REQUIRE(t.ui().covered("item:stopper") == "notices");
	CHECK(p.find("item:stopper") == nullptr);
	CHECK_MESSAGE(!p.reaches("item:stopper", col, row, covered), p.walked);
	CHECK(covered == 0);
	p.press_at(now_x, now_y);
	CHECK(p.find("notices:close") != nullptr); // (the panel's, and it stays)
	CHECK_FALSE(p.held("item:stopper"));
	const std::string said = t.act("click item:stopper");
	CHECK_MESSAGE(has(said, "\"item:stopper\" is under the open notices"), said);

	p.press("notices:close");
	CHECK(p.find("notices:close") == nullptr);
	CHECK(t.ui().covered("item:stopper").empty());
	CHECK(p.find("item:stopper") != nullptr);
	CHECK_MESSAGE(p.reaches("item:stopper", col, row, covered), p.walked);
	p.press("item:stopper");
	CHECK(p.held("item:stopper"));
}

namespace {

// what a bench's vessel holds of a species, g
double grams_in(lab::TextPlayer &t, const std::string &id, const std::string &species) {
	for (const lab::ItemView &v : t.ui().lab().view().items) {
		if (v.id == id) {
			return lab::grams(v, species);
		}
	}
	return -1.0;
}

} // namespace

TEST_CASE("pour told: puzzle 1's oil poured off its water by hand from the words alone: where the bar stands, its scale and its liquids' boundary told, the pointer held at that height, the pour's stop said (Stage 1231)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/pour_apart.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::HandPlayer t(std::move(ui), {}, "test");
	const auto place = [&](const std::string &words, const char *what, double &x, double &y, double &w, double &h) { // "... middle at X,Y, size W by H"
		const size_t at = words.find(what);
		REQUIRE_MESSAGE(at != std::string::npos, what << " is not told in: " << words);
		const size_t m = words.find("middle at ", at);
		REQUIRE(m != std::string::npos);
		REQUIRE(std::sscanf(words.c_str() + m, "middle at %lf,%lf, size %lf by %lf", &x, &y, &w, &h) == 4);
	};
	const auto to = [&](double x, double y) { return "move " + std::to_string(std::lround(x)) + "," + std::to_string(std::lround(y)); };
	double x = 0, y = 0, w = 0, h = 0;
	const std::string bench = t.look();
	CHECK(!has(bench, "pour bar"));
	place(bench, "\"layers, beaker\"", x, y, w, h);
	took(t, to(x, y));
	took(t, "click");
	place(bench, "\"cup c, beaker\"", x, y, w, h);
	took(t, to(x, y));
	const std::string held = took(t, "press");
	INFO(held);
	// the vessel in hand's bar: what is in it, its liquids' boundary, its brim; and the other's, what it will hold after
	const size_t bar = held.find("\"pour bar, layers\"");
	REQUIRE(bar != std::string::npos);
	double boundary = 0, brim = 0;
	const size_t b = held.find("a boundary at ", bar), c = held.find("its top ", bar);
	REQUIRE(b != std::string::npos);
	REQUIRE(c != std::string::npos);
	REQUIRE(std::sscanf(held.c_str() + b, "a boundary at %lf mL", &boundary) == 1);
	REQUIRE(std::sscanf(held.c_str() + c, "its top %lf mL", &brim) == 1);
	CHECK(boundary == doctest::Approx(50.0).epsilon(0.02)); // the water under the oil
	CHECK(has(held, "\"target bar, cup c\""));
	CHECK(has(held, "to be left: none"));
	// the target bar stands whole (Stage 1685; before it ran past the screen's foot, the part on it told): what its foot reads
	place(held, "\"target bar, cup c\"", x, y, w, h);
	double foot = -1.0, top = 0.0;
	const size_t f = held.find("its foot ", held.find("\"target bar, cup c\""));
	REQUIRE(f != std::string::npos);
	REQUIRE(std::sscanf(held.c_str() + f, "its foot %lf mL, its top %lf mL", &foot, &top) == 2);
	CHECK(y + 0.5 * h <= 1081.0);
	CHECK(h >= 299.0); // (Stage 1685: the stacked pairs shift as one to stand whole in the screen, none of it past the foot)
	CHECK(foot == doctest::Approx(top * (1.0 - h / 300.0)).epsilon(0.03)); // (300 pixels from nothing to its brim)
	place(held, "\"pour bar, layers\"", x, y, w, h);
	// its foot nothing, its top the brim: the pointer to a millilitre over the boundary
	const std::string aimed = took(t, to(x - 36.0, y + 0.5 * h - (boundary + 1.0) / brim * h)); // (the told bar is the layers' column; its mL column stands 36 px left of it, and the stack was kept clear of the screen's right edge, so the press is right of its centre line)
	INFO(aimed);
	// (Stage 1232) a hand pointed a millilitre off the liquids' boundary: the bar's target snaps to the boundary itself
	const std::string left = std::to_string(std::lround(boundary)) + " mL";
	CHECK(has(aimed, "to be left: " + left));
	const std::string poured = took(t, "wait 20");
	INFO(poured);
	CHECK(has(poured, "The pour has stopped: ")); // (said as it stops, the button still down, and the wait ends there)
	CHECK(has(poured, " mL poured into cup c, " + left + " left in layers"));
	CHECK(!has(poured, "Waited 20.0 s"));
	took(t, "wait 5"); // (held on: no more runs)
	CHECK(grams_in(t, "cup_c", "cyclohexane") >= 20.0);
	CHECK(grams_in(t, "cup_c", "water") <= 0.5);
	const std::string upright = took(t, "release") + took(t, "wait 2");
	CHECK(has(upright, "- ")); // (the bars gone with the hand's hold)
	CHECK(!has(t.look(), "pour bar"));
}

TEST_CASE("pour told: by name, a held pour let go says how much went over and what is left; one that never ran says nothing (Stage 1231)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/pour_apart.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::TextPlayer t(std::move(ui), {}, "test");
	took(t, "click item:acid");
	CHECK(!has(took(t, "hold item:cup_a 0.4") + took(t, "wait 2"), "The pour has stopped"));
	const std::string some = took(t, "hold item:cup_a 1.5") + took(t, "wait 2");
	INFO(some);
	const size_t at = some.find("The pour has stopped: ");
	REQUIRE(at != std::string::npos);
	double ml = 0;
	REQUIRE(std::sscanf(some.c_str() + at, "The pour has stopped: %lf mL poured into cup a", &ml) == 1);
	double there = 0;
	for (const lab::ItemView &v : t.ui().lab().view().items) {
		there = v.id == "cup_a" ? v.liquid_ml : there;
	}
	CHECK(std::fabs(ml - there) <= 1.0); // (what fell as it was said lands after)
}

// SCRATCH (Judge, 2026-12-29): puzzle 2's oil poured off its water, let go at the goal's "met" and at eight frames after it, 2 apart. Not for the stage.
TEST_CASE("scratch: letgo puzzle 2") {
	for (int m = 0; m < 9; ++m) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/pour_apart.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->set_budget(1000.0);
		lab::HandPlayer t(std::move(ui), {}, "test");
		const auto place = [&](const std::string &words, const char *what, double &x, double &y, double &w, double &h) {
			const size_t at = words.find(what);
			REQUIRE(at != std::string::npos);
			const size_t mm = words.find("middle at ", at);
			REQUIRE(std::sscanf(words.c_str() + mm, "middle at %lf,%lf, size %lf by %lf", &x, &y, &w, &h) == 4);
		};
		const auto to = [&](double x, double y) { return "move " + std::to_string(std::lround(x)) + "," + std::to_string(std::lround(y)); };
		double x = 0, y = 0, w = 0, h = 0;
		const std::string bench = t.look();
		place(bench, "\"layers, beaker\"", x, y, w, h);
		took(t, to(x, y));
		took(t, "click");
		place(bench, "\"cup c, beaker\"", x, y, w, h);
		took(t, to(x, y));
		const std::string held = took(t, "press");
		const size_t bar = held.find("\"pour bar, layers\"");
		REQUIRE(bar != std::string::npos);
		double boundary = 0, brim = 0;
		REQUIRE(std::sscanf(held.c_str() + held.find("a boundary at ", bar), "a boundary at %lf mL", &boundary) == 1);
		REQUIRE(std::sscanf(held.c_str() + held.find("its top ", bar), "its top %lf mL", &brim) == 1);
		place(held, "\"pour bar, layers\"", x, y, w, h);
		took(t, to(x - 36.0, y + 0.5 * h - (boundary + 1.0) / brim * h));
		const auto layers_ml = [&]() { for (const lab::ItemView &v : t.ui().lab().view().items) { if (v.id == "layers") { return v.liquid_ml; } } return -1.0; };
		const auto flow_of = [&]() { for (const lab::ItemView &v : t.ui().lab().view().items) { if (v.id == "layers") { return v.pours_ml_s + v.drips_ml_s; } } return -1.0; };
		const auto tilt_of = [&]() { for (const lab::ItemView &v : t.ui().lab().view().items) { if (v.id == "layers") { return v.tilt; } } return -1.0; };
		const auto met = [&]() { return grams_in(t, "cup_c", "cyclohexane") >= 20.0 && grams_in(t, "cup_c", "water") <= 0.5; };
		int f = 0;
		for (; f < 3000 && !met(); ++f) {
			t.ui().frame(1.0 / 60.0);
		}
		const bool got = met();
		for (int j = 0; j < 2 * m; ++j) {
			t.ui().frame(1.0 / 60.0);
		}
		const double ml0 = layers_ml(), flow0 = flow_of(), tilt0 = tilt_of();
		const double oil0 = grams_in(t, "cup_c", "cyclohexane"), water0 = grams_in(t, "cup_c", "water");
		took(t, "release");
		double turned = -1.0, water3 = 0.0, water10 = 0.0, oil10 = 0.0, ml_end = 0.0;
		int upright = -1, stop = -1, quiet = 0;
		for (int g = 1; g <= 900; ++g) {
			t.ui().frame(1.0 / 60.0);
			if (upright < 0 && tilt_of() <= 1e-3) {
				upright = g;
				turned = layers_ml();
			}
			quiet = (flow_of() <= 1e-9 && tilt_of() <= 1e-3) ? quiet + 1 : 0;
			if (quiet == 1) {
				stop = g;
			}
			if (g == 180) {
				water3 = grams_in(t, "cup_c", "water");
			}
		}
		water10 = grams_in(t, "cup_c", "water");
		oil10 = grams_in(t, "cup_c", "cyclohexane");
		ml_end = layers_ml();
		const bool stays = oil10 >= 20.0 && water10 <= 0.5;
		std::printf("LP2 m=%d got_met=%d after_frames=%d flow0=%.2f tilt0=%.3f out_ml=%.3f f_stop=%d f_upright=%d ml_turning=%.3f ml_after=%.3f oil_c(g) %.2f->%.2f water_c(g) %.3f->3s %.3f->15s %.3f stays_met=%d\n", m, got, f, flow0, tilt0,
			ml0 - ml_end, stop, upright, ml0 - turned, turned - ml_end, oil0, oil10, water0, water3, water10, stays);
	}
}
