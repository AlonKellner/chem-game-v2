#include "lab/gas_share.hpp"
#include "lab/smell.hpp"
#include "lab/smell_overlay.hpp"
#include "lab/smells.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <memory>
#include <span>
#include <sstream>
#include <string>
#include <vector>

// The smell overlay (T-SMELL-8, Stage 1496; docs/TDD_1496_SMELL_OVERLAY.md, its §6 the limits): the bands as a field over
// the picture, sharp at any zoom, opacity nothing to a half by the strength shown, a neutral room untouched.
//
// THE PLAN'S TESTS, FAILING: this file is kept out of the build (native/CMakeLists.txt filters it out of
// LAB_TEST_SOURCES) until the stage builds lab/smell_overlay.hpp. The interface it is written against (the TDD's §4):
//
//   namespace lab::smell_overlay {
//   constexpr double MOST = 0.5, STANDARD = 0.33, FADE_S = 0.25; constexpr int MOUTHS = 8, SLOTS = 4;
//   struct Mouth;                                  // a mouth's few numbers for a frame (gas_share::Emitter, made once)
//   Mouth mouth_of(const gas_share::Emitter &e);
//   double share_at(const Mouth &m, double x_m, double y_m);      // the shader's twin of gas_share::share
//   struct Slot { double room, threshold, pleasantness; std::array<double, SMELL_NUMBERS> look; };
//   struct Head { bool drawn; double unit_px, px_m, origin_x, origin_y, direction, strongest, layer, shift_u, shift_v,
//                 pulse; std::vector<Mouth> mouths; std::vector<Slot> slots;
//                 std::vector<std::array<double, SLOTS>> excess, pool_excess; };
//   struct Pixel { double intensity, alpha, pleasantness; std::array<double, SMELL_NUMBERS> look; };
//   Pixel pixel_at(const Head &h, double sx, double sy);           // the mixture and the opacity at a screen point
//   // the pass's own text compiled as C++: what it writes over an RGBA8 picture w x h whose top-left is the screen's (x0, y0)
//   void draw(const Head &h, int x0, int y0, int w, int hgt, std::span<const uint8_t> under, std::vector<uint8_t> &out);
//   std::string check_untouched(std::span<const uint8_t> under, std::span<const uint8_t> over);  // SM-N2 ("": held)
//   }
//   bool Ui::smell_overlay(const Smells *smells, smell_overlay::Head &out) const;  // the frame's head; its `drawn`
//   bool Ui::smell_overlay_on() const;                                              // the switch (view:smell, key S)

namespace {

namespace so = lab::smell_overlay;

std::shared_ptr<const lab::Smells> table() {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/smell/table.json");
	std::stringstream text;
	text << in.rdbuf();
	std::string why;
	auto out = lab::Smells::read(text.str(), why);
	REQUIRE_MESSAGE(out != nullptr, why);
	return out;
}

const char *const ACETONE_BENCH = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "solvent", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22],
		"contents": {"acetone": {"g": 40}}}]})";
const char *const WATER_BENCH = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "water", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22],
		"contents": {"water": {"g": 100}}}]})";

std::unique_ptr<lab::Ui> opened(const char *bench, int frames) {
	std::string why;
	auto ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	for (int k = 0; k < frames; ++k) {
		ui->frame(1.0 / 60.0);
		(void)ui->optics();
	}
	return ui;
}

std::vector<uint8_t> flat(int w, int h, uint8_t v) {
	std::vector<uint8_t> out(static_cast<size_t>(w) * h * 4, v);
	for (size_t i = 3; i < out.size(); i += 4) {
		out[i] = 255;
	}
	return out;
}

std::vector<uint8_t> noisy(int w, int h, uint32_t seed) {
	std::vector<uint8_t> out(static_cast<size_t>(w) * h * 4);
	for (size_t i = 0; i < out.size(); ++i) {
		seed = seed * 1664525u + 1013904223u;
		out[i] = (i % 4 == 3) ? 255 : static_cast<uint8_t>(seed >> 24);
	}
	return out;
}

// a look of high contrast: white bands on black, straight (no curl, wiggle, breakup or roughness), half cover, hard edges;
// `scale` its bands' fineness (the table's "scale", 0 to 1)
std::array<double, lab::SMELL_NUMBERS> stark(double scale) {
	return { 1.0, 0.5, 0.5, 0.0, 0.5, 0.5, scale, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.5, 0.0, 0.0 };
}

// a head with the room's air alone smelling, as strongly everywhere (no mouth): the field's bands with nothing else moving
so::Head even(double unit_px, double scale, double oav) {
	so::Head h;
	h.drawn = true;
	h.unit_px = unit_px;
	h.px_m = 1000.0 * unit_px / 24.0; // (the bench held to the look: a metre a fixed number of the look's units)
	h.origin_x = 960.0;
	h.origin_y = 540.0;
	h.direction = 0.0; // (bands across a row)
	h.layer = 1.0;
	so::Slot s;
	s.threshold = 1e-6;
	s.room = oav * s.threshold;
	s.pleasantness = 0.0;
	s.look = stark(scale);
	h.slots.push_back(s);
	h.strongest = lab::smell::intensity_of(oav);
	return h;
}

// one weak mouth at the screen's middle sending a smelled gas into an odourless room
so::Head one_mouth(double excess, double threshold, double strongest) {
	lab::gas_share::Emitter e;
	e.x = 0.0;
	e.y = 0.0;
	e.radius_m = 0.03;
	e.out_m3_s = 2e-6;
	e.excess = { { 0, excess } };
	so::Head h;
	h.drawn = true;
	h.unit_px = 24.0;
	h.px_m = 1000.0;
	h.origin_x = 960.0;
	h.origin_y = 540.0;
	h.layer = 1.0;
	h.mouths.push_back(so::mouth_of(e));
	h.excess.push_back({ excess, 0.0, 0.0, 0.0 });
	h.pool_excess.push_back({ 0.0, 0.0, 0.0, 0.0 });
	so::Slot s;
	s.threshold = threshold;
	s.look = stark(0.25);
	h.slots.push_back(s);
	h.strongest = strongest;
	return h;
}

// each pixel's opacity from the picture drawn over black and over white: over black alpha c, over white alpha c + (1 - alpha)
std::vector<double> alphas(const so::Head &h, int x0, int y0, int w, int hgt) {
	std::vector<uint8_t> black, white;
	so::draw(h, x0, y0, w, hgt, flat(w, hgt, 0), black);
	so::draw(h, x0, y0, w, hgt, flat(w, hgt, 255), white);
	std::vector<double> out(static_cast<size_t>(w) * hgt);
	for (size_t p = 0; p < out.size(); ++p) {
		out[p] = 1.0 - (static_cast<double>(white[p * 4 + 1]) - static_cast<double>(black[p * 4 + 1])) / 255.0;
	}
	return out;
}

// the widest edge along a row of grey levels: pixels strictly between 10% and 90% of the step, over every step
int widest_edge(const std::vector<double> &row) {
	const auto [lo_it, hi_it] = std::minmax_element(row.begin(), row.end());
	const double lo = *lo_it + 0.1 * (*hi_it - *lo_it), hi = *lo_it + 0.9 * (*hi_it - *lo_it);
	int widest = 0, run = 0;
	for (double v : row) {
		run = (v > lo && v < hi) ? run + 1 : 0;
		widest = std::max(widest, run);
	}
	return widest;
}

// the mean distance between the row's upward crossings of its middle, in pixels
double period(const std::vector<double> &row) {
	const auto [lo_it, hi_it] = std::minmax_element(row.begin(), row.end());
	const double mid = 0.5 * (*lo_it + *hi_it);
	std::vector<double> ups;
	for (size_t i = 1; i < row.size(); ++i) {
		if (row[i - 1] < mid && row[i] >= mid) {
			ups.push_back(static_cast<double>(i - 1) + (mid - row[i - 1]) / (row[i] - row[i - 1]));
		}
	}
	REQUIRE(ups.size() >= 4);
	return (ups.back() - ups.front()) / static_cast<double>(ups.size() - 1);
}

std::vector<double> grey_row(const so::Head &h, int y, int w) {
	std::vector<uint8_t> out;
	so::draw(h, 0, y, w, 1, flat(w, 1, 0), out);
	std::vector<double> row(static_cast<size_t>(w));
	for (int x = 0; x < w; ++x) {
		row[static_cast<size_t>(x)] = out[static_cast<size_t>(x) * 4 + 1];
	}
	return row;
}

int most_moved(const std::vector<uint8_t> &a, const std::vector<uint8_t> &b) {
	int most = 0;
	for (size_t i = 0; i < a.size(); ++i) {
		most = std::max(most, std::abs(static_cast<int>(a[i]) - static_cast<int>(b[i])));
	}
	return most;
}

} // namespace

TEST_CASE("smell overlay: a neutral room's picture is untouched, every pixel counted and none changed, and its check fires on one byte (SM-N2) (Stage 1496)") {
	const auto smells = table();
	constexpr int W = 1920, H = 1080;
	const std::vector<uint8_t> under = noisy(W, H, 1496u);
	std::vector<uint8_t> over;
	// nothing odorous on the bench: the head is not drawn, and nothing of the picture changes
	auto water = opened(WATER_BENCH, 120);
	so::Head h;
	CHECK(!water->smell_overlay(smells.get(), h));
	CHECK(!h.drawn);
	so::draw(h, 0, 0, W, H, under, over);
	REQUIRE(over.size() == under.size());
	size_t changed = 0;
	for (size_t i = 0; i < under.size(); ++i) {
		changed += under[i] != over[i] ? 1u : 0u;
	}
	CHECK(changed == 0u);
	CHECK(so::check_untouched(under, over).empty());
	// acetone in the air, but no table of smells (a build without data/smell/): nothing smells, nothing changes
	auto acetone = opened(ACETONE_BENCH, 120);
	so::Head none;
	CHECK(!acetone->smell_overlay(nullptr, none));
	so::draw(none, 0, 0, W, H, under, over);
	CHECK(so::check_untouched(under, over).empty());
	// the same bench with the table: drawn, and only where something smells
	so::Head some;
	CHECK(acetone->smell_overlay(smells.get(), some));
	CHECK(some.drawn);
	// (one byte changed: SM-N2 fires)
	std::vector<uint8_t> corrupt = under;
	corrupt[4 * (540 * W + 960) + 1] ^= 1u;
	CHECK(!so::check_untouched(under, corrupt).empty());
}

TEST_CASE("smell overlay: its opacity is nothing to a half by the strength shown, a half at the strongest over the standard level and in proportion under it (Stage 1496)") {
	constexpr int W = 400, H = 300;
	constexpr double STEP = 1.0 / 255.0;
	// strong: the strongest on the screen over the standard level 0.33, so it is shown as a half
	const so::Head strong = one_mouth(0.05, 1e-6, 0.0);
	so::Head shown = strong;
	shown.strongest = so::pixel_at(strong, 960.0, 540.0).intensity;
	REQUIRE(shown.strongest > so::STANDARD);
	const std::vector<double> a = alphas(shown, 760, 390, W, H);
	CHECK(*std::min_element(a.begin(), a.end()) >= -STEP);
	CHECK(*std::max_element(a.begin(), a.end()) <= so::MOST + STEP);
	CHECK(so::pixel_at(shown, 960.0, 540.0).alpha == doctest::Approx(so::MOST).epsilon(1e-9));
	// never rising along a walk away from the mouth
	double before = 1.0;
	for (int x = 960; x < 1900; x += 4) {
		const double now = so::pixel_at(shown, x, 540.0).alpha;
		CHECK(now <= before + STEP);
		before = now;
	}
	// faint: the strongest under 0.33, so a pixel is 0.5 I / 0.33 (not normalised up to a half)
	so::Head faint = one_mouth(2e-6, 1e-6, 0.0);
	faint.strongest = so::pixel_at(faint, 960.0, 540.0).intensity;
	REQUIRE(faint.strongest > 0.0);
	REQUIRE(faint.strongest < so::STANDARD);
	for (int x = 960; x < 1400; x += 40) {
		const so::Pixel p = so::pixel_at(faint, x, 540.0);
		const double law = so::MOST * p.intensity / so::STANDARD;
		CHECK(p.alpha == doctest::Approx(law < 1.0 / 510.0 ? 0.0 : law).epsilon(1e-6).scale(STEP));
	}
	// the toggle's share scales it, nothing to all of it
	so::Head half = shown;
	half.layer = 0.5;
	CHECK(so::pixel_at(half, 960.0, 540.0).alpha == doctest::Approx(0.5 * so::MOST).epsilon(1e-9));
}

TEST_CASE("smell overlay: an edge is a pixel wide at 1x and at 16x, the bands sixteen times as wide, and bands too fine to draw are their mean (Stage 1496)") {
	constexpr int W = 1920;
	// the room's air smelling as strongly everywhere: the bands alone change along a row
	const so::Head at1 = even(24.0, 0.5, 1e4), at16 = even(24.0 * 16.0, 0.5, 1e4);
	const std::vector<double> row1 = grey_row(at1, 540, W), row16 = grey_row(at16, 540, W);
	CHECK(widest_edge(row1) <= 2);
	CHECK(widest_edge(row16) <= 2);
	const double p1 = period(row1), p16 = period(row16);
	MESSAGE("the bands' period: " << p1 << " px at 1x, " << p16 << " px at 16x");
	CHECK(p16 / p1 == doctest::Approx(16.0).epsilon(0.05));
	// bands finer than two pixels at 1x: the pattern's mean, no shimmer, and a half-pixel pan moves nothing visibly
	const so::Head fine = even(1.5, 1.0, 1e4);
	const std::vector<double> rowf = grey_row(fine, 540, W);
	for (size_t x = 1; x < rowf.size(); ++x) {
		CHECK(std::fabs(rowf[x] - rowf[x - 1]) <= 3.0);
	}
	so::Head nudged = fine;
	nudged.origin_x += 0.5;
	std::vector<uint8_t> a, b;
	so::draw(fine, 0, 500, W, 80, flat(W, 80, 128), a);
	so::draw(nudged, 0, 500, W, 80, flat(W, 80, 128), b);
	CHECK(most_moved(a, b) <= 4);
}

TEST_CASE("smell overlay: the bands are held to the bench, a pan of 37 pixels shifts them by 37 pixels (Stage 1496)") {
	constexpr int W = 600, H = 40;
	const so::Head here = even(24.0 * 4.0, 0.3, 1e4);
	so::Head panned = here;
	panned.origin_x += 37.0;
	std::vector<uint8_t> a, b;
	so::draw(here, 600, 500, W + 37, H, flat(W + 37, H, 90), a);
	so::draw(panned, 600, 500, W + 37, H, flat(W + 37, H, 90), b);
	int most = 0;
	for (int y = 0; y < H; ++y) {
		for (int x = 0; x < W; ++x) {
			for (int c = 0; c < 3; ++c) {
				const size_t i = (static_cast<size_t>(y) * (W + 37) + x) * 4 + c, j = (static_cast<size_t>(y) * (W + 37) + x + 37) * 4 + c;
				most = std::max(most, std::abs(static_cast<int>(a[i]) - static_cast<int>(b[j])));
			}
		}
	}
	CHECK(most <= 1);
}

TEST_CASE("smell overlay: SM1, nothing jumps as an opened beaker's smell spreads, frame by frame over ten seconds (Stage 1496)") {
	const auto smells = table();
	auto ui = opened(ACETONE_BENCH, 0);
	ui->key(lab::Ui::KeyText, 'S'); // (the overlay on; its fade is test 8's)
	float bx = 0, by = 0;
	ui->frame(1.0 / 60.0);
	(void)ui->optics();
	REQUIRE(ui->locate("item:solvent", bx, by));
	constexpr int W = 192, H = 108;
	const int x0 = static_cast<int>(bx) - W / 2, y0 = static_cast<int>(by) - H;
	const std::vector<uint8_t> under = noisy(W, H, 7u);
	std::vector<uint8_t> last, now;
	double last_g = -1.0;
	int worst = 0;
	double worst_g = 0.0;
	for (int k = 0; k < 600; ++k) {
		ui->frame(1.0 / 60.0);
		(void)ui->optics();
		so::Head h;
		(void)ui->smell_overlay(smells.get(), h);
		so::draw(h, x0, y0, W, H, under, now);
		if (!last.empty()) {
			worst = std::max(worst, most_moved(last, now));
			worst_g = std::max(worst_g, std::fabs(h.strongest - last_g));
		}
		last = now;
		last_g = h.strongest;
	}
	MESSAGE("the most a pixel moved in a frame: " << worst << "/255; the strongest's largest step " << worst_g);
	CHECK(worst <= 8);
	CHECK(worst_g <= 0.02);
	CHECK(last_g > 0.0); // (it did come to smell)
}

TEST_CASE("smell overlay: its motion goes by the host's seconds, the same at 1x, at 60x and paused, and moving while paused (Stage 1496)") {
	const auto smells = table();
	auto slow = opened(ACETONE_BENCH, 60), fast = opened(ACETONE_BENCH, 60), still = opened(ACETONE_BENCH, 60);
	float x = 0, y = 0;
	REQUIRE(fast->locate("speed:60", x, y));
	fast->pointer(x, y, true);
	fast->pointer(x, y, false);
	REQUIRE(still->locate("pause", x, y));
	still->pointer(x, y, true);
	still->pointer(x, y, false);
	so::Head a0;
	(void)still->smell_overlay(smells.get(), a0);
	for (int k = 0; k < 90; ++k) {
		for (lab::Ui *ui : { slow.get(), fast.get(), still.get() }) {
			ui->frame(1.0 / 60.0);
		}
	}
	so::Head a, b, c;
	(void)slow->smell_overlay(smells.get(), a);
	(void)fast->smell_overlay(smells.get(), b);
	(void)still->smell_overlay(smells.get(), c);
	CHECK(a.shift_u == b.shift_u);
	CHECK(a.shift_v == b.shift_v);
	CHECK(a.pulse == b.pulse);
	CHECK(a.shift_u == c.shift_u);
	CHECK(a.pulse == c.pulse);
	CHECK((c.shift_u != a0.shift_u || c.shift_v != a0.shift_v)); // (paused, its bands still drift)
}

TEST_CASE("smell overlay: the overlay at the cursor is the cursor's smell, each mouth's share gas_share's (Stage 1496)") {
	// each mouth's share, the shader's twin, against the plumes' reader: a weak mouth, a warm one, a heavy one's pool
	lab::gas_share::Emitter weak;
	weak.y = 0.1;
	weak.radius_m = 0.02;
	weak.out_m3_s = 1e-6;
	lab::gas_share::Emitter warm = weak;
	warm.plume_w = 5.0;
	lab::gas_share::Emitter heavy = weak;
	heavy.plume_w = -0.5;
	heavy.foot_x = 0.04;
	heavy.foot_y = 0.08;
	heavy.foot_radius_m = 0.01;
	heavy.pool_x = 0.1;
	heavy.pool_radius_m = 0.08;
	heavy.pool_depth_m = 0.01;
	heavy.pool_share = 0.3;
	for (const lab::gas_share::Emitter &e : { weak, warm, heavy }) {
		const so::Mouth m = so::mouth_of(e);
		for (double x = -0.3; x <= 0.3; x += 0.05) {
			for (double y = 0.0; y <= 0.5; y += 0.05) {
				CHECK(so::share_at(m, x, y) == doctest::Approx(lab::gas_share::share(e, x, y)).epsilon(1e-5).scale(1e-7));
			}
		}
	}
	// on a real bench: the pixel's mixture is Ui::smell_at's at the same point (a disc of nought)
	const auto smells = table();
	auto ui = opened(ACETONE_BENCH, 120);
	so::Head h;
	REQUIRE(ui->smell_overlay(smells.get(), h));
	float bx = 0, by = 0;
	REQUIRE(ui->locate("item:solvent", bx, by));
	for (float dy : { 20.0f, 60.0f, 120.0f, 300.0f }) {
		for (float dx : { -200.0f, 0.0f, 150.0f }) {
			const lab::smell::Point cursor = ui->smell_at(bx + dx, by - dy, 0.0f, smells.get());
			const so::Pixel p = so::pixel_at(h, bx + dx, by - dy);
			CHECK(p.intensity == doctest::Approx(cursor.intensity).epsilon(1e-4).scale(1e-7));
			for (size_t n = 0; n < lab::SMELL_NUMBERS; ++n) {
				CHECK(p.look[n] == doctest::Approx(cursor.look[n]).epsilon(1e-4).scale(1e-7));
			}
		}
	}
}

TEST_CASE("smell overlay: turned on and off by its button at a person's pace, it fades in and back with no jump and moves no digest (Stage 1496)") {
	const auto smells = table();
	auto ui = opened(ACETONE_BENCH, 60);
	const std::string digest = ui->lab().digest();
	float tx = 0, ty = 0;
	REQUIRE(ui->locate("view:smell", tx, ty));
	CHECK(!ui->smell_overlay_on());
	// the pointer brought from the middle of the screen over 0.6 s, past the button and back, then a second and a half
	const float sx = 960.0f, sy = 540.0f;
	for (int k = 1; k <= 36; ++k) {
		const float t = static_cast<float>(k) / 36.0f, over = 1.0f + 0.08f * std::sin(3.14159265f * t); // (an overshoot)
		ui->pointer(sx + (tx - sx) * std::min(t * over, 1.08f), sy + (ty - sy) * std::min(t * over, 1.08f), false);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(tx, ty, false);
	for (int k = 0; k < 90; ++k) {
		ui->frame(1.0 / 60.0);
	}
	so::Head h;
	(void)ui->smell_overlay(smells.get(), h);
	CHECK(h.layer == 0.0);
	// pressed for two frames, let go
	ui->pointer(tx, ty, true);
	ui->frame(1.0 / 60.0);
	ui->frame(1.0 / 60.0);
	ui->pointer(tx, ty, false);
	CHECK(ui->smell_overlay_on());
	double before = 0.0;
	int frames_to_full = -1;
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0);
		(void)ui->smell_overlay(smells.get(), h);
		CHECK(h.layer >= before);
		CHECK(h.layer - before <= 0.1);
		if (frames_to_full < 0 && h.layer >= 1.0) {
			frames_to_full = k + 1;
		}
		before = h.layer;
	}
	CHECK(frames_to_full >= static_cast<int>(so::FADE_S * 60.0) - 1);
	CHECK(frames_to_full <= static_cast<int>(so::FADE_S * 60.0) + 3); // (the two frames held down among them)
	// pressed again mid-fade (off, then on again at once): it turns back from where it is, no larger step
	ui->pointer(tx, ty, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(tx, ty, false);
	for (int k = 0; k < 6; ++k) {
		ui->frame(1.0 / 60.0);
		(void)ui->smell_overlay(smells.get(), h);
		CHECK(before - h.layer <= 0.1);
		CHECK(h.layer <= before);
		before = h.layer;
	}
	ui->pointer(tx, ty, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(tx, ty, false);
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0);
		(void)ui->smell_overlay(smells.get(), h);
		CHECK(std::fabs(h.layer - before) <= 0.1);
		before = h.layer;
	}
	CHECK(h.layer == 1.0);
	// the key does what the button does
	ui->key(lab::Ui::KeyText, 'S');
	CHECK(!ui->smell_overlay_on());
	// the smell's layer is in no digest (decision 19): the lab is as the frames alone left it
	auto twin = opened(ACETONE_BENCH, 60);
	for (int k = 0; k < 36 + 90 + 2 + 30 + 1 + 6 + 1 + 30; ++k) {
		twin->frame(1.0 / 60.0);
	}
	CHECK(ui->lab().digest() == twin->lab().digest());
	CHECK(digest != ui->lab().digest()); // (the lab did step meanwhile: the comparison above is not empty)
}
