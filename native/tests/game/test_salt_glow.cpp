// Stage 1293: a salt's glow follows the flame's heat (GAME_SPEC §12.5 "A flame's fields"; docs/TDD_1293_SALT_GLOW.md).
// No measured profile across a seeded flame's edge with the air was found (Thorin, Paiva and Schmidt 2023's potassium
// is within a shrouded flat flame); the edge is declared (data/simplifications.json "flame_salt_edge"): a metal's
// light, thermal, falls with the Boltzmann factor of its line across the outer mixing layer's fall of temperature, a
// decade for some 300 to 400 K near 1800 to 2200 K, so about a decade a millimetre where a Bunsen's mixing layer is a
// few millimetres wide; held within 0.5 to 1.5 decades a millimetre. These limits were set before any number was read.

#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "pupil.hpp"
#include "reach.hpp"

namespace {

constexpr double PI = 3.14159265358979323846;

double luminance(const double c[3]) {
	return 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2];
}

void oklab(const double rgb[3], double out[3]) {
	const double l = std::cbrt(std::max(0.4122214708 * rgb[0] + 0.5363325363 * rgb[1] + 0.0514459929 * rgb[2], 0.0));
	const double m = std::cbrt(std::max(0.2119034982 * rgb[0] + 0.6806995451 * rgb[1] + 0.1073969566 * rgb[2], 0.0));
	const double s = std::cbrt(std::max(0.0883024619 * rgb[0] + 0.2817188376 * rgb[1] + 0.6299787005 * rgb[2], 0.0));
	out[0] = 0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s;
	out[1] = 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s;
	out[2] = 0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s;
}

// where a row's values, from the middle outward (index 0 the wall's side), first fall under `share` of `most`: the
// crossing between the last pixel at or over it and the first under it, linear
double crossing(const std::vector<double> &row, int middle, double share, double most) {
	for (int x = middle; x > 0; --x) {
		const double a = row[static_cast<size_t>(x)], b = row[static_cast<size_t>(x - 1)];
		if (a >= share * most && b < share * most) {
			return x - (a - share * most) / std::max(a - b, 1e-300);
		}
	}
	return 0.0;
}

struct Edge {
	double decades_per_mm = 0.0; // the flame's own light, 10 % to 1 % of its row's most
	double shown_px = 0.0; // the shown edge, 90 % to 10 % of its OKLab distance from the wall
};

// the flame's left edge at its mid-height (zoom 2), its light as the eye takes it at the room's level
Edge edge_of(lab::Ui &ui, double px_per_mm) {
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui.locate("item:burner", bx, by));
	const int y = static_cast<int>(by) - 200, middle = 70, x0 = static_cast<int>(bx) - middle;
	const double level = ui.room_level(), e = lab::optics_exposure_target(level);
	std::vector<double> own(static_cast<size_t>(middle + 1)), d(own.size());
	double wall_y = 0.0, wall_lab[3] = { 0.0, 0.0, 0.0 };
	for (int i = 0; i <= middle; ++i) {
		double c[3];
		lab::optics_truth(ui.optics(), x0 + i, y, c);
		double shown[3] = { c[0] * e, c[1] * e, c[2] * e };
		lab::optics_display_light(shown, level, e);
		lab::gamut_map(shown);
		double lab_[3];
		oklab(shown, lab_);
		if (i == 0) {
			wall_y = luminance(c);
			std::copy(lab_, lab_ + 3, wall_lab);
		}
		own[static_cast<size_t>(i)] = luminance(c) - wall_y;
		d[static_cast<size_t>(i)] = std::hypot(lab_[0] - wall_lab[0], lab_[1] - wall_lab[1], lab_[2] - wall_lab[2]);
	}
	const double most = *std::max_element(own.begin(), own.end()), far = *std::max_element(d.begin(), d.end());
	Edge out;
	const double x10 = crossing(own, middle, 0.1, most), x1 = crossing(own, middle, 0.01, most);
	out.decades_per_mm = x10 > x1 ? px_per_mm / (x10 - x1) : 0.0;
	out.shown_px = crossing(d, middle, 0.9, far) - crossing(d, middle, 0.1, far);
	MESSAGE("level " << level << ": the flame's own light " << most << " room whites at its most, 10 % at " << x10 << " px, 1 % at " << x1 << " px (" << out.decades_per_mm
					 << " decades a mm); shown 90 to 10 % in " << out.shown_px << " px");
	return out;
}

// a salt's flame in the flames bench, the room's lights at full or clicked down to 1 % (as the glare test does: four clicks,
// each followed), the view zoomed 2 at its flame; its edge
Edge session(const char *salt, bool dim) {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/benches/flames.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	for (int i = 0; i < 120; ++i) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE_MESSAGE(ui->lab().command(std::string(R"({"do": "flame_test", "burner": "burner", "from": ")") + salt + "\"}", why), why);
	for (int c = 0; c < 4; ++c) {
		if (dim) {
			float x = 0, y = 0;
			REQUIRE(reach::locate(*ui, "lights", x, y));
			ui->pointer(x, y, false);
			ui->pointer(x, y, true);
			ui->pointer(x, y, false);
		}
		for (int f = 0; f < 45; ++f) {
			ui->frame(1.0 / 60.0);
		}
	}
	REQUIRE(ui->room_level() == doctest::Approx(dim ? 0.01 : 1.0));
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:burner", bx, by));
	ui->zoom(bx, by - 40.0f, 2.0f);
	// at rest at its view, the scene made at it (a view in motion keeps the scene it was made at)
	for (int i = 0; i < 30 || (ui->view_moving() && i < 900); ++i) {
		ui->frame(1.0 / 60.0);
	}
	(void)ui->optics(); // (made at rest, at the view now)
	REQUIRE(ui->scene_view() == ui->view());
	// a millimetre of the bench in pixels (half a metre from the eye: Ui::eye_deg_per_px)
	const double px_per_mm = 1.0 / (ui->eye_deg_per_px() * PI / 180.0 * 50.0) / 10.0;
	MESSAGE(std::string(salt) << ": " << px_per_mm << " px a mm (pass scale " << ui->pass_scale() << ", view scale " << ui->scene_view().scale << ")");
	REQUIRE(px_per_mm > 1.0); // (zoomed: the bench at 2x its first view)
	return edge_of(*ui, px_per_mm);
}

} // namespace

TEST_CASE("salt glow: at a salt flame's mid-height its light falls a decade a millimetre (0.5 to 1.5) into the air, and its shown edge takes 3 pixels or more at zoom 2, lit and at 1 % (Stage 1293)") {
	for (const char *salt : { "sodium", "barium" }) {
		INFO(salt);
		const Edge lit = session(salt, false), dim = session(salt, true);
		// the flame's own light (at 1 %, where it stands far over the wall's): the declared fall
		CHECK(dim.decades_per_mm >= 0.5);
		CHECK(dim.decades_per_mm <= 1.5);
		CHECK(lit.shown_px >= 3.0);
		CHECK(dim.shown_px >= 3.0);
	}
}
