// (Stage 1781, GAME_SPEC §13.5, the user's invariant, catalogue GL1) every goal has a goal label that can be seen on the
// screen: told, inside it, and under nothing (the checklist, the help tab or card). A goal with no item is owed (below)
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "puzzle_lists.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdio>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

struct Box {
	float x, y, w, h;
};

bool meets(const Box &a, const Box &b) {
	return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

// (Stage 1799) a goal on a rectangle (a sized mark): its label stands at the rectangle, not at the vessel
bool on_rectangle(const nlohmann::json &bench, const nlohmann::json &g) {
	for (const nlohmann::json &t : g.value("terms", nlohmann::json::array())) {
		if (t["quantity"].value("what", "") != "on_mark") {
			continue;
		}
		for (const nlohmann::json &i : bench["items"]) {
			if (i.value("id", "") == t["quantity"].value("measure", "") && i.contains("size") && (i["size"][0].get<int>() > 1 || i["size"][1].get<int>() > 1)) {
				return true;
			}
		}
	}
	return false;
}

// (Stage 1799) the labels of goals on rectangles: each touches its own rectangle or stands within 45 px of its edge, lies on no vessel and on no
// other rectangle, and under no checklist row or help tab (the cabinet: the callers' own rule)
std::vector<std::string> rectangle_label_faults(const nlohmann::json &bench, const std::vector<lab::a11y::Element> &tree) {
	std::vector<std::string> out;
	const auto box_of = [&](const std::string &name) {
		for (const lab::a11y::Element &e : tree) {
			if (e.name == name) {
				return Box{ e.x, e.y, e.w, e.h };
			}
		}
		return Box{ 0, 0, 0, 0 };
	};
	for (const nlohmann::json &g : bench["goals"]) {
		if (!on_rectangle(bench, g)) {
			continue;
		}
		std::string mark;
		for (const nlohmann::json &t : g["terms"]) {
			mark = t["quantity"].value("what", "") == "on_mark" ? t["quantity"]["measure"].get<std::string>() : mark;
		}
		const std::string id = g["id"].get<std::string>();
		const Box r = box_of("item:" + mark);
		bool told = false;
		for (const lab::a11y::Element &e : tree) {
			if (e.name.rfind("label:" + mark + ":goal", 0) != 0 || e.label.empty()) {
				continue;
			}
			told = true;
			const Box b{ e.x, e.y, e.w, e.h };
			// (its stack: the rectangle's own name "A" stands on the first line, the goal's label under it)
			float top = b.y;
			for (const lab::a11y::Element &n : tree) {
				if (n.name.rfind("label:" + mark + ":", 0) == 0 && !n.label.empty()) {
					top = std::min(top, n.y);
				}
			}
			if (!meets(Box{ b.x, top, b.w, b.y + b.h - top }, Box{ r.x - 45.0f, r.y - 45.0f, r.w + 90.0f, r.h + 90.0f })) {
				out.push_back(id + ": its label " + e.name + " is not at its rectangle " + mark);
			}
			for (const nlohmann::json &i : bench["items"]) {
				const std::string kind = i.value("kind", ""), oid = i["id"].get<std::string>();
				const bool other_rect = kind == "mark" && oid != mark && i.contains("size") && (i["size"][0].get<int>() > 1 || i["size"][1].get<int>() > 1);
				if (kind == "vessel" || kind == "balloon" || other_rect) {
					const Box o = box_of("item:" + oid);
					if (o.w > 0 && meets(b, o)) {
						out.push_back(id + ": its label " + e.name + " lies on " + oid);
					}
				}
			}
			for (const lab::a11y::Element &o : tree) {
				if ((o.name.rfind("goals:", 0) == 0 || o.name == "booknote:help") && meets(b, Box{ o.x, o.y, o.w, o.h })) {
					out.push_back(id + ": its label " + e.name + " lies under the checklist or the help tab");
				}
			}
		}
		if (!told) {
			out.push_back(id + ": no goal label of " + mark + " is told");
		}
	}
	return out;
}

// GL1: what is wrong with the goal labels of a bench as the screen shows it. `tree` is the UI's element list.
std::vector<std::string> goal_label_faults(const nlohmann::json &bench, const std::vector<lab::a11y::Element> &tree) {
	std::vector<std::string> out;
	std::vector<Box> over; // what a label may not lie under: the checklist's rows, the help tab
	for (const lab::a11y::Element &e : tree) {
		if (e.name.rfind("goals:", 0) == 0 || e.name == "booknote:help") {
			over.push_back(Box{ e.x, e.y, e.w, e.h });
		}
	}
	std::map<std::string, int> wanted; // (a vessel with several goals wears a label for each)
	for (const nlohmann::json &g : bench["goals"]) {
		if (g.contains("item") && !on_rectangle(bench, g)) {
			++wanted[g["item"].get<std::string>()];
		}
	}
	std::map<std::string, int> seen; // goal labels told, by item
	for (const lab::a11y::Element &e : tree) {
		if (e.name.rfind("label:", 0) == 0 && !e.label.empty()) {
			const size_t c = e.name.find(':', 6);
			if (c != std::string::npos && e.name.compare(c, 5, ":goal") == 0) {
				++seen[e.name.substr(6, c - 6)];
			}
		}
	}
	for (const nlohmann::json &g : bench["goals"]) {
		const std::string id = g["id"].get<std::string>();
		if (!g.contains("item") || on_rectangle(bench, g)) {
			continue; // (owed: a goal handed in to a slot, or checked anywhere on the bench: the next parts of Stage 1781)
		}
		const std::string item = g["item"].get<std::string>();
		bool told = false;
		for (const lab::a11y::Element &e : tree) {
			if (e.name.rfind("label:" + item + ":goal", 0) != 0 || e.label.empty()) {
				continue;
			}
			told = true;
			const Box b{ e.x, e.y, e.w, e.h };
			// (the inbox's one rule) over its OWN mouth, at least its tab's width of it, and over no other vessel's mouth just below it;
			// a vessel behind the cabinet has the short form at the cabinet's edge, where only the second holds
			const lab::a11y::Element *own = nullptr;
			const lab::a11y::Element *cabinet = nullptr;
			for (const lab::a11y::Element &o : tree) {
				own = o.name == "item:" + item ? &o : own;
				cabinet = o.name == "cabinet" ? &o : cabinet;
			}
			const bool hidden = own != nullptr && cabinet != nullptr && own->x + own->w / 2 > cabinet->x && own->x + own->w / 2 < cabinet->x + cabinet->w;
			bool behind = hidden || cabinet != nullptr; // (with the cabinet open the displaced short forms push the rest along: owed to part 2)
			for (const lab::a11y::Element &o : tree) { // (a mouth right under the checklist has no tier of its own: owed to part 2's arrows)
				behind = behind || (o.name.rfind("goals:", 0) == 0 && own != nullptr && own->x + own->w / 2 > o.x - 60.0f && own->x + own->w / 2 < o.x + o.w + 60.0f);
			}
			if (own != nullptr && !behind && !(b.x - 45.0f <= own->x + own->w / 2 && own->x + own->w / 2 <= b.x + b.w + 45.0f)) {
				out.push_back(id + ": its label " + e.name + " is not over its own vessel's mouth");
			}
			// (Stage 1790) and under its own vessel's foot, and on no vessel
			if (own != nullptr && !behind && b.y < own->y + own->h - 1.0f) {
				out.push_back(id + ": its label " + e.name + " is not under its own vessel's foot");
			}
			if (!hidden) {
				for (const nlohmann::json &other : bench["items"]) {
					const std::string kind = other.value("kind", "");
					const std::string oid = other["id"].get<std::string>();
					if ((kind != "vessel" && kind != "balloon") || oid == item) {
						continue;
					}
					for (const lab::a11y::Element &o : tree) {
						// (Stage 1790) main's "lies over the mouth of another vessel just below" is the opposite of the new place: a label stands
						// under its own foot, above whatever lies in the row below; it is replaced by the rules of the place (on no vessel, and
						// under no other vessel's middle, in label_place_faults)
						if (o.name == "item:" + oid && meets(b, Box{ o.x, o.y, o.w, o.h })) {
							out.push_back(id + ": its label " + e.name + " lies on the vessel " + oid);
						}
					}
				}
			}
			if (b.x < 0 || b.y < 0 || b.x + b.w > 1920 || b.y + b.h > 1080) {
				out.push_back(id + ": its label " + e.name + " is off the screen");
			}
			for (const Box &o : over) {
				if (meets(b, o)) {
					out.push_back(id + ": its label " + e.name + " lies under the checklist or the help tab");
					break;
				}
			}
		}
		if (!told) {
			out.push_back(id + ": no goal label of " + item + " is told");
		}
	}
	for (const auto &[item, n] : wanted) {
		if (seen[item] < n) {
			out.push_back(item + ": " + std::to_string(wanted[item]) + " goals but fewer goal labels are told");
		}
	}
	return out;
}

// (Stage 1790, the inbox's places 2 and 3) every label of a vessel, told, stands under its own vessel's foot with its own middle within the
// label or 45 px of it, on no other vessel, and under no other vessel's middle that stands less than 160 px above it
// `cabinet`: the open cabinet's place; a vessel that lies behind it has its labels at the cabinet's edge, and keeps only the rules of the foot and of no vessel under a label
std::vector<std::string> label_place_faults(const nlohmann::json &bench, const std::vector<lab::a11y::Element> &tree, const Box *cabinet = nullptr) {
	std::vector<std::string> out;
	std::map<std::string, Box> vessels;
	for (const nlohmann::json &it : bench["items"]) {
		const std::string kind = it.value("kind", "");
		if (kind != "vessel" && kind != "balloon") {
			continue;
		}
		for (const lab::a11y::Element &o : tree) {
			if (o.name == "item:" + it["id"].get<std::string>() && o.w > 0.0f) {
				vessels[it["id"].get<std::string>()] = Box{ o.x, o.y, o.w, o.h };
			}
		}
	}
	for (const lab::a11y::Element &e : tree) {
		if (e.name.rfind("label:", 0) != 0 || e.label.empty() || e.w <= 0.0f) {
			continue;
		}
		const size_t c = e.name.find(':', 6);
		const std::string item = e.name.substr(6, c == std::string::npos ? std::string::npos : c - 6);
		const auto own = vessels.find(item);
		if (own == vessels.end()) {
			continue;
		}
		const Box b{ e.x, e.y, e.w, e.h };
		const float mid = own->second.x + own->second.w / 2.0f, foot = own->second.y + own->second.h;
		if (b.y < foot - 1.0f) {
			out.push_back(e.name + ": not under its own vessel's foot (label top " + std::to_string(static_cast<int>(b.y)) + ", foot " + std::to_string(static_cast<int>(foot)) + ")");
		}
		const float off = mid < b.x ? b.x - mid : mid > b.x + b.w ? mid - (b.x + b.w) : 0.0f;
		const bool behind = cabinet != nullptr && mid > cabinet->x && mid < cabinet->x + cabinet->w; // (its labels at the cabinet's edge)
		if (off > 45.0f && !behind) { // (a vessel behind the cabinet has no plate; its goals' short forms stand at the cabinet's edge)
			out.push_back(e.name + ": its vessel's middle is " + std::to_string(static_cast<int>(off)) + " px off the label");
		}
		for (const auto &[oid, ob] : vessels) {
			if (oid == item || (ob.x <= mid && mid <= ob.x + ob.w && ob.y + ob.h >= foot - 1.0f)) { // (what carries it)
				continue;
			}
			const float omid = ob.x + ob.w / 2.0f, ofoot = ob.y + ob.h;
			if (meets(b, ob)) {
				out.push_back(e.name + ": lies on the vessel " + oid);
			} else if (!behind && omid > b.x && omid < b.x + b.w && ofoot < b.y + 1.0f && b.y - ofoot < 160.0f) {
				out.push_back(e.name + ": stands under the middle of " + oid + " (its foot " + std::to_string(static_cast<int>(b.y - ofoot)) + " px above)");
			}
		}
	}
	return out;
}

// (Stage 1790, the Judge's 01-01 place 5) the name plates shown with no word on them, and the words that run past their card
std::vector<std::string> plate_faults(lab::Ui &ui) {
	std::vector<std::string> out;
	const lab::DrawList &d = ui.draw();
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name.rfind("label:", 0) != 0 || e.name.size() < 7 || e.name.compare(e.name.size() - 6, 6, ":given") != 0 || e.w <= 0.0f) {
			continue;
		}
		bool words = false;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && c.x >= e.x && c.x < e.x + e.w && c.y > e.y && c.y <= e.y + e.h + 2.0f && d.text[c.first] != '\0') {
				words = true;
			}
		}
		if (!words) {
			out.push_back(e.name + ": a name plate with no word on it");
		}
	}
	return out;
}

std::unique_ptr<lab::Ui> opened(const std::string &puzzle) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, [](const std::string &q) -> std::optional<std::string> { return pupil::read("data/" + q); }), why);
	REQUIRE_MESSAGE(ui->choose(puzzle, why), why);
	for (int i = 0; i < 90; ++i) {
		ui->frame(1.0 / 60.0);
	}
	return ui;
}

// WCAG's relative luminance and contrast (as test_calculator_screen's)
double luminance_of(uint32_t c) {
	const auto lin = [](uint32_t v) {
		const double s = static_cast<double>(v & 0xffu) / 255.0;
		return s <= 0.04045 ? s / 12.92 : std::pow((s + 0.055) / 1.055, 2.4);
	};
	return 0.2126 * lin(c >> 24) + 0.7152 * lin(c >> 16) + 0.0722 * lin(c >> 8);
}

} // namespace

TEST_CASE("goal labels: every shipped puzzle's opening view shows each vessel goal's label whole, on the screen and under nothing (Stage 1781, GL1)") {
	const nlohmann::json all = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	int goals = 0;
	for (const nlohmann::json &p : all["experiments"]) {
		const nlohmann::json bench = nlohmann::json::parse(pupil::read("data/" + p["bench"].get<std::string>()));
		const std::unique_ptr<lab::Ui> ui = opened(p["id"].get<std::string>());
		for (const std::string &f : goal_label_faults(bench, ui->elements())) {
			FAIL_CHECK(p["id"].get<std::string>() << ": " << f);
		}
		for (const std::string &f : rectangle_label_faults(bench, ui->elements())) {
			FAIL_CHECK(p["id"].get<std::string>() << ": " << f);
		}
		for (const std::string &f : label_place_faults(bench, ui->elements())) {
			FAIL_CHECK(p["id"].get<std::string>() << ": " << f);
		}
		for (const std::string &f : plate_faults(*ui)) {
			FAIL_CHECK(p["id"].get<std::string>() << ": " << f);
		}
		goals += static_cast<int>(bench["goals"].size());
	}
	int listed = 0; // (Stage 1937: exact, by puzzle; tools/puzzle_goals.py holds each line to its bench, and a goal that goes to the stage's document)
	for (const std::vector<std::string> &row : puzzle_lists::read("puzzle_goals.txt")) {
		listed += static_cast<int>(row.size()) - 1;
	}
	CHECK(goals == listed);
}

TEST_CASE("goal labels: the check fires on a label taken away, and on one set under the checklist (Stage 1781, GL1 self-test)") {
	const nlohmann::json bench = nlohmann::json::parse(pupil::read("data/puzzles/four_clear_cups.json"));
	const std::unique_ptr<lab::Ui> ui = opened("four_clear_cups");
	std::vector<lab::a11y::Element> tree = ui->elements();
	CHECK(goal_label_faults(bench, tree).empty());
	std::vector<lab::a11y::Element> hidden = tree;
	std::erase_if(hidden, [](const lab::a11y::Element &e) { return e.name.rfind("label:jug_soda:goal", 0) == 0; });
	CHECK_MESSAGE(!goal_label_faults(bench, hidden).empty(), "a hidden label is not found");
	std::vector<lab::a11y::Element> under = tree;
	for (lab::a11y::Element &e : under) {
		if (e.name.rfind("label:jug_water:goal", 0) == 0) {
			e.x = 20.0f;
			e.y = 80.0f;
		}
	}
	CHECK_MESSAGE(!goal_label_faults(bench, under).empty(), "a label under the checklist is not found");
	std::vector<lab::a11y::Element> over = tree; // the water label moved over the acid jug's mouth
	// (Stage 1790: a label stands on no vessel: it is moved onto the jug)
	float acid = 0.0f, acid_y = 0.0f;
	for (const lab::a11y::Element &e : tree) {
		acid = e.name == "item:jug_acid" ? e.x + e.w / 2 : acid;
		acid_y = e.name == "item:jug_acid" ? e.y + 10.0f : acid_y;
	}
	for (lab::a11y::Element &e : over) {
		if (e.name.rfind("label:jug_water:goal", 0) == 0) {
			e.x = acid - e.w / 2;
			e.y = acid_y;
		}
	}
	CHECK_MESSAGE(!goal_label_faults(bench, over).empty(), "a label over a neighbour's mouth is not found");
	CHECK_MESSAGE(!label_place_faults(bench, over).empty(), "a label on a neighbour is not found by the place rule");
	CHECK_MESSAGE(label_place_faults(bench, tree).empty(), "four_clear_cups as it opens breaks the place rule");
	std::vector<lab::a11y::Element> high = tree; // the water label above its own vessel's foot
	float water_y = 0.0f;
	for (const lab::a11y::Element &e : tree) {
		water_y = e.name == "item:jug_water" ? e.y + 10.0f : water_y;
	}
	for (lab::a11y::Element &e : high) {
		if (e.name.rfind("label:jug_water:goal", 0) == 0) {
			e.y = water_y;
		}
	}
	CHECK_MESSAGE(!label_place_faults(bench, high).empty(), "a label above its own foot is not found");
	std::vector<lab::a11y::Element> beside = tree; // the water label moved under the neighbour's middle, its own vessel's middle far from it
	for (lab::a11y::Element &e : beside) {
		if (e.name.rfind("label:jug_water:goal", 0) == 0) {
			e.x = acid - e.w / 2;
		}
	}
	CHECK_MESSAGE(!label_place_faults(bench, beside).empty(), "a label under a neighbour is not found");
}

TEST_CASE("goal labels: with the Supplies cabinet open every goal label is still told, clear of the cabinet, the checklist and each other (Stage 1781, GL1)") {
	// (the inbox, 17:0xZ) over all 80 puzzles: a label under the cabinet and a label not told have no exceptions; two labels on
	// each other (the gap owed to part 2: the checklist's column pushes tabs along) stand as a named list, held exactly
	const nlohmann::json all = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	std::vector<std::string> crowded;
	for (const nlohmann::json &pj : all["experiments"]) {
		const std::string pzs = pj["id"].get<std::string>();
		const char *pz = pzs.c_str();
		const nlohmann::json bench = nlohmann::json::parse(pupil::read("data/" + pj["bench"].get<std::string>()));
		const std::unique_ptr<lab::Ui> ui = opened(pz);
		size_t closed = 0;
		for (const lab::a11y::Element &e : ui->elements()) {
			closed += e.name.rfind("label:", 0) == 0 && e.name.find(":goal") != std::string::npos ? 1 : 0;
		}
		REQUIRE(ui->press("booknote:supplies"));
		for (int i = 0; i < 90; ++i) {
			ui->frame(1.0 / 60.0);
		}
		const std::vector<lab::a11y::Element> tree = ui->elements();
		std::vector<Box> labels;
		Box cabinet{ 0, 0, 0, 0 };
		for (const lab::a11y::Element &e : tree) {
			if (e.name == "cabinet") {
				cabinet = Box{ e.x, e.y, e.w, e.h };
			} else if (e.name.rfind("label:", 0) == 0 && !e.label.empty()) {
				labels.push_back(Box{ e.x, e.y, e.w, e.h });
			}
		}
		REQUIRE(cabinet.w > 0);
		size_t goal_labels = 0;
		for (const lab::a11y::Element &e : tree) {
			goal_labels += e.name.rfind("label:", 0) == 0 && e.name.find(":goal") != std::string::npos ? 1 : 0;
		}
		CHECK_MESSAGE(goal_labels == closed, pz << ": " << goal_labels << " goal labels told with the cabinet open, " << closed << " without");
		bool crowd = false;
		for (size_t a = 0; a < labels.size(); ++a) {
			CHECK_MESSAGE(!meets(labels[a], cabinet), pz << ": a label lies under the cabinet");
			for (size_t b = a + 1; b < labels.size(); ++b) {
				crowd = crowd || meets(labels[a], labels[b]);
			}
		}
		if (crowd) {
			crowded.push_back(pzs);
		}
		for (const std::string &f : goal_label_faults(bench, tree)) {
			CHECK_MESSAGE(false, pz << ": " << f);
		}
		for (const std::string &f : rectangle_label_faults(bench, tree)) {
			CHECK_MESSAGE(false, pz << " (cabinet open): " << f);
		}
		for (const std::string &f : label_place_faults(bench, tree, &cabinet)) { // (Stage 1790) the place rules hold with the cabinet open too
			CHECK_MESSAGE(false, pzs << " (cabinet open): " << f);
		}
		for (const std::string &f : plate_faults(*ui)) {
			CHECK_MESSAGE(false, pzs << " (cabinet open): " << f);
		}
		for (const lab::a11y::Element &e : tree) { // a vessel behind the cabinet has no name plate
			if (e.name.rfind("label:", 0) == 0 && e.name.size() > 6 && e.name.compare(e.name.size() - 6, 6, ":given") == 0) {
				for (const lab::a11y::Element &o : tree) {
					if (o.name == "item:" + e.name.substr(6, e.name.size() - 12) && o.w > 0.0f) {
						const float mid = o.x + o.w / 2.0f;
						CHECK_MESSAGE(!(mid > cabinet.x && mid < cabinet.x + cabinet.w), pzs << ": " << e.name << " stands for a vessel behind the cabinet");
					}
				}
			}
		}
	}
	const std::vector<std::string> owed = {}; // (none crowd: a gap named here would stand with its reason and its count)
	CHECK_MESSAGE(crowded == owed, "puzzles with two labels on each other with the cabinet open: " << [&] { std::string t; for (const std::string &c : crowded) { t += c + " "; } return t; }());
}

// (Stage 1804, the inbox 01-01) the plates under the bars' panel (#1 at the gear, #5 at the bars) each have an arrow straight up (foot and tip at
// one x) whose tip lies within the rectangle it points at; the real puzzle's bench, both plates, the head's four strokes exact
TEST_CASE("goal labels: each plate's arrow under the bars' panel stands straight up and ends within what it points at (Stage 1804)") {
	const std::unique_ptr<lab::Ui> ui = opened("carry_safely");
	float gx0 = 1e9f, gx1 = -1e9f, bx0 = 1e9f, bx1 = -1e9f;
	for (const char *part : { "eyes", "body", "hands", "lungs" }) {
		float x = 0.0f, y = 0.0f;
		REQUIRE(ui->locate(std::string("safety:") + part, x, y));
		bx0 = std::min(bx0, x - 54.0f); // (a bar is 108 wide: Ui::Impl::PERSON_BAR)
		bx1 = std::max(bx1, x + 54.0f);
	}
	for (const char *piece : { "goggles", "lab_coat", "gloves", "gas_mask" }) {
		float x = 0.0f, y = 0.0f;
		REQUIRE(ui->locate(std::string("gear:") + piece, x, y));
		gx0 = std::min(gx0, x - 10.0f); // (an icon is 20 wide)
		gx1 = std::max(gx1, x + 10.0f);
	}
	std::vector<std::pair<float, float>> tips; // x, y of each head's meeting point
	int strokes = 0;
	const std::vector<lab::DrawCommand> &cmds = ui->draw().commands;
	for (const lab::DrawCommand &c : cmds) {
		if (c.type == lab::DrawCommand::Line && std::fabs(c.width - 1.5f) < 0.01f && std::fabs(std::fabs(c.w - c.x) - 4.0f) < 0.01f && std::fabs(c.h - c.y - 6.0f) < 0.01f) {
			++strokes;
			if (std::none_of(tips.begin(), tips.end(), [&](const std::pair<float, float> &t) { return std::fabs(t.first - c.x) < 0.01f; })) {
				tips.push_back({ c.x, c.y });
			}
		}
	}
	REQUIRE_MESSAGE(strokes == 4, "two plates, two strokes a head: " << strokes);
	REQUIRE(tips.size() == 2);
	std::sort(tips.begin(), tips.end());
	CHECK_MESSAGE((tips[0].first >= gx0 && tips[0].first <= gx1), "#1's tip at " << tips[0].first << " beside the gear (" << gx0 << ".." << gx1 << ")");
	CHECK_MESSAGE((tips[1].first >= bx0 && tips[1].first <= bx1), "#5's tip at " << tips[1].first << " beside the bars (" << bx0 << ".." << bx1 << ")");
	for (const auto &[tx, ty] : tips) { // the foot stands straight above its tip
		bool straight = false;
		for (const lab::DrawCommand &c : cmds) {
			straight = straight || (c.type == lab::DrawCommand::Line && std::fabs(c.width - 1.5f) < 0.01f && std::fabs(c.x - tx) < 0.01f && std::fabs(c.w - tx) < 0.01f && std::fabs(c.h - ty) < 0.01f && c.y > ty + 5.0f);
		}
		CHECK_MESSAGE(straight, "an arrow's foot is not straight above its tip at " << tx);
	}
}

TEST_CASE("goal labels: the open puzzle's title above the checklist is dark bold ink, at least 4.5 to 1 against the lit wall and its grid (Stage 1790)") {
	for (const std::string puzzle : { "carry_safely", "pour_apart", "pure_water" }) {
		std::unique_ptr<lab::Ui> ui = opened(puzzle);
		const lab::DrawList &d = ui->draw();
		bool found = false;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type != lab::DrawCommand::Text || c.x > 40.0f || c.y > 100.0f || c.y < 60.0f) {
				continue;
			}
			const std::string words = std::string(d.text.c_str() + c.first);
			if (words.size() < 4 || !std::isdigit(static_cast<unsigned char>(words[0])) || words.find(". ") == std::string::npos || (c.color & 0xffu) == 0) {
				continue;
			}
			found = true;
			for (const uint32_t behind : { 0xdededeffu, 0xc4c4c4ffu }) {
				const double a = luminance_of(c.color), b = luminance_of(behind);
				const double ratio = (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
				CHECK_MESSAGE(ratio >= 4.5, puzzle << ": " << words << " " << ratio);
			}
			CHECK_MESSAGE(c.width > 1.5f, puzzle << ": the title is bold");
		}
		CHECK_MESSAGE(found, puzzle << ": a title above the checklist is drawn");
	}
}

TEST_CASE("goal labels: a name plate that has given way shows its whole line while the pointer is on it, at a person's pace (Stage 1790)") {
	std::vector<std::string> plates;
	{
		std::unique_ptr<lab::Ui> ui = opened("two_dyes");
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name.rfind("label:", 0) == 0 && e.name.size() > 6 && e.name.compare(e.name.size() - 6, 6, ":given") == 0) {
				plates.push_back(e.name); // (the tree tells the whole line always)
			}
		}
	}
	REQUIRE_MESSAGE(!plates.empty(), "two_dyes has name plates");
	for (const std::string &name : plates) {
		std::unique_ptr<lab::Ui> ui = opened("two_dyes");
		std::string whole;
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == name) {
				whole = e.value.substr(e.value.find('"') + 1, e.value.rfind('"') - e.value.find('"') - 1).substr(0, 30); // (the told words between the quotes)
			}
		}
		float lx = 0, ly = 0;
		if (!ui->locate(name, lx, ly)) {
			continue; // (its place is under something: a press there would go to that)
		}
		ui->pointer(lx, ly, false);
		for (int i = 0; i < 40; ++i) {
			ui->frame(1.0 / 60.0);
		}
		bool drawn = false;
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			drawn = drawn || (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first).find(whole) != std::string::npos);
		}
		CHECK_MESSAGE(drawn, name << ": the whole line \"" << whole << "\" is drawn with the pointer on the plate");
	}
}

TEST_CASE("goal labels: the rectangle rule fires on a label moved to the neighbour's rectangle (Stage 1799, self-test)") {
	const nlohmann::json bench = nlohmann::json::parse(pupil::read("data/puzzles/carry_safely.json"));
	const std::unique_ptr<lab::Ui> ui = opened("carry_safely");
	std::vector<lab::a11y::Element> tree = ui->elements();
	CHECK(rectangle_label_faults(bench, tree).empty());
	float a_x = 0.0f, c_x = 0.0f;
	for (const lab::a11y::Element &e : tree) {
		a_x = e.name == "item:spot_a" ? e.x : a_x;
		c_x = e.name == "item:spot_c" ? e.x : c_x;
	}
	REQUIRE(c_x > a_x);
	for (lab::a11y::Element &e : tree) {
		if (e.name.rfind("label:spot_a:goal", 0) == 0) {
			e.x += c_x - a_x; // (set over the third rectangle)
		}
	}
	CHECK(!rectangle_label_faults(bench, tree).empty());
}

TEST_CASE("the tests' lists of the puzzles: a puzzle twice, or out of its place, is a fault (Stage 1937 self-test)") {
	using puzzle_lists::faults;
	using puzzle_lists::rows_of;
	CHECK(rows_of("# a note\na 1.5 # why\n\nb 2\n") == puzzle_lists::Rows{ { "a", "1.5" }, { "b", "2" } });
	CHECK(faults(rows_of("a 1\nb 2\nc 3\n")).empty());
	CHECK(faults(rows_of("a 1\nb 2\nb 3\n")) == std::vector<std::string>{ "b stands twice" });
	CHECK(faults(rows_of("a 1\nc 2\nb 3\n")) == std::vector<std::string>{ "b stands after c" });
}

// (Stage 1850, the user's invariant of 2026-12-31, GL1 in full) every goal of every shipped puzzle has a label seen on the screen that points at
// where it is checked: a vessel's or a rectangle's at its place (above), a sorting goal's at its place, a goal of the person at the gear and
// the bars, a goal handed in to Storage beside its tab, a goal of the level on the rectangle round the grid
// (Stage 1850, GL1) NOT covered: with the Storage drawer open a slot goal's label belongs at its slot; that is the storage stage's (01-06, the user, 2026-12-31T11:24:44Z), not this one's
TEST_CASE("goal labels: every goal of the 80 puzzles has a label seen, pointing at where it is checked; the level's stand on the grid's rectangle (Stage 1850, GL1)") {
	const nlohmann::json all = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	int goals = 0, plates = 0, grid = 0, hung = 0, written = 0; // (written: every goal of every puzzle in the data, counted before the walk: no number is written here)
	for (const nlohmann::json &p : all["experiments"]) {
		written += static_cast<int>(nlohmann::json::parse(pupil::read("data/" + p["bench"].get<std::string>()))["goals"].size());
	}
	for (const nlohmann::json &p : all["experiments"]) {
		const std::string id = p["id"].get<std::string>();
		const nlohmann::json bench = nlohmann::json::parse(pupil::read("data/" + p["bench"].get<std::string>()));
		const std::unique_ptr<lab::Ui> ui = opened(id);
		const std::vector<lab::a11y::Element> tree = ui->elements(); // (once: elements() is a fresh list each call, a pointer into it would not last)
		const auto find = [&](const std::string &name) -> const lab::a11y::Element * {
			for (const lab::a11y::Element &e : tree) {
				if (e.name == name) {
					return &e;
				}
			}
			return nullptr;
		};
		for (const nlohmann::json &g : bench["goals"]) {
			++goals;
			const std::string gid = g["id"].get<std::string>();
			const bool sorted = g.contains("sort") && g["sort"].contains("place");
			if (g.contains("item") || sorted) {
				++hung;
				continue; // (its label hangs on the vessel or the rectangle: the cases above)
			}
			const lab::a11y::Element *e = find("goalplate:" + gid);
			if (!(e != nullptr && e->w > 0.0f)) {
				FAIL_CHECK(id << ": goal " << gid << " has no label on the screen");
				continue;
			}
			++plates;
			CHECK_MESSAGE((e->x >= 0 && e->y >= 0 && e->x + e->w <= 1920 && e->y + e->h <= 1080), id << ": the plate of " << gid << " is off the screen");
			CHECK_MESSAGE(!e->label.empty(), id << ": the plate of " << gid << " says nothing");
			const lab::a11y::Element *sq = find("square:");
			const bool person = !g.contains("slot") && g["terms"][0]["quantity"].value("what", "") != "" && (g["terms"][0]["quantity"]["what"] == "worn" || g["terms"][0]["quantity"]["what"] == "hands" || g["terms"][0]["quantity"]["what"] == "eyes" || g["terms"][0]["quantity"]["what"] == "body" || g["terms"][0]["quantity"]["what"] == "lungs");
			if (!g.contains("slot") && !person) { // a goal of the level: standing on the top of the rectangle round the grid (its line clamped to the screen, above the square of the playfield), inside the grid's edge
				++grid;
				REQUIRE(sq != nullptr);
				CHECK_MESSAGE((e->x > sq->x && e->x + e->w < sq->x + sq->w && e->y >= 0.0f && e->y < sq->y + 120.0f), id << ": the plate of " << gid << " is not on the grid's rectangle, inside its edge: plate " << e->x << "," << e->y << "," << e->w << "," << e->h << " grid " << sq->x << "," << sq->y << "," << sq->w << "," << sq->h);
			}
			if (!g.contains("slot") && !person) { // (Stage 1850, the inbox) and a level's plate is read whole: under the HUD row (gear, bars, help, the name) and the checklist
				for (const lab::a11y::Element &o : tree) {
					const bool hud = o.name.rfind("goals:", 0) == 0 || o.name.rfind("booknote:", 0) == 0 || o.name.rfind("gear:", 0) == 0 || o.name.rfind("safety:", 0) == 0 || o.name == "puzzle:name" || o.name.rfind("bar:", 0) == 0;
					if (hud && o.w > 0.0f && o.name != e->name) {
						CHECK_MESSAGE(!meets(Box{ e->x, e->y, e->w, e->h }, Box{ o.x, o.y, o.w, o.h }), id << ": the plate of " << gid << " lies under " << o.name << " (" << o.x << "," << o.y << " " << o.w << "x" << o.h << "), plate " << e->x << "," << e->y << " " << e->w << "x" << e->h);
					}
				}
			}
			for (const nlohmann::json &it : bench["items"]) { // and it lies on no vessel
				const std::string kind = it.value("kind", "");
				if (kind == "vessel" || kind == "balloon") {
					if (const lab::a11y::Element *v = find("item:" + it["id"].get<std::string>()); v != nullptr && v->w > 0.0f && !person) {
						CHECK_MESSAGE(!meets(Box{ e->x, e->y, e->w, e->h }, Box{ v->x, v->y, v->w, v->h }), id << ": the plate of " << gid << " lies on " << it["id"].get<std::string>() << ": plate " << e->x << "," << e->y << " " << e->w << "x" << e->h << ", vessel " << v->x << "," << v->y << " " << v->w << "x" << v->h);
					}
				}
			}
		}
	}
	CHECK_MESSAGE(goals == written, "every goal of the data was walked: " << goals << " of " << written);
	CHECK_MESSAGE(plates + hung == written, "every goal has a plate or hangs on a vessel or a rectangle (the cases above): " << plates << " + " << hung << " of " << written);
	CHECK(plates > 0);
	CHECK_MESSAGE(grid >= 3, "the goals of the level on the grid's rectangle: " << grid);
	MESSAGE("plates: " << plates << ", of the level: " << grid);
}

// (Stage 1850, the inbox's ruling of request 2444) a level's goal met by hand, at a person's pace: the rectangle goes from blue towards green
// and its label stays read whole, under the HUD row and the checklist, before and after
TEST_CASE("goal labels: a level goal met at a person's pace turns its rectangle from blue to green and its label stays whole (Stage 1850, at a person's pace)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/puzzles/first_crystal.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto frames = [&](int n) {
		for (int f = 0; f < n; ++f) {
			ui->frame(1.0 / 60.0);
		}
	};
	const auto run = [&](const nlohmann::json &c) {
		std::string w;
		REQUIRE_MESSAGE(ui->lab().command(c.dump(), w), c.dump() << ": " << w);
	};
	const auto dashes = [&]() { // the colour of the rectangle's dashes (3 px lines): the mean blue and green of its segments
		double blue = 0.0, green = 0.0;
		int n = 0;
		for (const lab::DrawCommand &c : ui->draw().commands) {
			if (c.type == lab::DrawCommand::Line && c.width > 2.9f && c.width < 3.1f) {
				blue += static_cast<double>((c.color >> 8) & 0xffu);
				green += static_cast<double>((c.color >> 16) & 0xffu);
				++n;
			}
		}
		return std::pair<double, double>{ n > 0 ? blue / n : -1.0, n > 0 ? green / n : -1.0 };
	};
	const auto whole = [&](const char *when) {
		const std::vector<lab::a11y::Element> tree = ui->elements();
		const lab::a11y::Element *p = nullptr;
		for (const lab::a11y::Element &e : tree) {
			p = e.name == "goalplate:grown" ? &e : p;
		}
		REQUIRE_MESSAGE((p != nullptr && p->w > 0.0f), when << ": the level goal's plate is told");
		CHECK_MESSAGE(!p->label.empty(), when << ": it says something");
		CHECK_MESSAGE((p->x >= 0.0f && p->y >= 0.0f && p->x + p->w <= 1920.0f && p->y + p->h <= 1080.0f), when << ": on the screen");
		for (const lab::a11y::Element &o : tree) {
			const bool hud = o.name.rfind("goals:", 0) == 0 || o.name.rfind("booknote:", 0) == 0 || o.name.rfind("gear:", 0) == 0 || o.name.rfind("safety:", 0) == 0 || o.name == "puzzle:name" || o.name.rfind("bar:", 0) == 0;
			if (hud && o.w > 0.0f) {
				CHECK_MESSAGE(!meets(Box{ p->x, p->y, p->w, p->h }, Box{ o.x, o.y, o.w, o.h }), when << ": the plate lies under " << o.name);
			}
		}
	};
	frames(60);
	whole("before");
	const auto before = dashes();
	REQUIRE(before.first >= 0.0);
	run(nlohmann::json{ { "do", "stand" }, { "item", "cup" }, { "in", "bath" } });
	run(nlohmann::json{ { "do", "wait" }, { "seconds", 600.0 } });
	run(nlohmann::json{ { "do", "tip" }, { "from", "saltpetre_grain" }, { "to", "cup" }, { "species", "potassium_nitrate" }, { "all", true } });
	run(nlohmann::json{ { "do", "stir" }, { "vessel", "cup" }, { "on", true } });
	for (int s = 0; s < 8; ++s) { // a person's pace: two minutes at a time (it takes some ten stirred), the screen drawn between
		run(nlohmann::json{ { "do", "wait" }, { "seconds", 120.0 } });
		frames(30);
		whole("while it grows");
	}
	frames(120);
	const auto after = dashes();
	MESSAGE("dashes' blue " << before.first << " -> " << after.first << ", green " << before.second << " -> " << after.second);
	CHECK_MESSAGE(after.first < before.first, "the rectangle's colour leaves blue");
	CHECK_MESSAGE(after.second >= before.second, "and goes towards green");
	whole("after");
}

// (Stage 1850, the inbox's second ruling of request 2491) the level's plate is clear of the help tab at every place the view puts the grid: the
// first_crystal still had the tab lying on the plate's left end (help 700..820, y 72..104), which the opening view does not show
TEST_CASE("goal labels: a level's plate stays clear of the help tab as the view is moved along (Stage 1850, at a person's pace)") {
	auto ui = opened("first_crystal"); // (as the game opens it: the puzzle chosen, its help card's tab told; the direct open of the bench has no help)
	int seen = 0;
	for (int step = 0; step < 24; ++step) {
		for (int f = 0; f < 20; ++f) {
			ui->frame(1.0 / 60.0);
		}
		const std::vector<lab::a11y::Element> tree = ui->elements();
		const lab::a11y::Element *p = nullptr, *h = nullptr;
		for (const lab::a11y::Element &e : tree) {
			p = e.name == "goalplate:grown" ? &e : p;
			h = e.name == "booknote:help" ? &e : h;
		}
		if (p != nullptr && p->w > 0.0f && h != nullptr && h->w > 0.0f) {
			++seen;
			CHECK_MESSAGE(!meets(Box{ p->x, p->y, p->w, p->h }, Box{ h->x, h->y, h->w, h->h }), "step " << step << ": the plate " << p->x << "," << p->y << " " << p->w << "x" << p->h << " lies on the help tab " << h->x << "," << h->y << " " << h->w << "x" << h->h);
		}
		ui->pan(60.0f, 0.0f);
	}
	CHECK_MESSAGE(seen > 0, "the plate and the tab were both told");
}
