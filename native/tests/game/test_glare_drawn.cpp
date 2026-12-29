// Stage 1332: the eye's glare drawn (docs/TDD_1332_GLARE.md; GAME_SPEC §12.5 "A light past the display's white").
// These limits were written before any of the pass's numbers were read:
// - the pass's veil (its own text, compiled as C++: optics_glare_drawn) within a tenth of Stage 1275's reference
//   (optics_glare_veil, held within a tenth of CIE 135/1999's equation) at 0.1 to 2 degrees from a light past the
//   display's white, at the zoomed view's pixel (0.04 degrees) and at the bench's first view's (0.195; from a pixel out);
// - the same beside a salt's flame at 1 % of the room's lights; and on the GPU (tools/glare_check.py, the same tenth);
// - where nothing is past the display's white (the lit bench, its walls, its glass, its burner out) the picture is the
//   same to the byte (the plain flame lit is past it: its inner cone's light, Stage 1332's first run found, so it has a
//   veil of its own, measured below with no limit);
// - the lights dragged at a person's pace over a lit salt's flame: the veil beside it moves by less than a quarter (in
//   its logarithm) a frame, never at once (SM1).

#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "pupil.hpp"
#include "reach.hpp"

namespace {

size_t ix(int x, int y, int w) {
	return static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x);
}

double y_of(const double *c) {
	return 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2];
}

constexpr double TENTH = 0.1, A_FRAME = 0.25;

// a small light past the display's white: 3 x 3 pixels at 300 display whites in the middle of 161 x 161
std::vector<double> small_light(int w, int h) {
	std::vector<double> rgb(ix(0, h, w) * 3, 0.0);
	for (int j = h / 2 - 1; j <= h / 2 + 1; ++j) {
		for (int i = w / 2 - 1; i <= w / 2 + 1; ++i) {
			for (int k = 0; k < 3; ++k) {
				rgb[3 * ix(i, j, w) + static_cast<size_t>(k)] = 300.0;
			}
		}
	}
	return rgb;
}

std::unique_ptr<lab::Ui> flames(const char *salt) {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/benches/flames.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	for (int i = 0; i < 120; ++i) {
		ui->frame(1.0 / 60.0);
	}
	if (salt != nullptr) {
		REQUIRE_MESSAGE(ui->lab().command(std::string(R"({"do": "flame_test", "burner": "burner", "from": ")") + salt + "\"}", why), why);
		MESSAGE(salt << ": at its light's most " << reach::to_dip_peak(*ui) << " s after the dip"); // (Stage 1575: a second after it before)
	}
	return ui;
}

void dim(lab::Ui &ui) {
	for (int c = 0; c < 4; ++c) {
		float x = 0, y = 0;
		REQUIRE(reach::locate(ui, "lights", x, y));
		ui.pointer(x, y, false);
		ui.pointer(x, y, true);
		ui.pointer(x, y, false);
		for (int f = 0; f < 45; ++f) {
			ui.frame(1.0 / 60.0);
		}
	}
	REQUIRE(ui.room_level() == doctest::Approx(0.01));
}

// the view at twice its first, at rest, its scene made at it
void zoomed(lab::Ui &ui) {
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui.locate("item:burner", bx, by));
	ui.zoom(bx, by - 40.0f, 2.0f);
	for (int i = 0; i < 30 || (ui.view_moving() && i < 900); ++i) {
		ui.frame(1.0 / 60.0);
	}
	REQUIRE_MESSAGE(reach::flame_cut_off(ui, "item:burner").empty(), reach::flame_cut_off(ui, "item:burner")); // (Stage 1607)
	(void)ui.optics();
	REQUIRE(ui.scene_view() == ui.view());
}

// the light as the eye takes it (the truth at the exposure the room's lights as drawn ask) over w x h from (x0, y0)
std::vector<double> region(lab::Ui &ui, int x0, int y0, int w, int h) {
	const double gain = lab::optics_exposure_target(ui.optics().lights_level);
	std::vector<double> rgb(ix(0, h, w) * 3);
	for (int j = 0; j < h; ++j) {
		for (int i = 0; i < w; ++i) {
			double c[3];
			lab::optics_truth(ui.optics(), x0 + i, y0 + j, c);
			for (int k = 0; k < 3; ++k) {
				rgb[3 * ix(i, j, w) + static_cast<size_t>(k)] = c[k] * gain;
			}
		}
	}
	return rgb;
}

int first_past_white(const std::vector<double> &rgb, int w, int y) {
	for (int i = 0; i < w; ++i) {
		const double *c = &rgb[3 * ix(i, y, w)];
		if (std::max({ c[0], c[1], c[2] }) > 1.0) {
			return i;
		}
	}
	return -1;
}

} // namespace

TEST_CASE("glare drawn: the pass's veil of a small light past the display's white is the reference's within a tenth at 0.1 to 2 degrees (Stage 1332)") {
	const int w = 161, h = 161;
	const std::vector<double> rgb = small_light(w, h);
	for (const double deg_per_px : { 0.04, 0.195 }) {
		CAPTURE(deg_per_px);
		const lab::OpticsGlare g = lab::optics_glare_fit(deg_per_px, w, h);
		REQUIRE(g.levels > 0);
		const std::vector<double> drawn = lab::optics_glare_drawn(rgb, w, h, g), veil = lab::optics_glare_veil(rgb, w, h, deg_per_px);
		REQUIRE(drawn.size() == rgb.size());
		for (const double theta : { 0.1, 0.2, 0.5, 1.0, 2.0 }) {
			const int d = static_cast<int>(std::lround(theta / deg_per_px));
			if (d < 2) {
				continue; // (under a pixel beside the light's own: the reference's first is its pixel's neighbour)
			}
			const int x = w / 2 + 1 + d, y = h / 2;
			const double got = y_of(&drawn[3 * ix(x, y, w)]), want = y_of(&veil[3 * ix(x, y, w)]);
			MESSAGE(deg_per_px << " deg a pixel, " << theta << " deg out: drawn " << got << ", the reference's " << want);
			CHECK(got == doctest::Approx(want).epsilon(TENTH));
		}
	}
}

TEST_CASE("glare drawn: beside a salt's flame at 1 % of the room's lights the pass's veil is the reference's within a tenth (Stage 1332)") {
	auto ui = flames("barium");
	dim(*ui);
	zoomed(*ui);
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:burner", bx, by));
	const int w = 120, h = 90, x0 = static_cast<int>(bx) - w / 2, y0 = static_cast<int>(by) - 200 - h / 2;
	const std::vector<double> rgb = region(*ui, x0, y0, w, h);
	const double deg_per_px = ui->eye_deg_per_px();
	const lab::OpticsGlare g = lab::optics_glare_fit(deg_per_px, w, h);
	const std::vector<double> drawn = lab::optics_glare_drawn(rgb, w, h, g), veil = lab::optics_glare_veil(rgb, w, h, deg_per_px);
	const int y = h / 2, edge = first_past_white(rgb, w, y);
	REQUIRE(edge > 0);
	for (const double theta : { 0.1, 0.3, 0.6 }) {
		const int x = edge - static_cast<int>(std::lround(theta / deg_per_px));
		if (x < 0) {
			continue;
		}
		const double got = y_of(&drawn[3 * ix(x, y, w)]), want = y_of(&veil[3 * ix(x, y, w)]);
		MESSAGE(theta << " deg left of the flame: drawn " << got << " display whites, the reference's " << want);
		CHECK(got == doctest::Approx(want).epsilon(TENTH));
	}
}

TEST_CASE("glare drawn: where nothing is past the display's white the picture is the same to the byte: the lit bench, its walls, its glass, its burner out (Stage 1332)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/benches/flames.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int i = 0; i < 60; ++i) {
		ui->frame(1.0 / 60.0);
	}
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:burner", bx, by));
	// the burner, out, and the bench about it (its flask among them), at the first view
	const int w = 320, h = 240, x0 = static_cast<int>(bx) - w / 2, y0 = static_cast<int>(by) - h + 40;
	const std::vector<double> rgb = region(*ui, x0, y0, w, h);
	double most = 0.0;
	for (const double v : rgb) {
		most = std::max(most, v);
	}
	MESSAGE("the brightest channel lit: " << most << " display whites");
	REQUIRE(most <= 1.0);
	const lab::OpticsGlare g = lab::optics_glare_fit(ui->eye_deg_per_px(), w, h);
	const std::vector<double> drawn = lab::optics_glare_drawn(rgb, w, h, g);
	CHECK(*std::max_element(drawn.begin(), drawn.end()) == 0.0);
	// and each pixel of the picture as shown, put through the glare's composite with that veil, the same bytes
	const std::vector<uint8_t> shown = lab::optics_picture(ui->optics(), x0, y0, w, h);
	REQUIRE(shown.size() == ix(0, h, w) * 4);
	size_t moved = 0;
	for (size_t i = 0; i < ix(0, h, w); ++i) {
		uint8_t px[4] = { shown[4 * i], shown[4 * i + 1], shown[4 * i + 2], shown[4 * i + 3] };
		const uint8_t was[4] = { px[0], px[1], px[2], px[3] };
		lab::optics_glare_shown(px, &rgb[3 * i], &drawn[3 * i], ui->optics().lights_level, lab::optics_exposure_target(ui->optics().lights_level));
		moved += std::equal(px, px + 4, was) ? 0 : 1;
	}
	CHECK(moved == 0);
}

TEST_CASE("glare drawn: the lights dragged at a person's pace over a lit salt's flame, frame by frame: the veil beside it follows, never at once (Stage 1332)") {
	auto ui = flames("sodium");
	zoomed(*ui);
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:burner", bx, by));
	// a strip across the flame, the veil 0.3 degrees beside it within it (1,024 truths a frame, 150 frames: 96 x 48 ran
	// past the gate's 900 s on a runner)
	const int w = 64, h = 16, x0 = static_cast<int>(bx) - w / 2, y0 = static_cast<int>(by) - 200 - h / 2;
	const double deg_per_px = ui->eye_deg_per_px();
	const lab::OpticsGlare g = lab::optics_glare_fit(deg_per_px, w, h);
	const int y = h / 2, edge = first_past_white(region(*ui, x0, y0, w, h), w, y);
	REQUIRE(edge > 0);
	const int x = edge - static_cast<int>(std::lround(0.3 / deg_per_px));
	REQUIRE(x >= 0);
	float lx = 0, ly = 0;
	REQUIRE(reach::locate(*ui, "lights", lx, ly));
	ui->pointer(lx, ly, false);
	ui->pointer(lx, ly, true);
	double before = -1.0, first = -1.0, worst = 0.0;
	// to the left, 2 pixels a frame (a person's drag): 1 % in 220 px, then let go and 30 frames more
	for (int f = 0; f < 150; ++f) {
		if (f < 120) {
			ui->pointer(lx - 2.0f * static_cast<float>(f + 1), ly, true);
		} else if (f == 120) {
			ui->pointer(lx - 240.0f, ly, false);
		}
		ui->frame(1.0 / 60.0);
		const std::vector<double> rgb = region(*ui, x0, y0, w, h);
		const std::vector<double> drawn = lab::optics_glare_drawn(rgb, w, h, g);
		const double v = y_of(&drawn[3 * ix(x, y, w)]);
		REQUIRE(v > 0.0);
		if (before > 0.0) {
			worst = std::max(worst, std::abs(std::log(v / before)));
		}
		first = first < 0.0 ? v : first;
		before = v;
	}
	MESSAGE("the veil 0.3 deg beside the flame: lit " << first << ", at 1 % " << before << " display whites; its most a frame " << worst << " (logarithm)");
	CHECK(ui->room_level() == doctest::Approx(0.01));
	CHECK(before > first);
	CHECK(worst <= A_FRAME);
}

TEST_CASE("glare drawn: a plain flame lit, its inner cone past the display's white: its veil and what it moves, measured (Stage 1332)") {
	auto ui = flames(nullptr);
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:burner", bx, by));
	const int w = 320, h = 240, x0 = static_cast<int>(bx) - w / 2, y0 = static_cast<int>(by) - h + 40;
	const std::vector<double> rgb = region(*ui, x0, y0, w, h);
	const lab::OpticsGlare g = lab::optics_glare_fit(ui->eye_deg_per_px(), w, h);
	const std::vector<double> drawn = lab::optics_glare_drawn(rgb, w, h, g);
	const std::vector<uint8_t> shown = lab::optics_picture(ui->optics(), x0, y0, w, h);
	double most = 0.0, veil = 0.0;
	int moved = 0, codes = 0;
	for (size_t i = 0; i < ix(0, h, w); ++i) {
		most = std::max({ most, rgb[3 * i], rgb[3 * i + 1], rgb[3 * i + 2] });
		veil = std::max(veil, y_of(&drawn[3 * i]));
		uint8_t px[4] = { shown[4 * i], shown[4 * i + 1], shown[4 * i + 2], shown[4 * i + 3] };
		lab::optics_glare_shown(px, &rgb[3 * i], &drawn[3 * i], ui->optics().lights_level, lab::optics_exposure_target(ui->optics().lights_level));
		int off = 0;
		for (int k = 0; k < 3; ++k) {
			off = std::max(off, std::abs(static_cast<int>(px[k]) - static_cast<int>(shown[4 * i + static_cast<size_t>(k)])));
		}
		moved += off > 0 ? 1 : 0;
		codes = std::max(codes, off);
	}
	MESSAGE("the plain flame lit: its brightest channel " << most << " display whites; its veil at most " << veil << "; " << moved << " of " << w * h << " pixels moved, by " << codes << " codes at most");
	CHECK(most > 1.0);
}

TEST_CASE("glare drawn: the infrared view has none, and the visible has its own again after it (Stage 1743)") {
	// what the infrared view reads is the band's signal, the room's its 1: taken for light, each body at the room's
	// temperature and over was past the white, and the glare drew it so over the camera's palette (make screenshots:
	// 76,416 pixels visibly off)
	std::string why;
	const std::unique_ptr<lab::Ui> opened = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(opened != nullptr, why);
	lab::Ui &ui = *opened;
	ui.frame(1.0 / 60.0);
	const double visible = ui.eye_deg_per_px();
	CHECK(visible > 0.0);
	ui.set_infrared(true);
	ui.frame(1.0 / 60.0);
	CHECK(ui.eye_deg_per_px() == 0.0);
	CHECK(lab::optics_glare_fit(ui.eye_deg_per_px(), 1920, 1080).levels == 0);
	ui.set_infrared(false);
	ui.frame(1.0 / 60.0);
	CHECK(ui.eye_deg_per_px() == visible);
}
