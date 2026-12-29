// (Stage 1725, the user's play note 5, 2026-12-27: "Most levels arrange their vessels horizontally. I want to use the vertical space. Try to
// make all puzzles fit their vessels on the smallest possible screen ratio rectangle on the grid.") The measure: the area of the smallest
// rectangle of the screen's ratio (the bench's, 28:15) that holds every thing on the bench, against the smallest area these things' sizes allow
// in k shelves (a shelf as tall as the tallest stack, a square between neighbours), the best k. A puzzle that is not yet laid out is named
// in UNMOVED below: the list may only get shorter (a name that passes is an error until it is taken out; one more is never added).
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

namespace {

constexpr double RATIO = 28.0 / 15.0;
constexpr double LIMIT = 1.2; // set before the first relayout (Stage 1725): the area against the least these sizes allow

struct Fit {
	double area = 0.0, least = 0.0;
	int cols = 0, rows = 0;
};

// the rectangle round the footprints, and the least by shelves
Fit fit_of(const lab::LabView &v) {
	struct Box { int c, r, w, h; };
	std::vector<Box> b;
	for (const auto &i : v.items) {
		if (i.col >= 0) {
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
		int top = a.r; // the stack a thing is the foot of: what stands right over it, and what over that
		for (bool more = true; more;) {
			more = false;
			for (const Box &o : b) {
				if (&o != &a && o.c < a.c + a.w && a.c < o.c + o.w && o.r + o.h == top) {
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
	"acid_or_water",
	"acid_water_base",
	"base_leaves",
	"bead_hangs",
	"blue_no_acid",
	"blue_no_base",
	"blue_yellow_blue",
	"both_alone",
	"carry_safely",
	"chalk_off_rust",
	"chalk_with_acid",
	"clean_chalk",
	"cold_without_ice",
	"copper_from_blue",
	"copper_from_dust",
	"copper_round",
	"count_the_acid",
	"first_crystal",
	"four_salts",
	"full_or_not",
	"green",
	"heavier_for_size",
	"heavier_water",
	"hold_salt",
	"hot_without_fire",
	"lighter",
	"no_cold_bath",
	"no_room",
	"not_that_one",
	"nothing_takes",
	"one_burner",
	"one_cup_short",
	"one_dye_a_little_base",
	"pour_apart",
	"red_out_of_black",
	"rust_clean",
	"salt_fire",
	"salt_from_two",
	"same_room",
	"same_weight",
	"sharp_or_deep",
	"spend_the_acid",
	"too_much_salt",
	"two_dyes",
	"two_in_one",
	"two_small_cups",
	"wait_pour",
	"water_three_ways",
	"without_a_bubble",
	"wrong_kept",
};

} // namespace

TEST_CASE("every puzzle's things fit the smallest rectangle of the screen's ratio, within a fifth of the least their sizes allow; the puzzles not yet laid out are listed and the list only shrinks (Stage 1725, note 5)") {
	std::set<std::string> names;
	for (const auto &f : std::filesystem::directory_iterator("data/puzzles")) {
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
		++seen;
		const bool fits = f.area <= LIMIT * f.least;
		const bool listed = UNMOVED.count(n) > 0;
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
