// Stage 1293: a salt's glow follows the flame's heat, and its side falls as real salt flames are photographed to (GAME_SPEC
// §12.5 "A flame's fields"; docs/TDD_1293_SALT_GLOW.md). The rate is measured (data/flame.json "salt_edge"; Stage 1332,
// docs/TDD_1332_GLARE.md §5): Skyr's photographed sodium and lithium flames fall 0.8 decades a millimetre at their side
// (0.5 to 1.3 by the photographs' scale). Measured here as the photographs were (photo_fall.py, the same method on both):
// the drawn truth's linear luminance less each row's background (its 5th percentile), the log10's least-squares slope
// where the light stands between 3 % and 60 % of the row's peak. These limits were written before any number was read:
// - the fall, the median over the flame's middle rows and both its sides: 0.8 decades a mm within a fifth (0.64 to 0.96;
//   the photographs' tone curve alone puts a fifth on their slope);
// - SM1 (lab/smooth.hpp SmoothMeasure's `moved`, 4): as the salt's load fades and as the room's lights are dragged, no
//   pixel of a row across the flame's edge moves by more than SM1's step in a frame, and the edge's place (where the row's
//   own light falls to 3 % of its peak) by no more than half a pixel.

#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/smooth.hpp"
#include "lab/ui.hpp"

#include "chem/optics.hpp"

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
const double MOVED = lab::SmoothMeasure{}.moved;

double luminance(const double c[3]) {
	return 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2];
}

lab::CieLab shown_of(const double rgb[3]) {
	return lab::shown(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
			0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
}

// a row's own light: its luminance less its background (its 5th percentile), as photo_fall.py takes it
std::vector<double> own_light(std::vector<double> row) {
	std::vector<double> sorted = row;
	std::sort(sorted.begin(), sorted.end());
	const double bg = sorted[sorted.size() / 20];
	for (double &v : row) {
		v = std::max(v - bg, 1e-6);
	}
	return row;
}

// photo_fall.py's slope of one side of a row (decades a pixel; 0: under 4 points): from its peak outward until it falls
// under 3 % of the peak, the points at or under 60 % of it
double side_fall(const std::vector<double> &ys, int step) {
	const int k = static_cast<int>(std::max_element(ys.begin(), ys.end()) - ys.begin());
	const double peak = ys[static_cast<size_t>(k)];
	std::vector<std::pair<double, double>> pts;
	for (int i = k; i >= 0 && i < static_cast<int>(ys.size()); i += step) {
		const double f = ys[static_cast<size_t>(i)] / peak;
		if (f < 0.03) {
			break;
		}
		if (f <= 0.6) {
			pts.emplace_back(i, std::log10(ys[static_cast<size_t>(i)]));
		}
	}
	if (pts.size() < 4) {
		return 0.0;
	}
	double mx = 0.0, my = 0.0;
	for (const auto &[x, y] : pts) {
		mx += x / static_cast<double>(pts.size());
		my += y / static_cast<double>(pts.size());
	}
	double sxy = 0.0, sxx = 0.0;
	for (const auto &[x, y] : pts) {
		sxy += (x - mx) * (y - my);
		sxx += (x - mx) * (x - mx);
	}
	return std::abs(sxy / sxx);
}

// where a row's own light, from its peak outward to the left, falls under `share` of its peak (px, linear between pixels)
double place_of(const std::vector<double> &ys, double share) {
	const int k = static_cast<int>(std::max_element(ys.begin(), ys.end()) - ys.begin());
	const double at = share * ys[static_cast<size_t>(k)];
	for (int i = k; i > 0; --i) {
		const double a = ys[static_cast<size_t>(i)], b = ys[static_cast<size_t>(i - 1)];
		if (a >= at && b < at) {
			return i - (a - at) / std::max(a - b, 1e-300);
		}
	}
	return 0.0;
}

// the flames bench, its burner wide open, a salt's drop in it (none: nullptr), the view zoomed 2 at its flame and at rest
std::unique_ptr<lab::Ui> bench(const char *salt) {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/benches/flames.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	for (int i = 0; i < 120; ++i) {
		ui->frame(1.0 / 60.0);
	}
	if (salt != nullptr) {
		REQUIRE_MESSAGE(ui->lab().command(std::string(R"({"do": "flame_test", "burner": "burner", "from": ")") + salt + "\"}", why), why);
	}
	for (int i = 0; i < 30; ++i) {
		ui->frame(1.0 / 60.0);
	}
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:burner", bx, by));
	ui->zoom(bx, by - 40.0f, 2.0f);
	for (int i = 0; i < 30 || (ui->view_moving() && i < 900); ++i) {
		ui->frame(1.0 / 60.0);
	}
	(void)ui->optics(); // (made at rest, at the view now)
	REQUIRE(ui->scene_view() == ui->view());
	return ui;
}

void lights_to(lab::Ui &ui, int clicks) {
	for (int c = 0; c < clicks; ++c) {
		float x = 0, y = 0;
		REQUIRE(reach::locate(ui, "lights", x, y));
		ui.pointer(x, y, false);
		ui.pointer(x, y, true);
		ui.pointer(x, y, false);
		for (int f = 0; f < 45; ++f) {
			ui.frame(1.0 / 60.0);
		}
	}
}

// a millimetre of the bench in pixels, half a metre from the eye (Ui::eye_deg_per_px)
double px_per_mm(const lab::Ui &ui) {
	return 1.0 / (ui.eye_deg_per_px() * PI / 180.0 * 50.0) / 10.0;
}

// the drawn flame's side fall (decades a mm): the truth 200 px wide about the burner, the rows 340 px over it, every 5th;
// the rows whose peak is a tenth of the brightest row's or more, the middle half of them; both sides of each; the median
double fall_of(lab::Ui &ui) {
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui.locate("item:burner", bx, by));
	const int w = 200, x0 = static_cast<int>(bx) - w / 2;
	std::vector<std::vector<double>> rows;
	std::vector<double> peaks;
	for (int y = static_cast<int>(by) - 340; y < static_cast<int>(by); y += 5) {
		std::vector<double> row(static_cast<size_t>(w));
		for (int i = 0; i < w; ++i) {
			double c[3];
			lab::optics_truth(ui.optics(), x0 + i, y, c);
			row[static_cast<size_t>(i)] = luminance(c);
		}
		rows.push_back(own_light(row));
		peaks.push_back(*std::max_element(rows.back().begin(), rows.back().end()));
	}
	const double brightest = *std::max_element(peaks.begin(), peaks.end());
	std::vector<size_t> lit;
	for (size_t r = 0; r < rows.size(); ++r) {
		if (peaks[r] >= 0.1 * brightest) {
			lit.push_back(r);
		}
	}
	REQUIRE(lit.size() >= 4);
	std::vector<double> slopes;
	for (size_t n = lit.size() / 4; n < lit.size() - lit.size() / 4; ++n) {
		for (const int step : { -1, 1 }) {
			if (const double s = side_fall(rows[lit[n]], step); s > 0.0) {
				slopes.push_back(s);
			}
		}
	}
	REQUIRE(slopes.size() >= 4);
	std::sort(slopes.begin(), slopes.end());
	const double scale = px_per_mm(ui), median = slopes[slopes.size() / 2] * scale;
	MESSAGE(scale << " px a mm; " << slopes.size() << " sides of " << lit.size() / 2 << " rows: " << slopes.front() * scale << " to " << slopes.back() * scale << ", median "
				  << median << " decades a mm");
	return median;
}

// what a row across the flame's left edge shows, frame by frame (the truth at the exposure the screen's meter has stepped
// to, through the display's rules and the gamut), and its own light's 3 % place; the worst of either's step a frame
struct Watch {
	int w = 96;
	double exposure = 0.0, worst_shown = 0.0, worst_place = 0.0, last_place = -1.0;
	std::vector<lab::CieLab> before;
	explicit Watch(const lab::Ui &ui) : exposure(lab::optics_exposure_target(ui.optics().lights_level)) {}
	void look(lab::Ui &ui) {
		float bx = 0.0f, by = 0.0f;
		REQUIRE(ui.locate("item:burner", bx, by));
		const int y = static_cast<int>(by) - 200, x0 = static_cast<int>(bx) - w;
		const double level = ui.optics().lights_level;
		exposure = lab::optics_exposure_step(exposure, lab::optics_exposure_target(level), 1.0 / 60.0);
		std::vector<lab::CieLab> now(static_cast<size_t>(w));
		std::vector<double> own(static_cast<size_t>(w));
		for (int i = 0; i < w; ++i) {
			double c[3];
			lab::optics_truth(ui.optics(), x0 + i, y, c);
			own[static_cast<size_t>(i)] = luminance(c);
			for (double &v : c) {
				v *= exposure;
			}
			lab::optics_display_light(c, level, exposure);
			lab::gamut_map(c);
			now[static_cast<size_t>(i)] = shown_of(c);
			if (!before.empty()) {
				worst_shown = std::max(worst_shown, lab::eye_difference(before[static_cast<size_t>(i)], now[static_cast<size_t>(i)]));
			}
		}
		before = now;
		const double place = place_of(own_light(own), 0.03);
		if (last_place >= 0.0) {
			worst_place = std::max(worst_place, std::abs(place - last_place));
		}
		last_place = place;
	}
};

// the room's lights dragged from 100 % to 1 %, two pixels a frame (as Stage 1275's paced test), each frame watched
void drag_lights(lab::Ui &ui, Watch &watch) {
	float lx = 0, ly = 0;
	REQUIRE(reach::locate(ui, "lights", lx, ly));
	ui.pointer(lx, ly, false);
	ui.pointer(lx, ly, true);
	for (int f = 0; f < 150; ++f) {
		if (f < 120) {
			ui.pointer(lx - 2.0f * static_cast<float>(f + 1), ly, true);
		} else if (f == 120) {
			ui.pointer(lx - 240.0f, ly, false);
		}
		ui.frame(1.0 / 60.0);
		watch.look(ui);
	}
	CHECK(ui.room_level() == doctest::Approx(0.01));
}

} // namespace

TEST_CASE("salt glow: a salt flame's light falls at its side 0.8 decades a millimetre as real salt flames photographed do, measured on the drawn truth as the photographs were (Stage 1293)") {
	for (const char *salt : { "sodium", "barium" }) {
		for (const bool dim : { false, true }) {
			INFO(salt << (dim ? " at 1 %" : " lit"));
			auto ui = bench(salt);
			if (dim) {
				lights_to(*ui, 4);
				REQUIRE(ui->room_level() == doctest::Approx(0.01));
				(void)ui->optics();
			}
			REQUIRE(px_per_mm(*ui) > 1.0); // (zoomed: the bench at 2x its first view)
			const double fall = fall_of(*ui);
			CHECK(fall >= 0.64);
			CHECK(fall <= 0.96);
		}
	}
}

TEST_CASE("salt glow: as a salt's load fades from the flame and as the room's lights are dragged, the flame's edge never steps: no pixel across it moves by more than SM1's step a frame, its place by no more than half a pixel (Stage 1293)") {
	auto ui = bench("sodium");
	Watch watch(*ui);
	// its load fading at 1 %, where its light is the most over the room's (four seconds of its three-second fade)
	lights_to(*ui, 4);
	watch = Watch(*ui);
	for (int f = 0; f < 240; ++f) {
		ui->frame(1.0 / 60.0);
		watch.look(*ui);
	}
	MESSAGE("fading: the most a pixel's shown colour moved in a frame " << watch.worst_shown << ", its 3 % place " << watch.worst_place << " px");
	CHECK(watch.worst_shown <= MOVED);
	CHECK(watch.worst_place <= 0.5);
	// the lights back up, and dragged down over a fresh drop
	lights_to(*ui, 1);
	std::string why;
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "flame_test", "burner": "burner", "from": "sodium"})", why), why);
	for (int i = 0; i < 30; ++i) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE(ui->room_level() == doctest::Approx(1.0));
	Watch dragged(*ui);
	drag_lights(*ui, dragged);
	MESSAGE("the lights dragged: the most a pixel's shown colour moved in a frame " << dragged.worst_shown << ", its 3 % place " << dragged.worst_place << " px");
	CHECK(dragged.worst_shown <= MOVED);
	CHECK(dragged.worst_place <= 0.5);
}

TEST_CASE("salt glow: at a person's pace a salt dipped in by the hand and the room's lights dragged to 1 %, frame by frame, the flame's edge never changes at once (Stage 1293)") {
	auto ui = bench(nullptr);
	// the sodium's vessel carried to the flame four pixels a frame and let go there: a loop dipped and held in it
	float sx = 0, sy = 0, fx = 0, fy = 0;
	REQUIRE(ui->locate("item:sodium", sx, sy));
	REQUIRE(ui->locate("flame:burner", fx, fy));
	ui->pointer(sx, sy, false);
	ui->frame(1.0 / 60.0);
	ui->pointer(sx, sy, true);
	ui->frame(1.0 / 60.0);
	const int steps = static_cast<int>(std::ceil(std::hypot(fx - sx, fy - sy) / 4.0));
	for (int s = 1; s <= steps; ++s) {
		const float t = static_cast<float>(s) / static_cast<float>(steps);
		ui->pointer(sx + (fx - sx) * t, sy + (fy - sy) * t, true);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(fx, fy, false);
	ui->frame(1.0 / 60.0);
	bool in = false;
	for (const lab::ItemView &v : ui->lab().view().items) {
		in = in || (v.id == "burner" && !v.flame_load.empty());
	}
	REQUIRE(in); // (the hand's dip made the flame test)
	// from the frame the salt is in: the edge watched as it settles, then as the lights are dragged
	Watch watch(*ui);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
		watch.look(*ui);
	}
	drag_lights(*ui, watch);
	MESSAGE("dipped by hand, the lights dragged: the most a pixel's shown colour moved in a frame " << watch.worst_shown << ", its 3 % place " << watch.worst_place << " px");
	CHECK(watch.worst_shown <= MOVED);
	CHECK(watch.worst_place <= 0.5);
}
