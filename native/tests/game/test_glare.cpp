// Stage 1275: the eye's glare of the light past the display's white (docs/TDD_1275_FLAME_EDGES.md). The user's
// condition (inbox question 1259): glare stays only if its veil at 1 % is held to CIE's measured figure. These limits
// were set before any of the reference's numbers were read: within a tenth of CIE 135/1999's total glare equation (its
// eq. 8, as van den Berg et al. 2013 quote it in full; age 25, pigmentation 0.5), summed by hand over the light past
// the display's white, at angles of 0.1 to 2 degrees.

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

size_t ix(int x, int y, int w) {
	return static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x);
}

constexpr double PI = 3.14159265358979323846;

// CIE 135/1999's total glare equation (eq. 8): the veiling luminance over the illuminance at the eye (per steradian),
// theta in degrees; age 25, pigmentation 0.5 (the test's own, not the game's)
double cie_psf(double theta) {
	const double A = 25.0, p = 0.5, a = std::pow(A / 70.0, 4.0);
	const auto r = [](double t, double c) { return 1.0 + (t / c) * (t / c); };
	return (1.0 - 0.08 * a) * (9.2e6 / std::pow(r(theta, 0.0046), 1.5) + 1.5e5 / std::pow(r(theta, 0.045), 1.5)) +
		   (1.0 + 1.6 * a) * (400.0 / r(theta, 0.1) + 3e-8 * theta * theta + p * (1300.0 / std::pow(r(theta, 0.1), 1.5) + 0.8 / std::sqrt(r(theta, 0.1)))) + 0.0025 * p;
}

double y_of(const double *c) {
	return 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2];
}

// the light past the display's white of a pixel (what the display cannot show: past its brightest channel's 1, the
// colour scaled to it shown, the rest its excess)
void excess_of(const double *c, double out[3]) {
	const double b = std::max({ c[0], c[1], c[2] });
	for (int k = 0; k < 3; ++k) {
		out[k] = b > 1.0 ? c[k] * (1.0 - 1.0 / b) : 0.0;
	}
}

// the veil at pixel (x, y) by hand: every other pixel's excess times its solid angle times CIE's equation at its angle
double veil_by_hand(const std::vector<double> &rgb, int w, int h, double deg_per_px, int x, int y) {
	const double omega = (deg_per_px * PI / 180.0) * (deg_per_px * PI / 180.0);
	double sum = 0.0;
	for (int j = 0; j < h; ++j) {
		for (int i = 0; i < w; ++i) {
			if (i == x && j == y) {
				continue;
			}
			double e[3];
			excess_of(&rgb[3 * ix(i, j, w)], e);
			const double ey = y_of(e);
			if (ey > 0.0) {
				sum += ey * omega * cie_psf(std::hypot(i - x, j - y) * deg_per_px);
			}
		}
	}
	return sum;
}

} // namespace

TEST_CASE("glare: the eye's veil of a small light past the display's white is CIE 135's total glare equation at 0.1 to 2 degrees, within a tenth (Stage 1275)") {
	const int w = 161, h = 161;
	const double deg_per_px = 0.04; // (a person at the bench, 0.5 m, a pixel of 0.35 mm)
	std::vector<double> rgb(ix(0, h, w) * 3, 0.0);
	for (int j = 79; j <= 81; ++j) {
		for (int i = 79; i <= 81; ++i) {
			for (int k = 0; k < 3; ++k) {
				rgb[3 * ix(i, j, w) + static_cast<size_t>(k)] = 300.0; // 300 display whites, 3 x 3 pixels
			}
		}
	}
	const std::vector<double> veil = lab::optics_glare_veil(rgb, w, h, deg_per_px);
	REQUIRE(veil.size() == rgb.size());
	for (const double theta : { 0.1, 0.2, 0.5, 1.0, 2.0 }) {
		const int x = 80 + static_cast<int>(std::lround(theta / deg_per_px)), y = 80;
		const double got = y_of(&veil[3 * ix(x, y, w)]), want = veil_by_hand(rgb, w, h, deg_per_px, x, y);
		MESSAGE("at " << theta << " deg: the veil " << got << ", CIE's " << want);
		CHECK(got == doctest::Approx(want).epsilon(0.1));
	}
	// and none where no light is past the white
	std::vector<double> dim(rgb.size(), 0.5);
	const std::vector<double> none = lab::optics_glare_veil(dim, w, h, deg_per_px);
	CHECK(*std::max_element(none.begin(), none.end()) == 0.0);
}

TEST_CASE("glare: at 1 % of the room's lights the veil beside a salt's flame is CIE 135's by hand, within a tenth (Stage 1275)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/benches/flames.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	for (int i = 0; i < 120; ++i) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "flame_test", "burner": "burner", "from": "barium"})", why), why);
	MESSAGE("barium: at its light's most " << reach::to_dip_peak(*ui) << " s after the dip, then the lights dimmed as before"); // (Stage 1575)
	// the lights down to 1 %: four clicks, each followed (Stage 1222)
	for (int c = 0; c < 4; ++c) {
		float x = 0, y = 0;
		REQUIRE(reach::locate(*ui, "lights", x, y));
		ui->pointer(x, y, false);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
		for (int f = 0; f < 45; ++f) {
			ui->frame(1.0 / 60.0);
		}
	}
	REQUIRE(ui->room_level() == doctest::Approx(0.01));
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:burner", bx, by));
	ui->zoom(bx, by - 40.0f, 2.0f);
	for (int i = 0; i < 30; ++i) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE_MESSAGE(reach::flame_cut_off(*ui, "item:burner").empty(), reach::flame_cut_off(*ui, "item:burner")); // (Stage 1607)
	REQUIRE(ui->locate("item:burner", bx, by));
	// the flame's middle third of its height and the wall beside it: the light as the eye takes it (after its exposure)
	const int w = 120, h = 90, x0 = static_cast<int>(bx) - w / 2, y0 = static_cast<int>(by) - 200 - h / 2;
	const double gain = lab::optics_exposure_target(ui->room_level()); // (the truth in shares of the room's white)
	std::vector<double> rgb(ix(0, h, w) * 3);
	for (int j = 0; j < h; ++j) {
		for (int i = 0; i < w; ++i) {
			double c[3];
			lab::optics_truth(ui->optics(), x0 + i, y0 + j, c);
			for (int k = 0; k < 3; ++k) {
				rgb[3 * ix(i, j, w) + static_cast<size_t>(k)] = c[k] * gain;
			}
		}
	}
	const double deg_per_px = ui->eye_deg_per_px();
	MESSAGE("a pixel at the eye: " << deg_per_px << " deg");
	CHECK(deg_per_px > 0.0);
	const std::vector<double> veil = lab::optics_glare_veil(rgb, w, h, deg_per_px);
	REQUIRE(veil.size() == rgb.size());
	// the flame's left edge on the middle row: its first pixel past the display's white
	const int y = h / 2;
	int edge = -1;
	for (int i = 0; i < w && edge < 0; ++i) {
		const double *c = &rgb[3 * ix(i, y, w)];
		edge = std::max({ c[0], c[1], c[2] }) > 1.0 ? i : -1;
	}
	REQUIRE(edge > 0);
	for (const double theta : { 0.1, 0.3, 0.6 }) {
		const int x = edge - static_cast<int>(std::lround(theta / deg_per_px));
		if (x < 0) {
			continue;
		}
		const double got = y_of(&veil[3 * ix(x, y, w)]), want = veil_by_hand(rgb, w, h, deg_per_px, x, y);
		MESSAGE(theta << " deg left of the flame: the veil " << got << " display whites, CIE's " << want);
		CHECK(got == doctest::Approx(want).epsilon(0.1));
	}
}
