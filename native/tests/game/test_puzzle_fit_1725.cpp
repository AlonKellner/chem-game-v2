// (Stage 1725, the user's play note 5, 2026-12-27: "Most levels arrange their vessels horizontally. I want to use the vertical space. Try to
// make all puzzles fit their vessels on the smallest possible screen ratio rectangle on the grid.") The measure: the area of the smallest
// rectangle of the screen's ratio (the bench's, 28:15) that holds every thing on the bench, against the smallest area these things' sizes allow
// in k shelves (a shelf as tall as the tallest stack, a square between neighbours), the best k. A puzzle that is not yet laid out is named
// in UNMOVED below: the list may only get shorter (a name that passes is an error until it is taken out; one more is never added).
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "lab/a11y.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

constexpr double RATIO = 28.0 / 15.0;
constexpr double LIMIT = 1.2; // set before the first relayout (Stage 1725): the area against the least these sizes allow

constexpr int TAP_ROWS = 11;

struct Fit {
	double area = 0.0, least = 0.0;
	int cols = 0, rows = 0;
};

// the rectangle round the footprints, and the least by shelves; visible: leaving out what the setup stands under a vessel (its square is the vessel's:
// the rectangle a player sees, Stage 1729), else every thing counted
Fit fit_of(const lab::LabView &v, bool visible = false) {
	struct Box { int c, r, w, h; };
	std::vector<Box> b;
	for (const auto &i : v.items) {
		if (visible && i.under >= 0) {
			continue;
		}
		if (i.col >= 0 && i.kind == "water_tap") { // (Stage 1854) a tap is what hangs, its pillar down to the bench (11 rows, as data/benches/tap.json stands it) and its sink, 6 squares along it
			b.push_back({ i.col - 1, i.row, 6, TAP_ROWS });
		} else if (i.col >= 0) {
			b.push_back({ i.col, i.row, i.w, i.h });
		}
	}
	Fit f;
	if (b.empty()) {
		return f;
	}
	int x0 = 1 << 20, x1 = -1, y0 = 1 << 20, y1 = -1, total_w = 0, stack = 1;
	for (const Box &a : b) {
		x0 = std::min(x0, a.c);
		x1 = std::max(x1, a.c + a.w);
		y0 = std::min(y0, a.r);
		y1 = std::max(y1, a.r + a.h);
		total_w += a.w;
	}
	// a stack is a real one: a funnel standing over what it drains into, and that over what it stands on; not shelves that happen to touch
	std::vector<bool> funnel;
	for (const auto &i : v.items) {
		if (visible && i.under >= 0) {
			continue;
		}
		if (i.col >= 0) {
			funnel.push_back(i.glassware.find("funnel") != std::string::npos);
		}
	}
	for (size_t ai = 0; ai < b.size(); ++ai) {
		const Box &a = b[ai];
		int top = a.r;
		for (bool more = true; more;) {
			more = false;
			for (size_t oi = 0; oi < b.size(); ++oi) {
				const Box &o = b[oi];
				if (oi != ai && funnel[oi] && o.c < a.c + a.w && a.c < o.c + o.w && o.r + o.h == top) {
					top = o.r;
					more = true;
				}
			}
		}
		stack = std::max(stack, a.r + a.h - top);
	}
	f.cols = x1 - x0;
	f.rows = y1 - y0;
	const double w = std::max<double>(f.cols, f.rows * RATIO);
	f.area = w * w / RATIO;
	const int n = static_cast<int>(b.size());
	f.least = 1e18;
	for (int k = 1; k <= 5; ++k) {
		const double wk = (total_w + n - k) / static_cast<double>(k);
		const double hk = k * stack + (k - 1);
		const double wr = std::max(wk, hk * RATIO);
		f.least = std::min(f.least, wr * wr / RATIO);
	}
	return f;
}

// the puzzles whose things are not yet laid out (the list may only get shorter)
const std::set<std::string> UNMOVED = {
	"carry_safely",
	"chalk_with_acid",
	"hold_salt", // (Stage 1833) closer together, its solved labels are pushed far from their cups
	"salt_from_two",
};

} // namespace

TEST_CASE("every puzzle's things fit the smallest rectangle of the screen's ratio, within a fifth of the least their sizes allow; the puzzles not yet laid out are listed and the list only shrinks (Stage 1725, note 5)") {
	std::set<std::string> names;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		names.insert(f.path().stem().string());
	}
	size_t seen = 0, over = 0;
	for (const std::string &n : names) {
		std::string why;
		auto l = lab::Lab::open(pupil::read("data/puzzles/" + n + ".json"), why);
		if (!l) {
			continue;
		}
		const Fit f = fit_of(l->view());
		if (f.least <= 0.0) {
			continue;
		}
		if (std::getenv("LAB_FIT_PRINT") != nullptr) { // each thing's square and size, and the fit (a layout's working sheet)
			std::cout << "FIT " << n << " " << f.cols << "x" << f.rows << " " << f.area / f.least << "\n";
			for (const auto &i : l->view().items) {
				if (i.col >= 0) {
					std::cout << "  ITEM " << n << " " << i.id << " " << i.glassware << " at " << i.col << "," << i.row << " size " << i.w << "x" << i.h << "\n";
				}
			}
		}
		++seen;
		const bool fits = f.area <= LIMIT * f.least;
		const bool listed = UNMOVED.count(n) > 0;
		if (!listed) { // and the rectangle a player sees, without what stands under a vessel, is held to the same limit (Stage 1729)
			const Fit s = fit_of(l->view(), true);
			CHECK_MESSAGE(s.area <= LIMIT * s.least, n << ": as a player sees it " << s.cols << " x " << s.rows << " squares, " << s.area / s.least << " times the least");
		}
		over += fits ? 0 : 1;
		if (listed) {
			CHECK_MESSAGE(!fits, n << " now fits (" << f.cols << " x " << f.rows << " squares): take it out of UNMOVED");
		} else {
			CHECK_MESSAGE(fits, n << ": " << f.cols << " x " << f.rows << " squares, a rectangle of " << f.area << " against the least " << f.least << " (" << f.area / f.least << " times): lay it out by meaning, in shelves");
		}
	}
	CHECK(seen >= 60);
	CHECK(over == UNMOVED.size());
}

namespace {
std::unique_ptr<lab::Ui> screen_of_puzzles() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto data_file = [](const std::string &path) { return pupil::read("data/" + path); };
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	ui->frame(1.0 / 60.0);
	return ui;
}
bool overlap(const lab::a11y::Element &a, const lab::a11y::Element &e) {
	return a.x < e.x + e.w && e.x < a.x + a.w && a.y < e.y + e.h && e.y < a.y + a.h;
}
} // namespace

// What the user's wish is worth: the first view (GAME_SPEC §13.1, Stage 290) is the rectangle round the things plus a quarter, no closer than 4x.
// LAB_ZOOM_PRINT=1 prints each puzzle's opening zoom; the laid-out puzzles hold a floor, and their HUD labels stand clear of each other and of the
// other things (LAB_ZOOM_PRINT also names what they overlap).
TEST_CASE("a laid-out puzzle opens at its floor zoom and its labels stand clear (Stage 1725)") {
	const std::map<std::string, float> FLOOR = {
		{ "sharp_and_deep", 3.0f }, // (Stage 1890) its signs are small heaps in a tube
		{ "salt_from_beach", 3.2f }, { "four_clear_cups", 2.2f }, { "filter_hot", 3.0f }, { "balloon_full", 3.5f }, { "too_little_water", 4.0f }, { "no_room", 4.0f }, { "nothing_takes", 3.0f }, { "one_cup_short", 4.0f }, { "pour_apart", 3.2f }, { "two_in_one", 4.0f }, { "two_small_cups", 4.0f }, { "wait_pour", 4.0f }, { "water_three_ways", 4.0f }, { "wrong_kept", 3.0f }, { "bead_hangs", 4.0f }, { "heavier_for_size", 2.1f }, { "heavier_water", 2.2f }, { "one_burner", 4.0f }, { "same_room", 2.6f }, { "same_weight", 2.6f }, { "chalk_with_acid", 4.0f }, { "salt_from_two", 3.4f }, { "hot_without_fire", 4.0f }, { "too_much_salt", 3.0f }, { "green", 3.8f }, { "blue_yellow_blue", 4.0f }, { "cold_without_ice", 4.0f }, { "spend_the_acid", 4.0f }, { "lighter", 4.0f }, { "no_cold_bath", 4.0f }, { "acid_or_water", 2.7f }, { "two_dyes", 2.6f }, { "acid_water_base", 2.6f }, { "one_dye_a_little_base", 2.9f }, { "full_or_not", 2.9f }, { "four_salts", 2.9f }, { "without_a_bubble", 4.0f }, { "count_the_acid", 4.0f }, { "blue_no_base", 4.0f }, { "sharp_or_deep", 3.3f }, { "first_crystal", 3.2f }, { "both_alone", 2.4f }, { "red_out_of_black", 3.0f }, { "clean_chalk", 2.8f }, { "copper_from_blue", 2.8f }, { "rust_clean", 2.9f }, { "not_that_one", 3.0f }, { "base_leaves", 3.0f }, { "copper_round", 1.9f }, { "salt_fire", 3.3f }, { "copper_from_dust", 3.2f }, { "chalk_off_rust", 3.1f }, { "blue_no_acid", 3.2f } };
	std::unique_ptr<lab::Ui> ui = screen_of_puzzles();
	const bool print = std::getenv("LAB_ZOOM_PRINT") != nullptr;
	std::set<std::string> names;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		names.insert(f.path().stem().string());
	}
	for (const std::string &n : names) {
		std::string why;
		if (!ui->choose(n, why)) {
			continue;
		}
		for (int f = 0; f < 30; ++f) {
			ui->frame(1.0 / 60.0);
		}
		const float z = ui->view().scale;
		if (print) {
			std::cout << "ZOOM " << n << " " << z << "\n";
		}
		const auto fl = FLOOR.find(n);
		if (fl == FLOOR.end()) {
			continue;
		}
		CHECK_MESSAGE(z >= fl->second, n << " opens at " << z << "x, under its floor " << fl->second);
		const std::vector<lab::a11y::Element> tree = ui->elements();
		for (const lab::a11y::Element &a : tree) {
			if (a.name.rfind("label:", 0) != 0) {
				continue;
			}
			for (const lab::a11y::Element &e : tree) {
				const bool other = e.name.rfind("label:", 0) == 0 || e.name.rfind("item:", 0) == 0;
				if (other && e.name != a.name && overlap(a, e)) {
					if (print) {
						std::cout << "OVERLAP " << n << " " << a.name << " / " << e.name << "\n";
					}
					CHECK_MESSAGE(false, n << ": " << a.name << " overlaps " << e.name);
				}
			}
		}
	}
}

// A pour from one shelf to another, at a person's pace, with both vessels' bars inside the window (the screen is 1920 x 1080): a cup of the
// lower shelf carried up over the jug of the upper shelf and poured into it, then the jug over the cup of the middle shelf below it.
TEST_CASE("four_clear_cups: a cup poured into a jug on the shelf above it, and the jug back, with the bars inside the window (Stage 1725)") {
	std::unique_ptr<lab::Ui> ui = screen_of_puzzles();
	std::string why;
	REQUIRE_MESSAGE(ui->choose("four_clear_cups", why), why);
	for (int f = 0; f < 60; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const auto grams = [&](const char *id) {
		const lab::LabView view = ui->lab().view(); // a copy: the pointer below must not outlive it (ASan, main 8add83ee0)
		const lab::ItemView *it = lab::item_of(view, id);
		REQUIRE_MESSAGE(it != nullptr, id);
		return it->liquid_ml;
	};
	const auto bars_inside = [&](const char *when) {
		int seen = 0;
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name.rfind("bar:", 0) == 0) {
				++seen;
				const bool in = e.x >= 0.0f && e.y >= 0.0f && e.x + e.w <= 1920.0f && e.y + e.h <= 1080.0f;
				CHECK_MESSAGE(in, when << ": " << e.name << " at " << e.x << "," << e.y << " " << e.w << "x" << e.h);
			}
		}
		return seen;
	};
	float home_x = 0.0f, home_y = 0.0f; // (cup A's own place: put back at the end of the first pour, so that the jug is what the second takes up)
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name == "item:cup_a") {
			home_x = e.x + e.w / 2.0f;
			home_y = e.y + e.h / 2.0f;
		}
	}
	REQUIRE(home_x > 0.0f);
	const double cup_before = grams("cup_a");
	REQUIRE(cup_before > 1.0);
	lab::Play play;
	// (Stage 1669: the pour is begun on a bar; the view is close, and the bars stand at the vessel's left, not under its middle: the press is
	// at the place the bars stand over, a third in from the jug's left edge, near its foot)
	const auto on_bars = [&](const char *name) {
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == name) {
				return "[" + std::to_string(e.x + 0.35f * e.w) + ", " + std::to_string(e.y + 0.9f * e.h) + "]";
			}
		}
		return std::string("\"") + name + "\"";
	};
	REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "item:cup_a", "frames": 20, "button": "click"}, {"to": )" + on_bars("item:jug_acid") + R"(, "frames": 60}, {"frames": 30}, {"button": "down"}, {"frames": 90}]})", play, why), why);
	int seen = 0;
	while (play.next(*ui)) {
		ui->frame(1.0 / 60.0);
		ui->draw();
		REQUIRE_MESSAGE(play.missed().empty(), play.missed());
	}
	seen = bars_inside("cup over the jug above it");
	CHECK_MESSAGE(seen > 0, "the pour's bars are on the screen");
	for (int f = 0; f < 120; ++f) {
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(0.0f, 0.0f, false);
	for (int f = 0; f < 60; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK_MESSAGE(grams("jug_acid") > 0.5, "the jug on the upper shelf took the cup's water: " << grams("jug_acid") << " g, the cup " << grams("cup_a") << " g (was " << cup_before << ")");
	// cup A, still in the hand, is put down where it came from (a pointer sent off with the button up drops nothing)
	ui->pointer(home_x, home_y, false);
	for (int f = 0; f < 40; ++f) {
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(home_x, home_y, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(home_x, home_y, false);
	for (int f = 0; f < 60; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const double cup_a_back = grams("cup_a"), jug_back = grams("jug_acid");
	// and the jug, held, over the cup of the shelf below it
	const double cup_b_before = grams("cup_b");
	lab::Play back;
	REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "item:jug_acid", "frames": 40, "button": "click"}, {"to": "item:cup_b", "frames": 60}, {"frames": 30}, {"button": "down"}, {"frames": 90}]})", back, why), why);
	while (back.next(*ui)) {
		ui->frame(1.0 / 60.0);
		ui->draw();
		REQUIRE_MESSAGE(back.missed().empty(), back.missed());
	}
	CHECK_MESSAGE(bars_inside("jug over the cup below it") > 0, "the pour's bars are on the screen");
	for (int f = 0; f < 120; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK_MESSAGE(grams("cup_b") > cup_b_before + 0.5, "cup B on the shelf below took the jug's water: " << grams("cup_b") << " mL (was " << cup_b_before << ")");
	// the jug lost what cup B gained, and cup A, put down, changed by nothing: the jug is what poured
	const double gained = grams("cup_b") - cup_b_before, lost = jug_back - grams("jug_acid");
	CHECK_MESSAGE((lost > 0.5 && std::abs(lost - gained) < 0.05 * lost), // (within a twentieth: the water a pour carries of its own, 0.5 mL in 25)
				   "the jug lost " << lost << " mL, cup B gained " << gained << " mL");
	CHECK_MESSAGE(std::abs(grams("cup_a") - cup_a_back) < 0.05, "cup A, put down, changed by " << grams("cup_a") - cup_a_back << " mL");
}

// (Stage 1740) A burner that stands free at the start has its feet on the row the vessels stand on (water_three_ways' stood at row 22, three
// squares tall, over a floor at 29: it was drawn about four squares up in the air). Where a vessel stands over it (view().under), it is held.
TEST_CASE("every free-standing burner stands on the row the vessels stand on (Stage 1740)") {
	size_t burners = 0;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		const std::string n = f.path().stem().string();
		std::string why;
		auto l = lab::Lab::open(pupil::read("data/puzzles/" + n + ".json"), why);
		if (!l) {
			continue;
		}
		const auto &items = l->view().items;
		int floor = -1;
		for (const auto &i : items) {
			if (i.kind == "vessel" && i.col >= 0) {
				floor = std::max(floor, i.row + i.h);
			}
		}
		for (const auto &i : items) {
			if (i.kind != "burner" || i.col < 0 || i.under >= 0) {
				continue;
			}
			++burners;
			CHECK_MESSAGE((floor < 0 || i.row + i.h == floor), n << ": the burner's feet are at row " << i.row + i.h << ", the vessels' at " << floor);
		}
	}
	CHECK(burners >= 19);
}

// (Stage 1669, the user, 2026-12-29: "puzzles open with unreasonably far zoomed out scales"; the Judge, 12-30: every puzzle opens at the fit, clear of the
// panels, never past the grid.) Every place of data/puzzles, opened, a moment after: what is placed stands between the booknotes' columns (x 60 to
// 1860), clear of the goal strip's chips, and the view is not wider than the grid (the grid fills the room's width, or its height to a few pixels).
// LAB_OPEN_PRINT=1 prints each place's box, the grid and the strip.
TEST_CASE("every puzzle opens at the fit: its things between the booknotes, clear of the goal strip, and no wider than the grid (Stage 1669)") {
	std::unique_ptr<lab::Ui> ui = screen_of_puzzles();
	const bool print = std::getenv("LAB_OPEN_PRINT") != nullptr;
	std::set<std::string> names;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		names.insert(f.path().stem().string());
	}
	int seen = 0;
	for (const std::string &n : names) {
		std::string why;
		if (!ui->choose(n, why)) {
			continue;
		}
		for (int f = 0; f < 120; ++f) { // (the strip has slid in, the view has settled)
			ui->frame(1.0 / 60.0);
		}
		const std::vector<lab::a11y::Element> tree = ui->elements();
		float l = 1e9f, r = -1e9f, t = 1e9f, b = -1e9f, gw = 0.0f, gh = 0.0f;
		int items = 0;
		for (const lab::a11y::Element &e : tree) {
			if (e.name.rfind("item:", 0) == 0 && e.w > 0.0f) {
				l = std::min(l, e.x);
				r = std::max(r, e.x + e.w);
				t = std::min(t, e.y);
				b = std::max(b, e.y + e.h);
				++items;
			} else if (e.name == "square:") {
				gw = e.w;
				gh = e.h;
			}
		}
		if (items == 0) {
			continue;
		}
		++seen;
		if (print) {
			std::cout << "OPEN " << n << " scale " << ui->view().scale << " box " << l << "," << t << " - " << r << "," << b << " grid " << gw << " x " << gh << "\n";
		}
		CHECK_MESSAGE(l >= 59.0f, n << ": its things start at x " << l << ", under the left booknotes");
		CHECK_MESSAGE(r <= 1861.0f, n << ": its things end at x " << r << ", under the right booknotes");
		CHECK_MESSAGE(t >= 64.0f, n << ": its things start at y " << t << ", under the top bar");
		CHECK_MESSAGE(b <= 1080.0f, n << ": its things end at y " << b << ", past the screen");
		for (const lab::a11y::Element &g : tree) {
			if (g.name.rfind("goals:", 0) == 0 && g.w > 0.0f) {
				const bool hit = l < g.x + g.w && g.x < r && t < g.y + g.h && g.y < b;
				CHECK_MESSAGE(!hit, n << ": its things stand under the goal strip's " << g.name);
			}
		}
		const bool grid_fills = gw >= 1860.0f || gh >= 940.0f; // (the grid fills the room, or the panels leave it a width of 1860 and the grid is within it)
		CHECK_MESSAGE(grid_fills, n << ": the view is wider than the grid (" << gw << " x " << gh << ")");
	}
	CHECK_MESSAGE(seen >= 65, "places opened with things: ", seen);
}

// (Stage 1669) a puzzle opened after the view was moved in another one opens at its own fit: not at the zoom, the place or the whole view the last left.
TEST_CASE("a puzzle opened after the view was changed in another one opens at its own fit (Stage 1669)") {
	const std::vector<std::string> names = { "carry_safely", "no_room", "both_alone" };
	std::map<std::string, lab::View> fresh;
	for (const std::string &n : names) { // (each opened on a screen of its own: its fit)
		std::unique_ptr<lab::Ui> ui = screen_of_puzzles();
		std::string why;
		REQUIRE_MESSAGE(ui->choose(n, why), n << ": " << why);
		for (int f = 0; f < 120; ++f) {
			ui->frame(1.0 / 60.0);
		}
		fresh[n] = ui->view();
	}
	std::unique_ptr<lab::Ui> ui = screen_of_puzzles();
	for (const std::string &n : names) { // (one screen, the view zoomed, moved and made whole in each before the next)
		std::string why;
		REQUIRE_MESSAGE(ui->choose(n, why), n << ": " << why);
		for (int f = 0; f < 120; ++f) {
			ui->frame(1.0 / 60.0);
		}
		const lab::View v = ui->view(), w = fresh[n];
		CHECK_MESSAGE(std::fabs(v.scale - w.scale) < 0.01f * w.scale, n << ": its scale " << v.scale << ", its own fit " << w.scale);
		const bool same_place = std::fabs(v.x - w.x) < 2.0f && std::fabs(v.y - w.y) < 2.0f;
		CHECK_MESSAGE(same_place, n << ": its place (" << v.x << ", " << v.y << "), its own fit (" << w.x << ", " << w.y << ")");
		ui->zoom(960.0f, 540.0f, 0.3f);
		ui->pan(300.0f, -200.0f);
		ui->frame(1.0 / 60.0);
		ui->whole_view();
		ui->frame(1.0 / 60.0);
	}
}
