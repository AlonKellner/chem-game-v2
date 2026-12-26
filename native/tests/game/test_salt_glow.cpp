// Stage 1293: a salt flame's light as real salt flames are photographed (GAME_SPEC §12.5 "A salt's flame";
// docs/TDD_1293_SALT_GLOW.md). Skyr's sodium and lithium flames on Wikimedia Commons [@skyr2024sodium] [@skyr2024lithium]
// (CC BY 4.0) are measured by the same method as the drawn truth here (the cache's evidence/stage-1332/scripts/photo_fall.py
// and evidence/stage-1293/height/scripts/height.py). These limits were written before any number was read:
// - the side's fall (photo_fall.py: each row's linear luminance less its background, its 5th percentile, the log10's
//   least-squares slope where the light stands between 3 % and 60 % of the row's peak), the median over the flame's
//   middle rows and both its sides: the photographs' 0.8 decades a mm within a fifth (0.64 to 0.96; their tone curve
//   alone puts a fifth on their slope);
// - the plume's height (height.py, on ONE image as on a photograph: on the axis column, the salt's light, the red, at 10 %
//   of its axis peak, over the flame's top, its own glow, the blue, at 10 % of its axis peak; q1604): 9 to 33 mm, the
//   photographs' 13 to 25 with a third for their camera and their few flames (q1558);
// - SM1 (lab/smooth.hpp SmoothMeasure's `moved`, 4): as the salt's load fades, as it comes in from a dipped loop and as
//   the room's lights are dragged, no pixel of a row across the flame's edge moves by more than SM1's step in a frame,
//   and the edge's place (where the row's own light falls to 3 % of its peak) by no more than half a pixel.

#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/smooth.hpp"
#include "lab/ui.hpp"

#include "chem/optics.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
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
std::unique_ptr<lab::Ui> bench(const char *salt, bool zoomed = true) {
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
	if (!zoomed) { // (the bench's first view: its bottles and its burner in sight)
		return ui;
	}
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
	int w = 96, edge_up = 200; // (its row across the edge: this far over the burner's mouth, px)
	double exposure = 0.0, worst_shown = 0.0, worst_place = 0.0, last_place = -1.0, worst_body = 0.0;
	int frame = 0, shown_at_frame = -1, body_at_frame = -1, place_at_frame = -1; // (the frames, from the first watched, of each worst)
	std::vector<lab::CieLab> before;
	// (Stage 1293) and the flame's body: rows at these heights over the burner's mouth (px), 120 px across its axis, every
	// other pixel
	std::vector<int> ups;
	std::vector<std::vector<lab::CieLab>> body_before;
	explicit Watch(lab::Ui &ui) : exposure(lab::optics_exposure_target(ui.optics().lights_level)) {}
	lab::CieLab shown_at(lab::Ui &ui, int x, int y, double level, double *own = nullptr) const {
		double c[3];
		lab::optics_truth(ui.optics(), x, y, c);
		if (own != nullptr) {
			*own = luminance(c);
		}
		for (double &v : c) {
			v *= exposure;
		}
		lab::optics_display_light(c, level, exposure);
		lab::gamut_map(c);
		return shown_of(c);
	}
	void look(lab::Ui &ui) {
		float bx = 0.0f, by = 0.0f;
		REQUIRE(ui.locate("item:burner", bx, by));
		const int y = static_cast<int>(by) - edge_up, x0 = static_cast<int>(bx) - w;
		const double level = ui.optics().lights_level;
		exposure = lab::optics_exposure_step(exposure, lab::optics_exposure_target(level), 1.0 / 60.0);
		++frame;
		const double was_shown = worst_shown, was_body = worst_body, was_place = worst_place;
		body_before.resize(ups.size());
		for (size_t r = 0; r < ups.size(); ++r) {
			std::vector<lab::CieLab> row;
			for (int x = static_cast<int>(bx) - 60; x < static_cast<int>(bx) + 60; x += 2) {
				row.push_back(shown_at(ui, x, static_cast<int>(by) - ups[r], level));
				if (!body_before[r].empty()) {
					worst_body = std::max(worst_body, lab::eye_difference(body_before[r][row.size() - 1], row.back()));
				}
			}
			body_before[r] = row;
		}
		std::vector<lab::CieLab> now(static_cast<size_t>(w));
		std::vector<double> own(static_cast<size_t>(w));
		for (int i = 0; i < w; ++i) {
			now[static_cast<size_t>(i)] = shown_at(ui, x0 + i, y, level, &own[static_cast<size_t>(i)]);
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
		shown_at_frame = worst_shown > was_shown ? frame : shown_at_frame;
		body_at_frame = worst_body > was_body ? frame : body_at_frame;
		place_at_frame = worst_place > was_place ? frame : place_at_frame;
	}
};

// the room's lights dragged from 100 % to 1 %, four pixels a frame (a person's quick drag of the slider), each frame
// watched
void drag_lights(lab::Ui &ui, Watch &watch) {
	float lx = 0, ly = 0;
	REQUIRE(reach::locate(ui, "lights", lx, ly));
	ui.pointer(lx, ly, false);
	ui.pointer(lx, ly, true);
	for (int f = 0; f < 75; ++f) {
		if (f < 60) {
			ui.pointer(lx - 4.0f * static_cast<float>(f + 1), ly, true);
		} else if (f == 60) {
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

namespace {

// (Stage 1293) the dip comes in as the loop heats (data/flame.json model "loop_heat_s"): watched from the frame the hand
// is free and the vessel back at its home (what moves is then the flame's alone), the flame's edge and five rows of its
// body, through the light's rise (two seconds: its most at 1.6 s), then, lit, the lights dragged
void dipped(bool dim) {
	{
		INFO((dim ? "dipped at 1 %" : "dipped lit"));
		auto ui = bench(nullptr, false); // (the bench's first view: the bottle and the burner both in sight)
		if (dim) {
			lights_to(*ui, 4);
			REQUIRE(ui->room_level() == doctest::Approx(0.01));
		}
		// the sodium's vessel carried to the flame four pixels a frame and let go there: a loop dipped and held in it
		float sx = 0, sy = 0, fx = 0, fy = 0, bx = 0, by = 0;
		REQUIRE(ui->locate("item:sodium", sx, sy));
		REQUIRE(ui->locate("item:burner", fx, fy));
		REQUIRE(ui->locate("item:burner", bx, by));
		// (the hand comes to it from up and to the left, as Pupil::person's, and rests on it before it takes it)
		for (int i = 1; i <= 20; ++i) {
			const float t = static_cast<float>(i) / 20.0f;
			ui->pointer(sx - 200.0f * (1.0f - t), sy - 100.0f * (1.0f - t), false);
			ui->frame(1.0 / 60.0);
		}
		for (int i = 0; i < 10; ++i) {
			ui->pointer(sx, sy, i > 4);
			ui->frame(1.0 / 60.0);
		}
		const int steps = static_cast<int>(std::ceil(std::hypot(fx - sx, fy - sy) / 4.0));
		for (int s = 1; s <= steps; ++s) {
			const float t = static_cast<float>(s) / static_cast<float>(steps);
			ui->pointer(sx + (fx - sx) * t, sy + (fy - sy) * t, true);
			ui->frame(1.0 / 60.0);
		}
		for (int i = 0; i < 30; ++i) { // (held still over it: what moves after is the flame's)
			ui->frame(1.0 / 60.0);
		}
		Watch watch(*ui);
		watch.edge_up = 40;
		for (int up = 24; up < 260 && by - static_cast<float>(up) > 0.0f; up += 48) {
			watch.ups.push_back(up);
		}
		REQUIRE(watch.ups.size() >= 3);
		ui->pointer(fx, fy, false);
		int back = 0; // (the frames the vessel takes back home: the hand free)
		for (; back < 600 && ui->hand_busy(); ++back) {
			ui->frame(1.0 / 60.0);
		}
		REQUIRE_FALSE(ui->hand_busy());
		float hx = 0, hy = 0;
		REQUIRE(ui->locate("item:sodium", hx, hy));
		MESSAGE("bottle " << sx << "," << sy << " (home now " << hx << "," << hy << "); burner " << bx << "," << by << "; the hand free " << back << " frames after it let go; view " << px_per_mm(*ui) << " px a mm");
		watch.look(*ui);
		bool in = false;
		for (const lab::ItemView &v : ui->lab().view().items) {
			in = in || (v.id == "burner" && (!v.flame_load.empty() || !v.flame_bead.empty()));
		}
		REQUIRE(in); // (the hand's dip made the flame test)
		for (int f = 0; f < 120; ++f) {
			ui->frame(1.0 / 60.0);
			watch.look(*ui);
		}
		const std::string when = dim ? "at 1 %" : "lit";
		MESSAGE(when << ", " << watch.ups.size() << " rows of its body from " << watch.ups.front() << " px over the mouth: as the dip comes in, the most a pixel's shown colour moved in a frame "
					<< watch.worst_shown << " at its edge (frame " << watch.shown_at_frame << "), " << watch.worst_body << " in its body (frame " << watch.body_at_frame << "); its 3 % place "
					<< watch.worst_place << " px (frame " << watch.place_at_frame << ")");
		CHECK(watch.worst_shown <= MOVED);
		CHECK(watch.worst_body <= MOVED);
		CHECK(watch.worst_place <= 0.5);
		if (!dim) {
			watch.ups.clear();
			drag_lights(*ui, watch);
			MESSAGE("the lights dragged: the most a pixel's shown colour moved in a frame " << watch.worst_shown << ", its 3 % place " << watch.worst_place << " px");
			CHECK(watch.worst_shown <= MOVED);
			CHECK(watch.worst_place <= 0.5);
		}
	}
}

} // namespace

TEST_CASE("salt glow: at a person's pace a salt dipped in by the hand and the room's lights dragged to 1 %, frame by frame, the flame's edge never changes at once (Stage 1293)") {
	dipped(false);
}

TEST_CASE("salt glow: at a person's pace a salt dipped in by the hand at 1 % (where it is some hundred times the room's white), frame by frame, the flame's edge never changes at once (Stage 1293)") {
	dipped(true);
}

TEST_CASE("salt glow: a salt's light comes in from the frame it is dipped, lit and at 1 %, no pixel of the flame's edge or body moving by more than SM1's step a frame (Stage 1293)") {
	// (the hand's dip is watched from the frame its vessel is home: these the frames before it, no vessel in sight, the
	// dip a command)
	for (const bool dim : { false, true }) {
		INFO((dim ? "at 1 %" : "lit"));
		auto ui = bench(nullptr, false);
		if (dim) {
			lights_to(*ui, 4);
		}
		Watch watch(*ui);
		watch.edge_up = 40;
		for (int up = 24; up < 260; up += 48) {
			watch.ups.push_back(up);
		}
		watch.look(*ui);
		std::string why;
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "flame_test", "burner": "burner", "from": "sodium"})", why), why);
		for (int f = 0; f < 120; ++f) {
			ui->frame(1.0 / 60.0);
			watch.look(*ui);
		}
		MESSAGE((dim ? "at 1 %" : "lit") << ": from the dip, the most a pixel's shown colour moved in a frame " << watch.worst_shown << " at its edge (frame " << watch.shown_at_frame << "), "
										<< watch.worst_body << " in its body (frame " << watch.body_at_frame << "); its 3 % place " << watch.worst_place << " px (frame " << watch.place_at_frame << ")");
		CHECK(watch.worst_shown <= MOVED);
		CHECK(watch.worst_body <= MOVED);
		CHECK(watch.worst_place <= 0.5);
	}
}

namespace {

// (height.py's method, the photographs' and the game's alike) a row's axis channels: the x of its most luminance smoothed
// over 15 px, its linear R, G, B averaged over +-3 px there, each less the row's own background (its 5th percentile)
std::array<double, 3> axis_of(const std::vector<std::array<double, 3>> &rgb) {
	const int w = static_cast<int>(rgb.size());
	std::vector<double> lum(rgb.size()), sm(rgb.size());
	for (int x = 0; x < w; ++x) {
		lum[static_cast<size_t>(x)] = luminance(rgb[static_cast<size_t>(x)].data());
	}
	int ax = 0;
	for (int x = 0; x < w; ++x) {
		for (int k = std::max(0, x - 7); k < std::min(w, x + 8); ++k) {
			sm[static_cast<size_t>(x)] += lum[static_cast<size_t>(k)];
		}
		ax = sm[static_cast<size_t>(x)] > sm[static_cast<size_t>(ax)] ? x : ax;
	}
	std::array<double, 3> out{};
	for (size_t c = 0; c < 3; ++c) {
		std::vector<double> col;
		for (const auto &p : rgb) {
			col.push_back(p[c]);
		}
		std::sort(col.begin(), col.end());
		const double bg = col[col.size() / 20];
		double s = 0.0;
		int n = 0;
		for (int x = std::max(0, ax - 3); x < std::min(w, ax + 4); ++x, ++n) {
			s += rgb[static_cast<size_t>(x)][c];
		}
		out[c] = s / n - bg;
	}
	return out;
}

// walking up (the rows falling) from a profile's peak, the row where it first falls under 10 % of the peak (linear)
double top_of(const std::vector<int> &ys, const std::vector<double> &v) {
	const size_t k = static_cast<size_t>(std::max_element(v.begin(), v.end()) - v.begin());
	const double at = 0.1 * v[k];
	for (size_t i = k; i > 0; --i) {
		if (v[i - 1] < at && v[i] >= at) {
			return ys[i] - (v[i] - at) / (v[i] - v[i - 1]) * (ys[i] - ys[i - 1]);
		}
	}
	return ys.front();
}


// the axis column of the drawn truth (height.py's), every other row from the burner's mouth up 1000 px: its rows, its red
// and its blue (CHEM_PLUME_DUMP: the rows written, linear, as height.py reads the game's)
struct Axis {
	std::vector<int> ys;
	std::vector<double> red, blue;
};
Axis axis_column(lab::Ui &ui, const char *dump_as) {
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui.locate("item:burner", bx, by));
	Axis a;
	const char *dir = std::getenv("CHEM_PLUME_DUMP");
	std::FILE *dump = dir != nullptr ? std::fopen((std::string(dir) + "/" + dump_as + ".txt").c_str(), "w") : nullptr;
	for (int y = static_cast<int>(by); y >= std::max(0, static_cast<int>(by) - 1000); y -= 2) {
		std::vector<std::array<double, 3>> row;
		for (int x = static_cast<int>(bx) - 60; x < static_cast<int>(bx) + 60; ++x) {
			std::array<double, 3> c{};
			lab::optics_truth(ui.optics(), x, y, c.data());
			row.push_back(c);
		}
		if (dump != nullptr) {
			std::fprintf(dump, "%d", y);
			for (const auto &c : row) {
				std::fprintf(dump, " %.6g %.6g %.6g", c[0], c[1], c[2]);
			}
			std::fprintf(dump, "\n");
		}
		const std::array<double, 3> v = axis_of(row);
		a.ys.insert(a.ys.begin(), y);
		a.red.insert(a.red.begin(), v[0]);
		a.blue.insert(a.blue.begin(), v[2]);
	}
	if (dump != nullptr) {
		std::fclose(dump);
	}
	return a;
}

} // namespace

TEST_CASE("salt glow: a salt's light rises 9 to 33 mm over its flame's top, measured on its axis in one image as on the photographs of real salt flames (Stage 1293)") {
	// (q1604) one image, as a photograph has no plain-flame twin: the sodium flame's own glow (the blue) at 10 % of its axis
	// peak is the flame's top, its salt's light (the red) at 10 % of its own axis peak the salt's; the burner wide open
	auto salted = bench("sodium");
	const Axis axis = axis_column(*salted, "sodium");
	const double scale = px_per_mm(*salted);
	const double flame_top = top_of(axis.ys, axis.blue), salt_top = top_of(axis.ys, axis.red), height = (flame_top - salt_top) / scale;
	float bx = 0.0f, by = 0.0f;
	REQUIRE(salted->locate("item:burner", bx, by));
	MESSAGE(scale << " px a mm: the flame's top " << (by - flame_top) / scale << " mm over the mouth, the sodium's light's " << (by - salt_top) / scale << ": " << height
				  << " mm over the flame's top");
	CHECK(height >= 9.0);
	CHECK(height <= 33.0);
}
