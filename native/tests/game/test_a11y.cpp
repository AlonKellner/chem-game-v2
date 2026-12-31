// Accessibility (Stage 262, GAME_SPEC §13.18; §18 D28; the roadmap's T-COM-A11Y): the element tree is the screen's.
// Every element it lists is found by Ui::locate under its name within its rectangle, with a label; every name the
// screen shows (Ui::name_at over the screen) is in it.
#include "authoring.hpp"
#include "lab/a11y.hpp"
#include "lab/play.hpp"
#include "lab/schema.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <algorithm>
#include "lab/hand_player.hpp"
#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

using lab::a11y::Element;
using lab::a11y::Role;

bool inside(const Element &e, float x, float y) {
	return x >= e.x - 1 && x <= e.x + e.w + 1 && y >= e.y - 1 && y <= e.y + e.h + 1;
}

// D28's tree half: what is wrong with a tree of this screen ("" nothing). `everything`: and every name the screen
// shows is in it (where nothing covers the lab: name_at knows no panel over it)
std::string faults(lab::Ui &ui, const std::vector<Element> &tree, bool everything, int step = 12) {
	std::ostringstream out;
	std::set<std::string> names;
	bool grid = false;
	for (const Element &e : tree) {
		names.insert(e.name);
		if (e.label.empty()) {
			out << e.name << ": no label; ";
		}
		if (e.role == Role::Grid) {
			grid = true;
			// (Stage 290) every cell on the screen within it, its corners' where the view shows them, and its middle's (a square's, where nothing stands there)
			float x = 0, y = 0;
			const std::string last = "square:" + std::to_string(e.cols - 1) + "," + std::to_string(e.rows - 1);
			const std::string middle = ui.name_at(e.x + e.w / 2, e.y + e.h / 2);
			if ((ui.locate("square:0,0", x, y) && !inside(e, x, y)) || (ui.locate(last, x, y) && !inside(e, x, y)) ||
					(middle.rfind("square:", 0) == 0 && (!ui.locate(middle, x, y) || !inside(e, x, y)))) {
				out << e.name << ": its cells are not within it; ";
			}
			continue;
		}
		float x = 0, y = 0;
		if (!ui.locate(e.name, x, y)) {
			if (e.name.rfind("tutorial:", 0) == 0 && e.actions.empty() && ui.name_at(e.x + e.w / 2, e.y + e.h / 2) == "booknote:details") {
				continue; // (Stage 679) the tutorial's words, the details shut: said at their booknote, nothing to point at
			}
			out << e.name << ": not located; ";
		} else if (!inside(e, x, y)) {
			out << e.name << ": located at " << x << "," << y << ", not within its rectangle; ";
		}
	}
	for (int y = 4; everything && y < 1080; y += step) {
		for (int x = 4; x < 1920; x += step) {
			std::string n = ui.name_at(static_cast<float>(x), static_cast<float>(y));
			if (n.empty() || n.rfind("tubing-point:", 0) == 0 || n.rfind("inner:", 0) == 0) {
				continue;
			}
			if (n.rfind("square:", 0) == 0) {
				if (!grid) {
					out << "the bench's squares: no grid; ";
					return out.str();
				}
				continue;
			}
			if ((n.find('@') != std::string::npos || n.rfind("speed:", 0) == 0) && names.count(n) == 0) {
				const std::string base = n.rfind("speed:", 0) == 0 ? std::string("speed") : n.substr(0, n.find('@'));
				bool found = false;
				for (const std::string &m : names) {
					found = found || m.rfind(base + "@", 0) == 0 || m.rfind(base + ":", 0) == 0 || m == base;
				}
				if (found) {
					continue;
				}
			}
			if (names.count(n) == 0) {
				out << n << " (at " << x << "," << y << "): not in the tree; ";
				names.insert(n); // (once)
			}
		}
	}
	return out.str();
}

std::set<std::string> groups_of(const std::vector<Element> &tree) {
	std::set<std::string> out;
	for (const Element &e : tree) {
		out.insert(e.group);
	}
	return out;
}

bool has(const std::vector<Element> &tree, const std::string &name) {
	return std::any_of(tree.begin(), tree.end(), [&](const Element &e) { return e.name == name; });
}

const Element *find(const std::vector<Element> &tree, const std::string &name) {
	for (const Element &e : tree) {
		if (e.name == name) {
			return &e;
		}
	}
	return nullptr;
}

// (Stage 679) the pointer away from every panel ("") or over a booknote, its panel open
const std::vector<std::string> PANELS{ "", "booknote:supplies", "booknote:storage", "booknote:details", "booknote:clock" }; // (Stage 779: the clock's menu)
void pointed(lab::Ui &ui, const std::string &note) {
	float x = 960.0f, y = 200.0f;
	if (!note.empty()) {
		REQUIRE_MESSAGE(reach::locate(ui, note, x, y), note);
	}
	ui.pointer(x, y, false);
	if (!note.empty()) {
		ui.hand_rests(lab::BOOKNOTE_REST_S); // (Stage 1326: rested on, its panel opens)
	}
}

// (Stage 679) the tree as each panel open in turn shows it, every element once, as the keys reach them all; the
// pointer away after
std::vector<Element> every_panel(lab::Ui &ui) {
	std::vector<Element> out;
	std::set<std::string> names;
	for (const std::string &note : PANELS) {
		pointed(ui, note);
		for (const Element &e : ui.elements()) {
			if (names.insert(e.name).second) {
				out.push_back(e);
			}
		}
	}
	pointed(ui, "");
	return out;
}

// (Stage 679) D28's tree half with each panel open in turn ("" each fine)
std::string faults_by_panel(lab::Ui &ui, bool everything, int step = 12) {
	std::string out;
	for (const std::string &note : PANELS) {
		pointed(ui, note);
		const std::string wrong = faults(ui, ui.elements(), everything, step);
		out += wrong.empty() ? std::string() : (note.empty() ? "none open" : note) + ": " + wrong;
	}
	pointed(ui, "");
	return out;
}

// (Stage 679) where a name is, as a hand finds it: over a booknote where its panel is shut
bool reach_any(lab::Ui &ui, const std::string &name, float &x, float &y) {
	for (const std::string &note : PANELS) {
		pointed(ui, note);
		if (ui.locate(name, x, y)) {
			return true;
		}
	}
	return false;
}

void listed(pupil::Pupil &p) {
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
}

} // namespace

TEST_CASE("a11y: the demo's screen as a tree: every element located within its rectangle and labelled, every name the screen shows in it; grouped by the screen's regions, the bench one grid (D28) (Stage 262)") {
	pupil::Pupil p;
	p.frames(2);
	const std::vector<Element> tree = every_panel(*p.ui);
	REQUIRE(tree.size() > 20);
	if (std::getenv("A11Y_PRINT")) {
		for (const Element &e : tree) {
			MESSAGE(e.group << " | " << e.name << " | " << e.label << " | " << e.x << "," << e.y << " " << e.w << "x" << e.h);
		}
	}
	const std::string wrong = faults_by_panel(*p.ui, true);
	CHECK_MESSAGE(wrong.empty(), wrong);
	const std::set<std::string> groups = groups_of(tree);
	for (const char *g : { "top", "cabinet", "cabinet tabs", "bench", "storage", "tutorial" }) {
		CHECK_MESSAGE(groups.count(g) == 1, std::string(g));
	}
	const Element *pause = find(tree, "pause");
	REQUIRE(pause != nullptr);
	CHECK(pause->role == Role::Button);
	CHECK(pause->group == "top");
	const Element *bench = find(tree, "square:");
	REQUIRE(bench != nullptr);
	CHECK(bench->role == Role::Grid);
	CHECK(bench->cols == 56);
	CHECK(bench->rows == 30);
	// an item: its id and what it is, in words (Stage 688: a vessel's glassware)
	const Element *flask = find(tree, "item:flask");
	REQUIRE(flask != nullptr);
	CHECK(flask->role == Role::Item);
	CHECK(flask->label == "flask, conical flask");
	CHECK(flask->group == "cabinet");
	const Element *speed = find(tree, "speed:1");
	REQUIRE(speed != nullptr);
	CHECK(speed->role == Role::Slider);
	// the JSON the C API gives: one entry an element
	const nlohmann::json j = nlohmann::json::parse(lab::a11y::to_json(tree));
	CHECK(j.size() == tree.size());
	CHECK(j.at(0).contains("rect"));
}

TEST_CASE("a11y: the tree follows the layer a press reaches: the list over the lab (its rows, its packs, its settings, the library) and none of the lab's; an open notebook covers what lies under it (D28) (Stage 262)") {
	pupil::Pupil p;
	listed(p);
	p.click("menu:experiments");
	p.frames(2);
	std::vector<Element> tree = p.ui->elements();
	CHECK_MESSAGE(faults(*p.ui, tree, false).empty(), faults(*p.ui, tree, false));
	CHECK(has(tree, "experiments:search"));
	CHECK(has(tree, "menu:packs"));
	CHECK_FALSE(has(tree, "pause"));
	CHECK_FALSE(has(tree, "square:"));
	CHECK(std::any_of(tree.begin(), tree.end(), [](const Element &e) { return e.name.rfind("experiment:", 0) == 0 && e.group == "list rows" && e.role == Role::Row; }));
	const Element *search = find(tree, "experiments:search");
	REQUIRE(search != nullptr);
	CHECK(search->role == Role::TextField);
	for (const char *panel : { "menu:packs", "menu:settings", "menu:replays" }) {
		p.click(panel);
		p.frames(2);
		tree = p.ui->elements();
		const std::string wrong = faults(*p.ui, tree, false);
		CHECK_MESSAGE(wrong.empty(), panel << ": " << wrong);
		p.click(panel); // (closed again, or the list again)
		p.frames(2);
	}
	p.click("menu:settings");
	p.frames(2);
	tree = p.ui->elements();
	CHECK(has(tree, "settings:name"));
	CHECK(has(tree, "settings:journals"));
	p.click("menu:experiments"); // (the list closed: the lab again)
	p.frames(2);
	tree = p.ui->elements();
	CHECK(has(tree, "pause"));
	CHECK_FALSE(has(tree, "experiments:search"));
	// the notebook open: what it covers of the bench left out, its own in it
	p.click("notebook");
	p.frames(2);
	tree = p.ui->elements();
	CHECK(groups_of(tree).count("notebook") == 1);
	for (const Element &e : tree) {
		if (e.group != "notebook" && e.group != "top" && e.role != Role::Grid) { // (Stage 679: the bench's grid all the room, partly under it)
			CHECK_MESSAGE(!(e.x + e.w / 2 > 736 && e.x + e.w / 2 < 1266 && e.y + e.h / 2 > 64), e.name << " (" << e.group << ") is under the notebook");
		}
	}
}

TEST_CASE("a11y: the author's screen, its palette every kind in the cabinet: every element located and labelled (D28) (Stage 262)") {
	pupil::Pupil p;
	listed(p);
	p.click("menu:experiments");
	p.frames(2);
	p.click("menu:author:new");
	p.frames(3);
	const std::vector<Element> tree = every_panel(*p.ui);
	REQUIRE(tree.size() > 40);
	const std::string wrong = faults_by_panel(*p.ui, true, 20);
	CHECK_MESSAGE(wrong.empty(), wrong);
}

TEST_CASE("a11y: D28's self-test: a tree with an element's rectangle moved, a name left out, a label emptied, each found (Stage 262)") {
	pupil::Pupil p;
	p.frames(2);
	pointed(*p.ui, "booknote:clock"); // (Stage 779: the clock's menu open, its pause in the tree)
	const std::vector<Element> tree = p.ui->elements();
	REQUIRE(faults(*p.ui, tree, true, 20).empty());
	std::vector<Element> moved = tree;
	for (Element &e : moved) {
		if (e.name == "pause") {
			e.x += 300;
		}
	}
	CHECK(faults(*p.ui, moved, false).find("pause: located at") != std::string::npos);
	std::vector<Element> short_of = tree;
	std::erase_if(short_of, [](const Element &e) { return e.name == "pause"; });
	CHECK(faults(*p.ui, short_of, true, 20).find("pause (at") != std::string::npos);
	std::vector<Element> unlabelled = tree;
	unlabelled[0].label.clear();
	CHECK(faults(*p.ui, unlabelled, false).find("no label") != std::string::npos);
}

namespace {

// what the screen says: every text it draws, in order
std::string screen_text(lab::Ui &ui) {
	const lab::DrawList &d = ui.draw();
	std::string out;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text) {
			out.append(d.text.data() + c.first, static_cast<size_t>(c.count));
			out += '|';
		}
	}
	return out;
}

// D28's keys half: an element pressed by the keyboard (focused, then Enter; a field focused) against a click at its
// centre, each on a screen of its own made the same way: "" the same lab and screen after, else what differs
std::string pressed_alike(const std::string &by_key, const std::string &by_click, const std::function<void(pupil::Pupil &)> &made) {
	pupil::Pupil a, b;
	made(a);
	made(b);
	a.ui->focus(by_key);
	if (a.ui->focused() == by_key && b.ui->elements().size() > 0) {
		const std::vector<Element> tree = a.ui->elements();
		const Element *e = find(tree, by_key);
		if (e != nullptr && e->role != Role::TextField) {
			a.ui->key(lab::Ui::KeyEnter);
		}
	}
	float x = 0, y = 0;
	if (!reach_any(*b.ui, by_click, x, y)) { // (Stage 679: over its booknote, where its panel is shut)
		return by_click + ": not located";
	}
	b.ui->pointer(x, y, false);
	b.ui->pointer(x, y, true);
	b.ui->pointer(x, y, false);
	a.frames(2);
	b.frames(2);
	if (a.ui->lab().digest() != b.ui->lab().digest()) {
		return by_key + ": another lab";
	}
	return screen_text(*a.ui) == screen_text(*b.ui) ? std::string() : by_key + ": another screen";
}

const std::function<void(pupil::Pupil &)> demo = [](pupil::Pupil &p) { p.frames(2); };

} // namespace

TEST_CASE("a11y: Tab and Shift+Tab reach every control and each grid's group once, round to where they began; the arrows within a group; the ring drawn at the focus, gone at a pointer's press (D28) (Stage 262)") {
	pupil::Pupil p;
	p.frames(2);
	const std::vector<Element> tree = every_panel(*p.ui); // (Stage 679: the keys reach a shut panel's, opening it)
	std::set<std::string> controls, grids;
	for (const Element &e : tree) {
		if (e.actions.empty() && e.name != "tutorial:card") {
			continue; // (Stage 685: the tutorial's words, one stop: its card)
		}
		(e.group == "bench" || e.group == "cabinet" || e.group == "storage" || e.group == "cabinet tabs" ? grids : controls).insert(e.group == "bench" || e.group == "cabinet" || e.group == "storage" || e.group == "cabinet tabs" ? e.group : e.name);
	}
	std::vector<std::string> path;
	std::set<std::string> reached_groups, reached;
	// (Stage 779: the clock's menu opened by its booknote's stop, its controls in the ring after it: round until the first
	// comes again, at most twice the stops counted)
	for (size_t k = 0; k < 2 * (controls.size() + grids.size()); ++k) {
		p.ui->key(lab::Ui::KeyTab);
		if (!path.empty() && p.ui->focused() == path.front()) {
			p.ui->key(lab::Ui::KeyBackTab); // (back to the last, as it was)
			break;
		}
		path.push_back(p.ui->focused());
		reached.insert(p.ui->focused());
		for (const Element &e : p.ui->elements()) {
			if (e.name == p.ui->focused() || (e.name == "square:" && p.ui->focused().rfind("square:", 0) == 0)) {
				reached_groups.insert(e.group);
			}
		}
	}
	for (const std::string &c : controls) {
		CHECK_MESSAGE(reached.count(c) == 1, c << " not reached by Tab");
	}
	for (const std::string &g : grids) {
		CHECK_MESSAGE(reached_groups.count(g) == 1, g << " not reached by Tab");
	}
	p.ui->key(lab::Ui::KeyTab);
	if (p.ui->focused() != path.front()) { // (what went round, and what was counted to)
		std::string went, counted;
		for (const std::string &n : path) {
			went += " " + n;
		}
		for (const std::string &n : controls) {
			counted += " " + n;
		}
		MESSAGE("Tab went:" << went << "\ncontrols:" << counted << "\nthen: " << p.ui->focused());
	}
	CHECK(p.ui->focused() == path.front()); // (round)
	p.ui->key(lab::Ui::KeyBackTab);
	CHECK(p.ui->focused() == path.back());
	// said as it moved
	CHECK_FALSE(p.ui->take_spoken().empty());
	CHECK(p.ui->take_spoken().empty());
	// the bench: square by square
	p.ui->focus("square:5,5");
	p.ui->key(lab::Ui::KeyRight);
	p.ui->key(lab::Ui::KeyRight);
	p.ui->key(lab::Ui::KeyDown);
	CHECK(p.ui->focused() == "square:7,6");
	CHECK(p.ui->take_spoken() == "square 7 6");
	// the cabinet: from box to box
	p.ui->focus("item:flask");
	p.ui->key(lab::Ui::KeyDown);
	CHECK(p.ui->focused().rfind("item:", 0) == 0);
	CHECK(p.ui->focused() != "item:flask");
	// the ring: drawn at the focus, over everything; a pointer's press takes it away
	const auto ring = [&] {
		const lab::DrawList &d = p.ui->draw();
		return std::any_of(d.commands.begin(), d.commands.end(), [](const lab::DrawCommand &c) { return c.type == lab::DrawCommand::Outline && c.width == 3.5f; });
	};
	CHECK(ring());
	p.ui->pointer(1700, 900, true);
	p.ui->pointer(1700, 900, false);
	CHECK_FALSE(ring());
}

TEST_CASE("a11y: the flask taken from the cabinet and set on the bench by keys alone, as two clicks set it (D28) (Stage 262)") {
	pupil::Pupil a("data/benches/lab.json", "data/tutorials/demo.json", false), b("data/benches/lab.json", "data/tutorials/demo.json", false); // (not strict: any gesture)
	a.frames(2);
	b.frames(2);
	a.ui->focus("item:flask");
	a.frames(1);
	a.ui->key(lab::Ui::KeyEnter); // (picked up)
	a.frames(1);
	a.ui->focus("square:20,10");
	a.ui->key(lab::Ui::KeyLeft);
	a.frames(1);
	a.ui->key(lab::Ui::KeyText, ' '); // (put down, a space as Enter)
	a.frames(1);
	a.frames(2); // (as many frames as the hand's)
	// (by hand: the pointer moved there, pressed and let go, at each)
	for (const char *at : { "item:flask", "square:19,10" }) {
		float x = 0, y = 0;
		REQUIRE(reach_any(*b.ui, at, x, y)); // (Stage 679: over Supplies' booknote first)
		b.ui->pointer(x, y, false);
		b.frames(1);
		b.ui->pointer(x, y, true);
		b.ui->pointer(x, y, false);
		b.frames(1);
	}
	b.frames(2);
	CHECK(a.item("flask").place == "bench");
	CHECK(a.item("flask").col == b.item("flask").col);
	CHECK(a.item("flask").row == b.item("flask").row);
	CHECK(a.ui->lab().digest() == b.ui->lab().digest());
}

TEST_CASE("a11y: every element of the demo's screen pressed by the keyboard does what a click at its centre does, lab and screen; D28's self-test: a press sent elsewhere is found (Stage 262)") {
	pupil::Pupil p;
	p.frames(2);
	int pressed = 0;
	for (const Element &e : every_panel(*p.ui)) {
		if (e.role == Role::Grid || e.role == Role::Region) {
			continue;
		}
		const std::string differs = pressed_alike(e.name, e.name, demo);
		CHECK_MESSAGE(differs.empty(), differs);
		++pressed;
	}
	CHECK(pressed > 30);
	CHECK_FALSE(pressed_alike("pause", "notices", demo).empty());
}

TEST_CASE("a11y: \"read aloud\" in the settings, kept (chem-settings/1 speak); what is said as the focus moves; an element pressed by its name as a screen reader presses it (Stage 262)") {
	pupil::Pupil p;
	listed(p);
	std::string why;
	CHECK_FALSE(p.ui->speak());
	p.click("menu:experiments");
	p.click("menu:settings");
	p.frames(2);
	CHECK(p.drawn("read aloud: off"));
	p.ui->take_settings_changed();
	p.click("settings:speak");
	p.frames(2);
	CHECK(p.ui->speak());
	CHECK(p.drawn("read aloud: on"));
	CHECK(p.ui->take_settings_changed());
	const nlohmann::json kept = nlohmann::json::parse(p.ui->settings());
	CHECK_MESSAGE(lab::schema::check(kept.dump(), "chem-settings/1", why), why);
	CHECK(kept.at("speak") == true);
	pupil::Pupil q;
	REQUIRE_MESSAGE(q.ui->set_settings(kept.dump(), why), why);
	CHECK(q.ui->speak());
	// said as the focus comes: its label and role, and its state
	q.ui->focus("pause");
	CHECK(q.ui->take_spoken() == "pause, button");
	q.ui->focus("tab:all");
	CHECK(q.ui->take_spoken() == "all, tab, selected");
	// pressed by name: as a click
	const std::string before = screen_text(*q.ui);
	CHECK(q.ui->press("notebook"));
	q.frames(2);
	CHECK(screen_text(*q.ui) != before);
	CHECK(q.ui->focused() == "notebook");
	CHECK_FALSE(q.ui->press("menu:packs")); // (the list closed: not on the screen)
}

TEST_CASE("a11y: the fizz experiment played to its end by the keyboard alone at a person's pace, strict (data/plays/keyboard.json): Tab, the arrows, Enter and Shift+Enter; a held thing no stop of Tab's; a play's keys refused where they mix with a pointer's (D28) (Stage 262)") {
	pupil::Pupil p("data/benches/fizz.json", "data/tutorials/fizz.json");
	lab::Play play;
	std::string why;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/keyboard.json"), play, why), why);
	std::map<std::string, std::string> focus_at; // the focus at each mark's end
	std::string spoken_faster;
	for (int i = 0; i < 4000 && play.next(*p.ui); ++i) {
		p.ui->frame(1.0 / 60.0);
		focus_at[play.mark()] = p.ui->focused();
		const std::string said = p.ui->take_spoken();
		if (play.mark() == "ten times as fast" && !said.empty()) {
			spoken_faster = said;
		}
	}
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), "not reached: " << play.missed());
	CHECK_MESSAGE(play.refused().empty(), play.refused());
	CHECK(p.ui->tutorial()->view().state == lab::TutorialView::Complete);
	CHECK(p.grams("balloon", "carbon_dioxide") > 0.05);
	CHECK(focus_at["to tip it in"] == "panel:tip:malachite");
	CHECK(focus_at["the balloon to the bench"].rfind("square:", 0) == 0); // (the bench reached with the balloon in hand)
	CHECK(spoken_faster == "speed, 10x");
	CHECK(p.ui->speed() == doctest::Approx(10.0));
	// the format's own refusals: a key not pressed, keys with a pointer's place, "until" without a key
	for (const char *bad : { R"({"format":"chem-play/1","steps":[{"key":"f13"}]})", R"({"format":"chem-play/1","steps":[{"key":"tab","to":"pause"}]})",
		     R"({"format":"chem-play/1","steps":[{"until":"bench"}]})", R"({"format":"chem-play/1","steps":[{"arrows_to":"item:jar","button":"click"}]})" }) {
		lab::Play refused;
		CHECK_MESSAGE(!lab::Play::read(bad, refused, why), bad);
	}
}

namespace {

// (Stage 685) what is wrong with the tree's words of the tutorial P plays now ("" nothing): the card holds the step's text
// alone, its heading the step's title, and every check has its element, on where it is done
std::string words_wrong(lab::Ui &ui, const std::vector<Element> &tree) {
	const lab::TutorialView &t = ui.tutorial()->view();
	const Element *card = find(tree, "tutorial:card");
	if (card == nullptr) {
		return "no card";
	}
	std::ostringstream out;
	if (t.state == lab::TutorialView::Running) {
		if (card->value != t.text || t.text.empty()) {
			out << "the card says \"" << card->value << "\", the step \"" << t.text << "\"; ";
		}
		if (card->label.find(t.title) == std::string::npos) {
			out << "its heading \"" << card->label << "\" lacks \"" << t.title << "\"; ";
		}
		const Element *why = find(tree, "tutorial:why");
		if (t.why.empty() ? why != nullptr : why == nullptr || why->value != t.why) {
			out << "why is not said; ";
		}
	}
	for (size_t k = 0; t.state != lab::TutorialView::Failed && k < t.checks.size(); ++k) {
		const Element *c = find(tree, "tutorial:check:" + std::to_string(k));
		if (c == nullptr || c->label != t.checks[k].text || ((c->state & lab::a11y::On) != 0) != t.checks[k].done) {
			out << "check " << k << "; ";
		}
	}
	return out.str();
}

int times(const std::string &s, const std::string &what) {
	int n = 0;
	for (size_t at = s.find(what); !what.empty() && at != std::string::npos; at = s.find(what, at + what.size())) {
		++n;
	}
	return n;
}

} // namespace

TEST_CASE("a11y: a tutorial's words in the tree at every step, the step's text apart from its checks, and each step said once as it comes, the pointer's gestures or none (fizz and titration, played to their ends) (Stage 685)") {
	for (const char *id : { "fizz", "titration" }) {
		pupil::Pupil p(std::string("data/benches/") + id + ".json", std::string("data/tutorials/") + id + ".json");
		std::string said;
		std::vector<std::string> texts; // (the steps' texts as they came)
		int last = -1;
		const auto look = [&] {
			const lab::TutorialView &t = p.ui->tutorial()->view();
			const std::string wrong = words_wrong(*p.ui, p.ui->elements());
			REQUIRE_MESSAGE(wrong.empty(), id << ", step " << t.step << ": " << wrong);
			said += p.ui->take_spoken() + "\n";
			if (t.state == lab::TutorialView::Running && t.step != last) {
				last = t.step;
				texts.push_back(t.text);
			}
		};
		p.frames(1);
		look();
		CHECK_MESSAGE(times(said, texts.front()) == 1, id << ": the first step not said as it opens");
		for (int guard = 0; guard < 400 && p.ui->tutorial()->view().state == lab::TutorialView::Running; ++guard) {
			const int step = p.ui->tutorial()->view().step;
			for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p.ui->tutorial()->gestures())) {
				p.play(g);
				if (p.ui->tutorial()->view().step != step) {
					break;
				}
			}
			p.frames(1);
			look();
			if (p.ui->tutorial()->waiting()) {
				p.resume();
				p.watch([&] { return p.ui->tutorial()->view().step != step || p.ui->tutorial()->view().state != lab::TutorialView::Running; }, 36000.0, 0.25);
				p.frames(1);
				look();
			}
		}
		REQUIRE(p.ui->tutorial()->view().state == lab::TutorialView::Complete);
		CHECK(find(p.ui->elements(), "tutorial:card")->label == "Tutorial complete");
		CHECK(times(said, "Tutorial complete") == 1);
		CHECK(static_cast<int>(texts.size()) >= p.ui->tutorial()->view().steps - 1); // (a step passed within another's frame is not stood at)
		for (const std::string &t : std::set<std::string>(texts.begin(), texts.end())) {
			CHECK_MESSAGE(times(said, t) == std::count(texts.begin(), texts.end(), t), id << ": \"" << t << "\" said " << times(said, t) << " times");
		}
	}
}

TEST_CASE("a11y: the tutorial's card is one stop of Tab's that reads all of it again; its words found by Ui::locate, gone with the tutorial and under the list; words_wrong's self-test (D28) (Stage 685)") {
	pupil::Pupil p("data/benches/fizz.json", "data/tutorials/fizz.json");
	p.frames(2);
	p.ui->take_spoken();
	const std::vector<Element> tree = p.ui->elements();
	CHECK_MESSAGE(faults(*p.ui, tree, true).empty(), faults(*p.ui, tree, true));
	const lab::TutorialView t = p.ui->tutorial()->view();
	p.ui->focus("tutorial:card");
	const std::string all = p.ui->take_spoken();
	CHECK(all.rfind("Step 1 of 3: " + t.title + ". " + t.text, 0) == 0);
	CHECK(all.find(t.why) != std::string::npos);
	CHECK(all.find("The clock waits for you.") != std::string::npos);
	CHECK(all.find(t.checks.front().text + ": to do") != std::string::npos);
	p.frames(120);
	CHECK(p.ui->take_spoken().empty()); // (said once)
	// a checked tree with a word of its card changed, a check's state turned, the card left out: each found
	REQUIRE(words_wrong(*p.ui, tree).empty());
	std::vector<Element> bad = tree;
	for (Element &e : bad) {
		e.value += e.name == "tutorial:card" ? "x" : "";
	}
	CHECK(words_wrong(*p.ui, bad).find("the card says") != std::string::npos);
	bad = tree;
	for (Element &e : bad) {
		e.state ^= e.name == "tutorial:check:0" ? lab::a11y::On : 0u;
	}
	CHECK(words_wrong(*p.ui, bad) == "check 0; ");
	std::erase_if(bad, [](const Element &e) { return e.name == "tutorial:card"; });
	CHECK(words_wrong(*p.ui, bad) == "no card");
	// under the list: the list's alone, and the step not said again as the lab comes back
	listed(p);
	p.click("menu:experiments");
	p.frames(2);
	CHECK_FALSE(has(p.ui->elements(), "tutorial:card"));
	p.click("menu:experiments");
	p.frames(2);
	CHECK(has(p.ui->elements(), "tutorial:card"));
	float x = 0, y = 0;
	CHECK_FALSE(p.ui->locate("tutorial:check:99", x, y));
	CHECK_FALSE(p.ui->locate("tutorial:nothing", x, y));
}

TEST_CASE("a11y: a vessel's value in the tree is what the readout draws of it, through the one door: by instruments and without, a thermometer's, a label's (Stage 679)") {
	for (const char *bench : { "data/benches/titration.json", "data/benches/fizz.json", "data/benches/thermometer.json" }) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read(bench), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->set_standing_tags(false); // (Stage 1792: the standing tags and title are told whole and drawn in pieces; this test is the readout's)
		ui->frame(1.0 / 60.0);
		float nx = 0, ny = 0;
		REQUIRE(ui->locate("booknote:details", nx, ny));
		ui->pointer(nx, ny, true); // (the details pinned open: what the readout draws on the screen)
		ui->pointer(nx, ny, false);
		ui->frame(1.0 / 60.0);
		int told = 0;
		for (const Element &item : ui->elements()) {
			if (item.name.rfind("item:", 0) != 0 || item.name.find('@') != std::string::npos) {
				continue;
			}
			float x = 0, y = 0;
			if (!ui->locate(item.name, x, y)) {
				continue;
			}
			ui->pointer(x, y, false);
			ui->frame(1.0 / 60.0);
			const std::vector<Element> tree = ui->elements();
			const Element *e = find(tree, item.name);
			REQUIRE(e != nullptr);
			if (e->value.empty()) {
				continue;
			}
			const std::string drawn = "|" + screen_text(*ui);
			std::string part, value = e->value.substr(0, e->value.find("; colour: "));
			for (std::istringstream in(value); std::getline(in, part, ';');) {
				part.erase(0, part.find_first_not_of(' '));
				// (Stage 1163) a name in quotes is drawn over as many lines as it takes, one under the other: those lines, whole
				bool shown = drawn.find("|" + part + "|") != std::string::npos;
				if (!shown && part.size() > 2 && part.front() == '"' && part.back() == '"') {
					std::string lines = drawn;
					std::replace(lines.begin(), lines.end(), '|', ' ');
					const size_t at = lines.find(" " + part + " ");
					shown = at != std::string::npos && drawn[at] == '|' && drawn[at + part.size() + 1] == '|';
				}
				CHECK_MESSAGE(shown, std::string(bench) << " " << item.name << ": \"" << part << "\" not drawn");
			}
			++told;
		}
		MESSAGE(std::string(bench) << ": " << told << " vessels told");
		CHECK(told > 0);
	}
}

// (Stage 1403, Playtest on a01ebe8a8: standard_addition, "Fe = 0.05" written, the notebook's "export" read "export 0.05
// (written)") the notebook's table begins under its erase and export buttons: no entry drawn over them, each told as it is
TEST_CASE("a11y: at a person's pace, a notebook entry is not drawn over its erase and export buttons: each is told by its own word (Stage 1403)") {
	pupil::Pupil q;
	std::string why;
	REQUIRE_MESSAGE(q.ui->lab().command(R"({"do": "note", "label": "Fe", "value": 0.05})", why), why);
	REQUIRE_MESSAGE(q.ui->lab().command(R"({"do": "note", "label": "conc", "value": 0.1, "unit": "M"})", why), why);
	q.frames(2);
	lab::HandPlayer p(std::move(q.ui), lab::TextLimits{}, "test");
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(p.ui(), "booknote:clock", x, y)); // (Stage 779) the notebook in the clock's menu: its pill first
	p.act("move " + std::to_string(static_cast<int>(x)) + "," + std::to_string(static_cast<int>(y)) + " in 0.4");
	p.act("wait 0.4");
	REQUIRE(reach::locate(p.ui(), "notebook", x, y));
	p.act("move " + std::to_string(static_cast<int>(x)) + "," + std::to_string(static_cast<int>(y)) + " in 0.6");
	p.act("click");
	p.act("wait 0.5");
	int seen = 0;
	for (const Element &e : p.ui().elements()) {
		if (e.name == "notebook:export" || e.name == "notebook:erase") {
			++seen;
			CHECK_MESSAGE(e.label == e.name.substr(9), e.name << " reads \"" << e.label << "\"");
		}
	}
	CHECK(seen == 2);
}
