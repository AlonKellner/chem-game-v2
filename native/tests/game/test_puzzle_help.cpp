// The puzzles' help (GAME_SPEC §13.7 Puzzles, Stage 1171): hints one at a time, the walk-through after a question, a
// section's summary once its puzzles are all solved, and puzzle 1's guided steps.
#include "lab/a11y_gaps.hpp"
#include "lab/hand_player.hpp"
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
	return nlohmann::json::parse(pupil::puzzles_from_one());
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
		ui.hand_rests(lab::BOOKNOTE_REST_S); // (Stage 1326's rest: the tab opens the card once the hand rests on it)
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

TEST_CASE("puzzle help: every listed puzzle has as many hints as puzzle 1, none empty, and a walk-through (Stage 1484)") {
	std::unique_ptr<lab::Ui> ui = screen(nlohmann::json::parse(pupil::read("data/puzzles.json"))); // (Stage 1615: all of them, 2a too)
	const std::vector<lab::PuzzleView> list = ui->puzzle_list();
	REQUIRE(list.size() >= 2);
	const size_t n = list[0].hints.size(); // three, the layers every puzzle's card has had since Stage 1302
	REQUIRE(n >= 3);
	for (const lab::PuzzleView &p : list) {
		INFO("puzzle " << p.id);
		CHECK(p.hints.size() >= n);
		for (const std::string &h : p.hints) {
			CHECK_FALSE(h.empty());
		}
		CHECK_FALSE(p.explain.empty());
	}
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

// (Stage 1648, the user, 2026-12-27) the list's rows by place, found by a hand: the clock's menu, the puzzles, and the row of puzzle 2
// pressed at a person's pace opens the puzzle the row says is "2."
TEST_CASE("puzzle help: at a person's pace: the list's rows are numbered by place, and the row pressed opens the puzzle it names (Stage 1648)") {
	std::unique_ptr<lab::Ui> ui = screen(nlohmann::json::parse(pupil::read("data/puzzles.json"))); // (the whole catalogue: 2a first, so the places and the labels differ)
	float at_x = 960.0f, at_y = 540.0f;
	const auto go = [&](const std::string &what) {
		std::vector<std::array<float, 2>> way;
		if (what == "menu:experiments") {
			float px = 0.0f, py = 0.0f;
			REQUIRE(ui->locate("booknote:clock", px, py));
			way.push_back({ px, py });
		}
		std::vector<std::array<float, 2>> more;
		if (what != "menu:experiments") {
			REQUIRE_MESSAGE(reach::way_to(*ui, what, at_x, at_y, false, more), "not on the screen: " << what);
		}
		way.insert(way.end(), more.begin(), more.end());
		if (what == "menu:experiments") {
			std::vector<std::array<float, 2>> rest;
			if (reach::way_to(*ui, what, way.back()[0], way.back()[1], false, rest)) {
				way.insert(way.end(), rest.begin(), rest.end());
			}
		}
		for (const auto &[wx, wy] : way) {
			for (int f = 1; f <= 30; ++f) {
				const float s = static_cast<float>(f) / 30.0f;
				ui->pointer(at_x + (wx - at_x) * s, at_y + (wy - at_y) * s, false);
				ui->frame(1.0 / 60.0);
			}
			at_x = wx;
			at_y = wy;
		}
		ui->pointer(at_x, at_y, true);
		ui->frame(1.0 / 60.0);
		ui->pointer(at_x, at_y, false);
	};
	go("menu:experiments");
	ui->frame(1.0 / 60.0);
	go("menu:puzzles");
	ui->frame(1.0 / 60.0);
	const std::vector<lab::PuzzleView> rows = ui->puzzle_list();
	REQUIRE(rows.size() >= 3);
	for (size_t i = 0; i < 3; ++i) {
		CHECK_MESSAGE(rows[i].title.rfind(std::to_string(i + 1) + ". ", 0) == 0, rows[i].title);
		const std::vector<lab::a11y::Element> tree = ui->elements(); // (one copy: each call makes a new one)
		const auto el = std::find_if(tree.begin(), tree.end(), [&](const lab::a11y::Element &e) { return e.name == "experiment:" + rows[i].id; });
		REQUIRE(el != tree.end());
		CHECK_MESSAGE(el->label.find(rows[i].title) != std::string::npos, "the row drawn says \"" << el->label << "\", not \"" << rows[i].title << "\"");
	}
	go("experiment:" + rows[1].id);
	ui->frame(1.0 / 60.0);
	REQUIRE_FALSE(rows[1].hints.empty());
	go("hint"); // the first hint asked is the one of the puzzle the row names
	ui->frame(1.0 / 60.0);
	CHECK(has(said(*ui, "hint:shown"), rows[1].hints[0]));
	CHECK_FALSE(has(said(*ui, "hint:shown"), rows[0].hints[0]));
}

// (Stage 1338, Playtest on bff954172) a pour by hand goes where the hand is: puzzle 1 played by a hand player's lines, the
// oil and water carried to cup C and poured there 1.5 s (Stage 1741: at the doubled pace of Stage 1673 that is the part of the pour that three seconds were before; three seconds pour the whole bottle), let go, the pointer at cup B half a second later and
// pressed four seconds. All of it went into C, the pointer over B; with 0.8 s it went into B (Stage 1741: delays 0.1 to 1 s are played). What C has is held to a
// play with no second press: what ran as it was let go dies away into C, and no more
TEST_CASE("puzzle help: at a person's pace: a second press over another cup as the first pour comes back pours into the cup under the hand, never the one it left (Stage 1338)") {
	const auto play = [](const char *move_s, bool again, double &c, double &b) {
		std::unique_ptr<lab::Ui> ui = screen();
		open_puzzle(*ui, "pour_apart");
		lab::HandPlayer h(std::move(ui), lab::TextLimits{}, "test");
		// (Stage 779: the cups found where the screen draws them, not at a view's fixed pixels: the closer view moved them;
		// the hand goes to the oil and water at a person's pace, the puzzle's view settled before they are found)
		const auto at = [&](const char *name) {
			float x = 0.0f, y = 0.0f;
			REQUIRE_MESSAGE(reach::locate(h.ui(), name, x, y), "not on the screen: " << name);
			return std::to_string(static_cast<int>(x)) + "," + std::to_string(static_cast<int>(y));
		};
		std::string all = h.act("wait 1"); // (the puzzle's view settled first: the cups found where they then stand)
		const std::string a = at("item:layers"), bb = at("item:cup_b"), cc = at("item:cup_c"); // (the oil and water, poured into C, then B)
		for (const std::string &line : { "move " + a + " in 0.5", std::string("click"), "move " + cc + " in 0.6", std::string("press"), std::string("wait 1.5"), std::string("release")  /* (Stage 1741: the pour is twice as quick since 1673: 1.5 s held is what 3 s was) */ }) {
			all += h.act(line);
		}
		double left = 0.0; // (Stage 1741: what the first pour leaves in the bottle as the second press begins: the second press has liquid to pour)
		for (const lab::ItemView &v : h.ui().lab().view().items) {
			left = v.id == "layers" ? v.liquid_ml : left;
		}
		if (again) {
			CHECK_MESSAGE(left > 5.0, "the first pour left " << left << " mL in the bottle: nothing for the second press to pour");
			for (const std::string &line : { "move " + bb + " in " + move_s, std::string("press"), std::string("wait 4"), std::string("release") }) {
				all += h.act(line);
			}
		}
		for (int k = 0; k < 4; ++k) { // (what its lip keeps drips on a while: each play waits it out alike; a wait ends at a notice)
			all += h.act("wait 6");
		}
		for (const lab::ItemView &v : h.ui().lab().view().items) {
			c = v.id == "cup_c" ? v.liquid_ml : c;
			b = v.id == "cup_b" ? v.liquid_ml : b;
		}
		return all;
	};
	double c0 = 0.0, b0 = 0.0;
	const std::string first = play("0", false, c0, b0);
	INFO("let go and left: C " << c0 << " mL, B " << b0 << "; told: " << first.substr(first.size() > 1500 ? first.size() - 1500 : 0));
	REQUIRE(c0 > 1.0);
	for (const char *move_s : { "0.5", "0.8", "0.2", "0.1", "0.3", "0.6", "1" }) {
		CAPTURE(move_s);
		double c = 0.0, b = 0.0;
		const std::string all = play(move_s, true, c, b);
		INFO("then C " << c << " mL, B " << b << " mL; told: " << all.substr(all.size() > 1500 ? all.size() - 1500 : 0));
		CHECK(c == doctest::Approx(c0).epsilon(0.01)); // nothing more into C than what ran as it was let go
		CHECK(b > 1.0);                                // and the second press poured into B
	}
}

// (Stage 1338, Playtest on bff954172) reset empties the hand: puzzle 1, the oil and water taken up, reset clicked, the acid
// clicked and cup A held five seconds: the acid was never taken up, and 77 mL of oil and water went into A
TEST_CASE("puzzle help: at a person's pace: reset with a beaker in hand leaves the hand empty; the next click takes up what it is on (Stage 1338)") {
	std::unique_ptr<lab::Ui> ui = screen();
	open_puzzle(*ui, "pour_apart");
	const auto ml = [&](const char *id) {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == id) {
				return v.liquid_ml;
			}
		}
		return -1.0;
	};
	const auto frames = [&](double s) {
		for (int i = 0; i < static_cast<int>(s * 60.0 + 0.5); ++i) {
			ui->frame(1.0 / 60.0);
		}
	};
	const double layers = ml("layers"), acid = ml("acid");
	REQUIRE(layers > 1.0);
	REQUIRE(acid > 1.0);
	click(*ui, "item:layers");
	frames(0.5);
	click(*ui, "reset");
	frames(0.5);
	click(*ui, "item:acid");
	frames(0.5);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:cup_a", x, y));
	for (int i = 1; i <= 30; ++i) { // (the hand to cup A over half a second)
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(x, y, true);
	frames(5.0);
	ui->pointer(x, y, false);
	frames(3.0);
	INFO("A " << ml("cup_a") << " mL, the acid " << ml("acid") << " (was " << acid << "), the layers " << ml("layers") << " (was " << layers << ")");
	CHECK(ml("layers") == doctest::Approx(layers).epsilon(0.01)); // none of the oil and water poured
	CHECK(ml("cup_a") > 1.0);                                    // the acid into A
	CHECK(ml("acid") < acid - 1.0);
}

// (Stage 1338, Playtest on bff954172) the cabinet's parts are named in the tree as under their boxes: puzzle 1's cabinet
// read six "item (no name)" and one "button (no name)", their names painted under them (the timer's, the tubing's)
TEST_CASE("puzzle help: at a person's pace: the cabinet opened, every part's box and the glass tubing's is named as it is painted (Stage 1338)") {
	std::unique_ptr<lab::Ui> ui = screen();
	open_puzzle(*ui, "pour_apart");
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "booknote:supplies", x, y));
	for (int i = 0; i < 20; ++i) { // (the hand on its booknote: the cabinet opens)
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
	}
	int parts = 0;
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name.rfind("drawer:", 0) == 0 || e.name == "tubing:new") {
			++parts;
			INFO(e.name << " reads \"" << e.label << "\"");
			CHECK(lab::a11y::named(e));
		}
	}
	CHECK(parts >= 2);
}

// (Stage 1374, Playtest on e609e6874) one_burner: the salt's cup carried onto the burner (meant to heat it) said "the burner
// burner is not lit", and, the burner lit, coloured its flame and said nothing; base_leaves' same gesture told how a vessel
// is heated. Now the refusal names the burner once and says how a vessel is heated; lit, the flame test is done unrefused
// (the screen's message is a refusal's: verify fails a play on any)
TEST_CASE("puzzle help: at a person's pace: a cup carried onto the burner out is told how a vessel is heated, the burner named once; lit, a flame test (Stage 1374)") {
	std::unique_ptr<lab::Ui> ui = screen();
	std::string chosen;
	REQUIRE_MESSAGE(ui->choose("one_burner", chosen), chosen); // (far down the puzzles' list: chosen by its name)
	ui->frame(1.0 / 60.0);
	lab::HandPlayer p(std::move(ui), lab::TextLimits{}, "test");
	const auto middle = [&](const std::string &name) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(reach::locate(p.ui(), name, x, y), "not on the screen: " << name);
		return std::to_string(static_cast<int>(x)) + "," + std::to_string(static_cast<int>(y));
	};
	const auto onto_burner = [&]() { // (Playtest's gesture: the salt's cup dragged onto the burner)
		p.act("move " + middle("item:salt") + " in 0.5");
		p.act("press");
		p.act("move " + middle("item:burner") + " in 0.8");
		const std::string told = p.act("release");
		p.act("wait 1");
		return told;
	};
	const std::string out = onto_burner();
	INFO("the burner out: " << out);
	CHECK(out.find("burner burner") == std::string::npos);
	CHECK(out.find("is not lit") != std::string::npos);
	CHECK(out.find("To heat a vessel, pick up the burner") != std::string::npos);
	std::string why;
	REQUIRE_MESSAGE(p.ui().lab().command(R"({"do": "valve", "burner": "burner", "to": 1.0})", why), why); // (opened: lit)
	p.act("wait 2");
	const std::string lit = onto_burner();
	INFO("the burner lit: " << lit);
	CHECK(lit.find("is not lit") == std::string::npos); // (a flame test, done: no refusal)
	CHECK(p.ui().message().empty());
}

// (Stage 1371, Playtest on e609e6874) a thing chosen, by a press that took it up and put it down or by the right button, and
// the hand pointing at another thing: that one is told as it is with nothing chosen, its label with it. Before, only the
// thing the details showed was told by its label, so once a cup had been put down pointing at the next said "Nothing
// that can be told changed" (Esc, or the right button on that very cup, brought it back; a press on the bare bench did not)
TEST_CASE("puzzle help: at a person's pace: after a cup is taken up and put down, pointing at another cup tells its label, as before anything was chosen (Stage 1371)") {
	std::unique_ptr<lab::Ui> ui = screen();
	open_puzzle(*ui, "one_cup_short");
	lab::HandPlayer p(std::move(ui), lab::TextLimits{}, "test");
	const auto middle = [&](const std::string &name) { // (where the screen has it: a hand points there)
		for (const lab::a11y::Element &e : p.ui().elements()) {
			if (e.name == name) {
				return std::to_string(static_cast<int>(e.x + e.w / 2)) + "," + std::to_string(static_cast<int>(e.y + e.h / 2));
			}
		}
		float x = 0.0f, y = 0.0f; // (a square of the bench: no element of its own)
		REQUIRE_MESSAGE(reach::locate(p.ui(), name, x, y), "not on the screen: " << name);
		return std::to_string(static_cast<int>(x)) + "," + std::to_string(static_cast<int>(y));
	};
	const auto value = [&](const std::string &name) {
		for (const lab::a11y::Element &e : p.ui().elements()) {
			if (e.name == name) {
				return e.value;
			}
		}
		return std::string();
	};
	const std::string c = middle("item:cup_c");
	const std::string first = p.act("move " + c + " in 0.5");
	INFO("cup C, nothing chosen: " << first);
	REQUIRE(first.find("\"cup C\"") != std::string::npos); // (Stage 1247 on main: the cups wear typed labels, "cup C" its told label, no longer "wants the oil")
	const std::string a_before = middle("item:cup_a");
	p.act("move " + a_before + " in 0.5");
	p.act("click"); // taken up,
	p.act("move " + middle("square:24,25") + " in 0.5"); // (a free square the closer opening view shows, Stage 1669: 20,18 lies outside it)
	p.act("click"); // and put down: chosen
	p.act("wait 0.5");
	CHECK_FALSE(p.ui().hand_busy()); // (Stage 1669: nothing in the hand, so the click put it down and did not begin a pour into cup B)
	CHECK(middle("item:cup_a") != a_before); // (and cup A stands on the new square, right and below where it was: 24,25 is clear of cups A, B and C)
	const std::string again = p.act("move " + c + " in 0.5");
	INFO("cup C, cup A chosen: " << again);
	CHECK(again.find("\"cup C\"") != std::string::npos);
	CHECK(again.find("Nothing that can be told changed") == std::string::npos);
	CHECK(value("item:cup_c").find("cup C") != std::string::npos);
}
