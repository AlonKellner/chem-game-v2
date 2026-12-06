// Accessibility (Stage 262, GAME_SPEC §13.18; §18 D28; the roadmap's T-COM-A11Y): the element tree is the screen's.
// Every element it lists is found by Ui::locate under its name within its rectangle, with a label; every name the
// screen shows (Ui::name_at over the screen) is in it.
#include "authoring.hpp"
#include "lab/a11y.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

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
std::string faults(lab::Ui &ui, const std::vector<Element> &tree, bool everything) {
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
			float x = 0, y = 0;
			if (!ui.locate("square:0,0", x, y) || !inside(e, x, y) || !ui.locate("square:" + std::to_string(e.cols - 1) + "," + std::to_string(e.rows - 1), x, y) ||
					!inside(e, x, y)) {
				out << e.name << ": its cells are not within it; ";
			}
			continue;
		}
		float x = 0, y = 0;
		if (!ui.locate(e.name, x, y)) {
			out << e.name << ": not located; ";
		} else if (!inside(e, x, y)) {
			out << e.name << ": located at " << x << "," << y << ", not within its rectangle; ";
		}
	}
	for (int y = 4; everything && y < 1080; y += 12) {
		for (int x = 4; x < 1920; x += 12) {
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

void listed(pupil::Pupil &p) {
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
}

} // namespace

TEST_CASE("a11y: the demo's screen as a tree: every element located within its rectangle and labelled, every name the screen shows in it; grouped by the screen's regions, the bench one grid (D28) (Stage 262)") {
	pupil::Pupil p;
	p.frames(2);
	const std::vector<Element> tree = p.ui->elements();
	REQUIRE(tree.size() > 20);
	if (std::getenv("A11Y_PRINT")) {
		for (const Element &e : tree) {
			MESSAGE(e.group << " | " << e.name << " | " << e.label << " | " << e.x << "," << e.y << " " << e.w << "x" << e.h);
		}
	}
	const std::string wrong = faults(*p.ui, tree, true);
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
	// an item: its id and kind in words
	const Element *flask = find(tree, "item:flask");
	REQUIRE(flask != nullptr);
	CHECK(flask->role == Role::Item);
	CHECK(flask->label == "flask, vessel");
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
		if (e.group != "notebook" && e.group != "top") {
			CHECK_MESSAGE(!(e.x + e.w / 2 > 860 && e.x + e.w / 2 < 1390 && e.y + e.h / 2 > 64), e.name << " (" << e.group << ") is under the notebook");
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
	const std::vector<Element> tree = p.ui->elements();
	REQUIRE(tree.size() > 40);
	const std::string wrong = faults(*p.ui, tree, true);
	CHECK_MESSAGE(wrong.empty(), wrong);
}

TEST_CASE("a11y: D28's self-test: a tree with an element's rectangle moved, a name left out, a label emptied, each found (Stage 262)") {
	pupil::Pupil p;
	p.frames(2);
	const std::vector<Element> tree = p.ui->elements();
	REQUIRE(faults(*p.ui, tree, true).empty());
	std::vector<Element> moved = tree;
	for (Element &e : moved) {
		if (e.name == "pause") {
			e.x += 300;
		}
	}
	CHECK(faults(*p.ui, moved, false).find("pause: located at") != std::string::npos);
	std::vector<Element> short_of = tree;
	std::erase_if(short_of, [](const Element &e) { return e.name == "pause"; });
	CHECK(faults(*p.ui, short_of, true).find("pause (at") != std::string::npos);
	std::vector<Element> unlabelled = tree;
	unlabelled[0].label.clear();
	CHECK(faults(*p.ui, unlabelled, false).find("no label") != std::string::npos);
}
