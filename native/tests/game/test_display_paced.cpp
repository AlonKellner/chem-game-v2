// Stage 1275: the display's rules at a person's pace (GAME_SPEC §12.5 "A light past the display's white", §18 SM1;
// docs/TDD_1275_FLAME_EDGES.md). The room's lights dragged from 100 % to 1 %, two pixels a frame, over a lit salt's
// flame (sodium; barium and copper, greens), the view at twice its first; frame by frame, what the screen shows of a row of
// pixels across the flame (the light as the eye takes it, at the exposure the screen's meter has stepped to, through
// optics_display_light and the gamut, in 8 bits). These limits were written before any of its numbers were read:
// - no pixel's shown colour moves by more than SM1's `moved` (lab/smooth.hpp SmoothMeasure: 4, half of what is visible
//   side by side) in any one frame: no jump where the whitening starts (L* 100), nor where Bezold-Bruecke's 100 and
//   1000 troland edges fall; and the drag carries some pixel across each of the three, so each is passed;
// - the room's wall (every pixel of the row under the shoulder's knee, read from the shader's own SHOULDER_KNEE line, 0.85857 linear: it was typed 0.86, and was changed after the wall check read 2 pixels the shoulder moves at barium's peak; the user, q1838, 2026-12-27 23:11Z: "Recommendation approved") is never moved by the display's
//   rules: optics_display_light leaves it as it is, to the bit.

#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/smooth.hpp"
#include "lab/ui.hpp"

#include "chem/optics.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "pupil.hpp"
#include "reach.hpp"

namespace {

// the display shoulder's own knee, read from its line in the shader (optics_pixel.glsl SHOULDER_KNEE), not typed a second time: the user,
// see the records: inbox/user_words.md, the 2026-12-27T23:11Z line, [q1838] "Recommendation approved.";
// inbox/verdicts.jsonl, id 1838, by "user", answered, the same words;
// the question in inbox/for_user.md, section 2026-12-27T23:01Z, option (a): "let the test use the display's own exact number, read from the same place in the code". The approval covers exactly the KNEE read from SHOULDER_KNEE and no other limit in Stage 1575;
// q1838, 2026-12-27 23:11Z: "Recommendation approved" (a pixel between 0.85857 and 0.86 is moved by the shoulder, so 0.86 let the wall check fail)
double shoulder_knee() { // (read once, at its first use in a test, never at the binary's start)
	static const double knee = [] {
	const std::string src = pupil::read("native/game/shader/optics_pixel.glsl");
	const std::string key = "const float SHOULDER_KNEE = ";
	const size_t at = src.find(key);
	if (at == std::string::npos) {
		throw std::runtime_error("SHOULDER_KNEE is gone from the shader");
	}
	return std::stod(src.substr(at + key.size()));
	}();
	return knee;
}

const double MOVED = lab::SmoothMeasure{}.moved;

lab::CieLab shown_of(const double rgb[3]) {
	return lab::shown(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
			0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
}

double y_of(const double *c) {
	return 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2];
}

// `edges`: the drag must carry some pixel across each edge (the test's premise); without it, only its moves and its wall
void paced(const char *salt, bool edges = true) {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/benches/flames.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	for (int i = 0; i < 120; ++i) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE_MESSAGE(ui->lab().command(std::string(R"({"do": "flame_test", "burner": "burner", "from": ")") + salt + "\"}", why), why);
	MESSAGE(std::string(salt) << ": at its light's most " << reach::to_dip_peak(*ui) << " s after the dip"); // (Stage 1575: a second after it before)
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:burner", bx, by));
	ui->zoom(bx, by - 40.0f, 2.0f);
	for (int i = 0; i < 30 || (ui->view_moving() && i < 900); ++i) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE_MESSAGE(reach::flame_cut_off(*ui, "item:burner").empty(), reach::flame_cut_off(*ui, "item:burner")); // (Stage 1607)
	REQUIRE(ui->locate("item:burner", bx, by));
	// a row across the flame, 200 px above the burner (its inner cone and its body), 96 px wide
	const int w = 96, x0 = static_cast<int>(bx) - w / 2;
	float lx = 0, ly = 0;
	REQUIRE(reach::locate(*ui, "lights", lx, ly));
	ui->pointer(lx, ly, false);
	ui->pointer(lx, ly, true);
	double exposure = lab::optics_exposure_target(ui->optics().lights_level), worst = 0.0;
	int wall = 0, wall_moved = 0;
	// each pixel's least and most, over the drag, of its L* (in Y: 1 the room's white) and its trolands
	std::vector<double> y_least(static_cast<size_t>(w), 1e300), y_most(static_cast<size_t>(w), 0.0), td_least(static_cast<size_t>(w), 1e300), td_most(static_cast<size_t>(w), 0.0);
	std::vector<lab::CieLab> before;
	for (int f = 0; f < 150; ++f) {
		if (f < 120) {
			ui->pointer(lx - 2.0f * static_cast<float>(f + 1), ly, true);
		} else if (f == 120) {
			ui->pointer(lx - 240.0f, ly, false);
		}
		ui->frame(1.0 / 60.0);
		REQUIRE(ui->locate("item:burner", bx, by));
		const int y = static_cast<int>(by) - 200;
		const double level = ui->optics().lights_level;
		exposure = lab::optics_exposure_step(exposure, lab::optics_exposure_target(level), 1.0 / 60.0);
		const double cd = 100.0 * level / exposure, pupil = lab::optics_pupil_mm2(100.0 * level);
		std::vector<lab::CieLab> now(static_cast<size_t>(w));
		for (int i = 0; i < w; ++i) {
			double c[3];
			lab::optics_truth(ui->optics(), x0 + i, y, c);
			for (double &v : c) {
				v *= exposure;
			}
			const double kept[3] = { c[0], c[1], c[2] };
			const double td = y_of(c) * cd * pupil;
			const size_t k = static_cast<size_t>(i);
			y_least[k] = std::min(y_least[k], y_of(c));
			y_most[k] = std::max(y_most[k], y_of(c));
			td_least[k] = std::min(td_least[k], td);
			td_most[k] = std::max(td_most[k], td);
			lab::optics_display_light(c, level, exposure);
			if (std::max({ kept[0], kept[1], kept[2] }) < shoulder_knee() && y_of(kept) < 1.0 && td < 100.0) {
				++wall;
				wall_moved += (c[0] != kept[0] || c[1] != kept[1] || c[2] != kept[2]) ? 1 : 0;
			}
			lab::gamut_map(c);
			now[static_cast<size_t>(i)] = shown_of(c);
			if (!before.empty()) {
				worst = std::max(worst, lab::eye_difference(before[static_cast<size_t>(i)], now[static_cast<size_t>(i)]));
			}
		}
		before = now;
	}
	// the pixels the drag carried across each edge: under it at one frame, past it at another
	int across_white = 0, across_100 = 0, across_1000 = 0;
	for (size_t k = 0; k < static_cast<size_t>(w); ++k) {
		across_white += (y_least[k] < 1.0 && y_most[k] > 1.0) ? 1 : 0;
		across_100 += (td_least[k] < 100.0 && td_most[k] > 100.0) ? 1 : 0;
		across_1000 += (td_least[k] < 1000.0 && td_most[k] > 1000.0) ? 1 : 0;
	}
	MESSAGE(std::string(salt) << ": the most a pixel's shown colour moved in a frame " << worst << " (SM1's moved " << MOVED << "); pixels carried across the room's white "
				 << across_white << ", 100 td " << across_100 << ", 1000 td " << across_1000 << " of " << w << "; the wall's pixel-frames " << wall << ", moved by the rules "
				 << wall_moved);
	CHECK(ui->room_level() == doctest::Approx(0.01));
	if (edges) {
		CHECK(across_white > 0);
		CHECK(across_100 > 0);
		CHECK(across_1000 > 0);
	}
	CHECK(wall > 0);
	CHECK(wall_moved == 0);
	CHECK(worst <= MOVED);
}

} // namespace

TEST_CASE("display paced: the lights dragged at a person's pace from 100 % to 1 % over a lit sodium flame: what the screen shows moves by less than SM1's step in any frame, the wall never by the display's rules (Stage 1275)") {
	paced("sodium");
}

// (Stage 1275, after reading the merged gate) barium's flame under Stage 1296's free atoms (0.0035 of its atoms free) is a
// quarter dimmer at its middle (150 room whites at 1 %, 195 before): the drag no longer carries an edge pixel across the
// room's white or 1000 td (its edge pixels 0.60 to 0.87 white and 696 to 971 td, before 0.77 to 1.09 and 848 to 1159), so
// its premise is dropped for it and carried by copper's flame, a green under 1296's physics; its moves and wall kept
TEST_CASE("display paced: the same over a lit barium flame, a green, its moves and its wall (Stage 1275)") {
	paced("barium", false);
}

TEST_CASE("display paced: the same over a lit copper flame, a green, the drag carrying it across each edge (Stage 1275)") {
	paced("copper");
}
