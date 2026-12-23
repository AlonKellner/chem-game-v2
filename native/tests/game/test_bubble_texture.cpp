// Bubbles as a texture (GAME_SPEC §11, Stage 233): the weight a source's bubbles put on its mean extinction, a closed
// form of the phase and of what the state gives (lab::optics_bubble_weight, the pass's own source).
#include "chem/optics.hpp"
#include "lab/colour.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include <doctest/doctest.h>
#include <algorithm>
#include <string>
#include <cmath>
#include <vector>

namespace {

struct Source {
	double n, chord, r0, u, end, shrink;
};

// the weight's mean over many lanes and the whole period at one height (a low-discrepancy walk over x and t)
double mean_weight(const Source &s, double z, double sigma, int samples) {
	double sum = 0.0;
	for (int i = 0; i < samples; ++i) {
		const double a = std::fmod(0.5 + i * 0.6180339887498949, 1.0), b = std::fmod(0.5 + i * 0.7548776662466927, 1.0);
		sum += lab::optics_bubble_weight(-10.0 + 20.0 * a, z, 64.0 * b, s.n, s.chord, s.r0, s.u, s.end, s.shrink, sigma, 0);
	}
	return sum / samples;
}

// a slot's bubbles: n u times a lane's width (0.5 cm) times the chord times a slot (1/128 s)
double per_slot(const Source &s) {
	return s.n * s.u * 0.5 * s.chord / 128.0;
}

// The most the haze of a grid of points moves at each of a sweep's steps (what the eye sees: 1 - exp(-tau), tau the
// extinction, Q n pi r^2 at the height times the weight, times the chord): no step's more than `ratio` times the steps'
// median (no snap)
void smooth_sweep(const char *what, int steps, auto source_at, double ratio, double most_seen = 0.0) {
	std::vector<double> before, moves;
	for (int k = 0; k <= steps; ++k) {
		const Source s = source_at(k);
		std::vector<double> now;
		for (int i = 0; i < 60; ++i) {
			for (int j = 0; j < 40; ++j) {
				const double x = -2.0 + i * 0.07, z = 0.2 + j * 0.05;
				const double rz = z < s.end ? s.r0 * std::pow(1.0 - z / s.end, 0.5 * s.shrink) : 0.0;
				const double tau = 2.0 * s.n * 3.14159265358979 * rz * rz * s.chord * lab::optics_bubble_weight(x, z, 17.3, s.n, s.chord, s.r0, s.u, s.end, s.shrink, 0.17, 0);
				now.push_back(1.0 - std::exp(-tau));
			}
		}
		if (!before.empty()) {
			double most = 0.0;
			for (size_t p = 0; p < now.size(); ++p) {
				most = std::max(most, std::fabs(now[p] - before[p]));
			}
			moves.push_back(most);
		}
		before = now;
	}
	std::vector<double> sorted = moves;
	std::sort(sorted.begin(), sorted.end());
	const double median = sorted[sorted.size() / 2], largest = sorted.back();
	MESSAGE(std::string(what) << ": a step moves a point's haze by at most " << largest << " (median " << median << ")");
	CHECK_MESSAGE(largest <= std::max(ratio * std::max(median, 1e-3), most_seen), std::string(what) << ": a step " << largest / std::max(median, 1e-3) << " times the median");
}

} // namespace

TEST_CASE("bubbles as a texture: the weight's mean is one, sparse or dense, steam shrinking as it rises or a gas's alike, so the extinction keeps the state's mean (Stage 233)") {
	const double sigma = 0.17; // a pixel at the bench's scale, cm
	const Source sources[] = {
		{ 0.05, 6.0, 0.12, 22.0, 8.0, 0.0 }, // a few: some 0.03 a slot
		{ 1.0, 6.0, 0.12, 22.0, 8.0, 0.0 }, // about one in two slots
		{ 6.0, 6.0, 0.12, 22.0, 8.0, 0.0 }, // three a slot
		{ 20.0, 6.0, 0.12, 22.0, 8.0, 0.0 }, // past the six a slot holds: the rest spread
		{ 1.0, 2.0, 0.02, 4.0, 8.0, 0.0 }, // small and slow, under a pixel
	};
	for (const Source &s : sources) {
		const double m = mean_weight(s, 1.0, sigma, 4000000);
		MESSAGE("a slot's share " << per_slot(s) << ": mean " << m);
		CHECK(std::fabs(m - 1.0) < 0.02);
	}
	// steam's: its radius falls as (1 - z / end)^(shrink / 2); the mean at a height is one there too
	const Source steam{ 2.0, 6.0, 0.12, 22.0, 5.0, 1.5 };
	for (const double z : { 0.5, 2.5, 4.0 }) {
		const double m = mean_weight(steam, z, sigma, 400000);
		MESSAGE("steam at " << z << " cm of 5: mean " << m);
		CHECK(std::fabs(m - 1.0) < 0.02);
	}
	// nothing where there are none: under the source, past the end, no number
	CHECK(lab::optics_bubble_weight(0.3, -0.1, 3.0, 1.0, 6.0, 0.12, 22.0, 8.0, 0.0, sigma, 0) == 1.0);
	CHECK(lab::optics_bubble_weight(0.3, 8.5, 3.0, 1.0, 6.0, 0.12, 22.0, 8.0, 0.0, sigma, 0) == 1.0);
	CHECK(lab::optics_bubble_weight(0.3, 1.0, 3.0, 0.0, 6.0, 0.12, 22.0, 8.0, 0.0, sigma, 0) == 1.0);
}

TEST_CASE("bubbles as a texture: in a round vessel the bubbles fill its volume, more seen through its middle than at its sides, the weight's mean still one (Stage 233)") {
	// a cylinder 3 cm across its section: a pixel at x sees the chord 2 sqrt(R^2 - x^2); each bubble is there by the
	// chord at its own place
	const double section = 3.0, sigma = 0.17;
	const Source s{ 0.4, 0.0, 0.12, 22.0, 8.0, 0.0 };
	int on_middle = 0, on_side = 0;
	for (const double x : { 0.0, 1.5, 2.4 }) {
		const double chord = 2.0 * std::sqrt(section * section - x * x);
		double sum = 0.0;
		int on = 0;
		// (over eight lattices: at one place a period passes some 1,600 bubbles, a mean known to 2.5 % alone)
		const int samples = 800000;
		for (int i = 0; i < samples; ++i) {
			const double a = std::fmod(0.5 + i * 0.6180339887498949, 1.0), b = std::fmod(0.5 + i * 0.7548776662466927, 1.0);
			const double w = lab::optics_bubble_weight(x - 0.05 + 0.1 * a, 1.0, 64.0 * b, s.n, chord, s.r0, s.u, s.end, s.shrink, sigma, i % 8, section);
			sum += w;
			on += w > 2.0 ? 1 : 0;
		}
		MESSAGE("x " << x << " cm of a 3 cm section (chord " << chord << " cm): mean " << sum / samples << ", on a bubble " << on << " of " << samples);
		CHECK(std::fabs(sum / samples - 1.0) < 0.03);
		if (x == 0.0) {
			on_middle = on;
		} else if (x == 2.4) {
			on_side = on;
		}
	}
	// the chord at 2.4 cm is 0.6 of the middle's: fewer bubbles there, by about as much
	CHECK(on_side < 0.8 * on_middle);
	CHECK(on_side > 0.4 * on_middle);
}

TEST_CASE("bubbles as a texture: bubbles are there, at their size (a sparse source's weight is far from its mean on a bubble and nothing between), and the period closes (Stage 233)") {
	const Source s{ 0.3, 6.0, 0.12, 22.0, 8.0, 0.0 };
	int on = 0, off = 0;
	double most = 0.0;
	for (int i = 0; i < 4000; ++i) {
		const double x = -5.0 + i * 0.0025;
		const double w = lab::optics_bubble_weight(x, 2.0, 11.0, s.n, s.chord, s.r0, s.u, s.end, s.shrink, 0.02, 0);
		most = std::max(most, w);
		if (w > 2.0) {
			++on;
		} else if (w < 0.05) {
			++off;
		}
		// the period: the same picture a period on
		CHECK(lab::optics_bubble_weight(x, 2.0, 11.0 + 64.0, s.n, s.chord, s.r0, s.u, s.end, s.shrink, 0.02, 0) == doctest::Approx(w));
	}
	MESSAGE("along a row: " << on << " samples on a bubble, " << off << " clear, the most " << most);
	CHECK(on > 0);
	CHECK(off > on);
}

namespace {

lab::CieLab lab_of(const double rgb[3]) {
	return lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
		0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
}

// a 250 mL beaker of 100 mL of water drawn 90 pixels wide (0.0704 cm a pixel), its floor at y 212.5, boiling: its
// bubbles 2.4 mm across rising at 22 cm/s, 2 a cubic cm at the floor, gone 2 cm up (Stage 45's test's scene). `held`:
// a vessel held in front of it (a nearer layer, bending the light); `range` 1: the long-wave, a thermal camera's.
lab::OpticsScene boiling_scene(lab::ItemView &v, const lab::ItemView *held = nullptr, bool refraction = false, int range = 0, double salt_mol = 0.0) {
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	room.refraction = refraction;
	room.range = range;
	v.id = "beaker";
	v.kind = "vessel";
	v.volume_ml = 250.0;
	v.celsius = 99.0;
	v.liquid_ml = v.condensed_ml = 100.0;
	lab::SubstanceView water;
	water.species = "water";
	water.phase = 'l';
	water.mol = 5.5;
	water.g = 100.0;
	v.contents = { water };
	if (salt_mol > 0.0) {
		// (Stage 622) copper sulfate in it: blue, deepening as more is asked
		lab::SubstanceView salt;
		salt.species = "copper_sulfate_aq";
		salt.phase = 'a';
		salt.mol = salt_mol;
		salt.g = salt_mol * 159.6;
		v.contents.push_back(salt);
	}
	v.boiling = true;
	v.bubble_number = 2.0;
	v.bubble_radius_cm = 0.12;
	v.bubble_rise_cm_s = 22.0;
	v.bubble_extinction = 2.0 * v.bubble_number * 3.14159265358979 * 0.12 * 0.12;
	v.bubbles_end_cm = 2.0;
	v.bubble_exponent = 1.0;
	lab::OpticsScene scene;
	std::vector<lab::OpticsBody> bodies = { lab::OpticsBody{ &v, 100, 100, 90, 112.5f } };
	if (held != nullptr) {
		lab::OpticsBody hand{ held, 122, 150, 46, 70 };
		hand.layer = 1;
		bodies.push_back(hand);
	}
	lab::optics_compose(scene, room, bodies);
	return scene;
}

// a 50 mL vessel of 30 mL of copper sulfate solution at 0.5 M: blue, and a lens
lab::ItemView blue_vessel() {
	lab::ItemView v;
	v.id = "held";
	v.kind = "vessel";
	v.volume_ml = 50.0;
	v.celsius = 20.0;
	v.liquid_ml = v.condensed_ml = 30.0;
	lab::SubstanceView water, salt, glass;
	water.species = "water";
	water.phase = 'l';
	water.mol = 30.0 / 18.0;
	water.g = 30.0;
	salt.species = "copper_sulfate_aq";
	salt.phase = 'a';
	salt.mol = 0.015;
	salt.g = 0.015 * 159.6;
	glass.species = "glass";
	glass.phase = 's';
	glass.mol = 0.83;
	glass.g = 50.0;
	glass.wall = true;
	v.contents = { water, salt, glass };
	v.wall_mm = 0.8;
	return v;
}

// frames over a rectangle with the phase moving a frame at a time; then each sampled pixel as shown (frames.colour)
// against the truth at that phase: the most apart (eye), and the truth's L* spread with and without the bubbles
struct Against {
	double most = 0.0, most_mean = 0.0, spread = 0.0, mean_spread = 0.0, points = 0.0;
	int restarted = 0;
};
Against frames_against_truth(lab::OpticsScene scene, int x0, int y0, int w, int h, int frames_n, int step) {
	lab::OpticsFrames frames(x0, y0, w, h);
	Against r;
	for (int k = 0; k < frames_n; ++k) {
		scene.phase = static_cast<float>(5.0 + k / 60.0);
		scene.phase_moved = k > 0;
		frames.frame(scene);
		if (k >= frames_n / 2) {
			for (int y = y0; y < y0 + h; ++y) {
				for (int x = x0; x < x0 + w; ++x) {
					r.restarted += frames.restarted(x, y) ? 1 : 0;
				}
			}
		}
	}
	r.points = frames.points();
	lab::OpticsScene mean = scene;
	mean.phase = -1.0f;
	double lo = 1e9, hi = -1e9, mean_lo = 1e9, mean_hi = -1e9;
	for (int y = y0 + 1; y < y0 + h - 1; y += step) {
		for (int x = x0 + 1; x < x0 + w - 1; x += step) {
			double rgb[3], truth[3], flat[3], flat_shown[3];
			frames.colour(scene, x, y, rgb);
			frames.colour(mean, x, y, flat_shown);
			lab::optics_truth(scene, x, y, truth);
			lab::optics_truth(mean, x, y, flat);
			const lab::CieLab a = lab_of(rgb), b = lab_of(truth), c = lab_of(flat);
			r.most = std::max(r.most, lab::eye_difference(a, b));
			r.most_mean = std::max(r.most_mean, lab::eye_difference(lab_of(flat_shown), c)); // (how settled the frames are)
			lo = std::min(lo, b.l);
			hi = std::max(hi, b.l);
			mean_lo = std::min(mean_lo, c.l);
			mean_hi = std::max(mean_hi, c.l);
		}
	}
	r.spread = hi - lo;
	r.mean_spread = mean_hi - mean_lo;
	return r;
}

} // namespace

// (the held vessel's liquid lies over the beaker's at x 126 to 164, y 186 to 212: the rectangle the next cases read)
TEST_CASE("bubbles as a texture: a boiling beaker bending its own light, and one seen through a coloured vessel held in front, show the truth at the phase from their two colours (Stage 233)") {
	lab::ItemView v;
	const lab::ItemView blue = blue_vessel();
	// its own liquid a lens: every ray of a pixel reads its bubbles where the pixel looks in, one place
	const Against bent = frames_against_truth(boiling_scene(v, nullptr, true), 128, 188, 34, 22, 48, 2);
	MESSAGE("bending its own light: at most " << bent.most << " from the truth at its phase (the mean scene's frames from its truth: " << bent.most_mean << "); L* spread " << bent.spread << " (the mean scene's " << bent.mean_spread << ")");
	CHECK(bent.most < 2.0);
	CHECK(bent.restarted == 0);
	CHECK(bent.spread > bent.mean_spread + 3.0);
	// a blue liquid in front, absorbing in its own colour (no bending): the bubbles behind darkened and tinted, exactly
	const Against blue_flat = frames_against_truth(boiling_scene(v, &blue, false), 128, 188, 34, 22, 48, 2);
	MESSAGE("through the blue vessel, no bending: at most " << blue_flat.most << " from the truth (the mean scene's frames from theirs: " << blue_flat.most_mean << "); L* spread " << blue_flat.spread << " (the mean scene's " << blue_flat.mean_spread << ")");
	CHECK(blue_flat.most < 2.0);
	CHECK(blue_flat.restarted == 0);
	CHECK(blue_flat.spread > blue_flat.mean_spread + 1.0);
}

TEST_CASE("bubbles as a texture: seen through another vessel that bends the light (a lens in front), the two colours are within what an eye sees of the truth (Stage 233)") {
	lab::ItemView v;
	const lab::ItemView blue = blue_vessel();
	const lab::OpticsScene scene = boiling_scene(v, &blue, true);
	REQUIRE(lab::check_O1(scene) == "");
	const Against r = frames_against_truth(scene, 128, 188, 34, 22, 48, 2);
	// (measured 4.2 at worst, the pass at a frozen phase without its two colours 1.4: a pixel's two colours are its fixed
	// estimate's, read where its beams meet the beaker; its corrections, and the truth, read where its rays do over the
	// lens's footprint. docs/TDD_233_BUBBLE_TEXTURE.md, Open)
	MESSAGE("through the blue vessel, bending: at most " << r.most << " from the truth at its phase (the mean scene's frames from its truth: " << r.most_mean << "); L* spread " << r.spread << " (the mean scene's " << r.mean_spread << ")");
	CHECK(r.most < lab::EYE_VISIBLE);
	CHECK(r.restarted == 0);
	CHECK(r.spread > r.mean_spread + 1.0);
}

TEST_CASE("bubbles as a texture: a corner's rays are the same shared or a pixel's own, in a boiling beaker that bends its light, its bubbles read where each ray meets them (Stage 1081, O12)") {
	// (Stage 1081: the corners' pass read a vessel's bubbles where its rays met them, a pixel's own corners at the pixel:
	// a few ulps apart where bubbles stand, and sharing promises them bit for bit; lab_tests.kept.1 met it on 779's bench)
	lab::ItemView v;
	const lab::OpticsScene base = boiling_scene(v, nullptr, true);
	lab::OpticsFrames shared(128, 188, 34, 22), own(128, 188, 34, 22);
	own.share(false);
	int64_t differing = 0, samples = 0;
	for (int k = 0; k < 6; ++k) {
		lab::OpticsScene scene = base;
		scene.phase = static_cast<float>(5.0 + k / 60.0);
		scene.phase_moved = k > 0;
		shared.frame(scene);
		own.frame(scene);
		for (int y = 188; y < 188 + 22; ++y) {
			for (int x = 128; x < 128 + 34; ++x) {
				double h1[4], p1[4], a1[4], h2[4], p2[4], a2[4];
				shared.state(x, y, h1, p1, a1);
				own.state(x, y, h2, p2, a2);
				differing += p1[0] != p2[0] || p1[1] != p2[1] || p1[2] != p2[2] ? 1 : 0;
				++samples;
			}
		}
	}
	CHECK_MESSAGE(differing == 0, differing << " of " << samples << " samples' estimates not the same bits");
}

TEST_CASE("kept corners: a corner held through a change of what lies in a vessel is the corner traced again, its rays a row from the change as a pixel's are: a level rising by small steps, shared and own the same bits (Stage 1081, O12)") {
	// (Stage 1081: a corner's record held where the rows changed ended within 0.05 of the rows its ray passed, a pixel's
	// within 1 and a quarter of its rows' span; at a level's edge a corner's ray is bent by what moved a row away, and the
	// shared corners of lab_tests.kept.1 on Stage 779's bench were 4 px off the corners traced afresh)
	lab::ItemView v;
	lab::OpticsScene first = boiling_scene(v, nullptr, true);
	v.boiling = false;
	v.bubble_number = 0.0;
	v.bubble_extinction = 0.0;
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	room.refraction = true;
	lab::OpticsScene scene;
	constexpr int X0 = 104, Y0 = 140, W = 82, H = 70;
	lab::OpticsFrames shared(X0, Y0, W, H), own(X0, Y0, W, H);
	own.share(false);
	int64_t differing = 0, samples = 0;
	for (int k = 0; k < 40; ++k) {
		v.liquid_ml = v.condensed_ml = 100.0 + 0.37 * k; // (about a sixth of a row a frame)
		v.contents[0].g = v.liquid_ml;
		v.contents[0].mol = v.liquid_ml / 18.0;
		const std::vector<lab::OpticsBody> bodies = { lab::OpticsBody{ &v, 100, 100, 90, 112.5f } };
		lab::optics_compose(scene, room, bodies);
		shared.frame(scene);
		own.frame(scene);
		for (int y = Y0; y < Y0 + H; ++y) {
			for (int x = X0; x < X0 + W; ++x) {
				double h1[4], p1[4], a1[4], h2[4], p2[4], a2[4];
				shared.state(x, y, h1, p1, a1);
				own.state(x, y, h2, p2, a2);
				differing += p1[0] != p2[0] || p1[1] != p2[1] || p1[2] != p2[2] ? 1 : 0;
				++samples;
			}
		}
	}
	(void)first;
	CHECK_MESSAGE(differing == 0, differing << " of " << samples << " samples' estimates not the same bits");
}

TEST_CASE("bubbles as a texture: a thermal camera's view of a boiling beaker shows the long-wave signal at the phase from its two colours, the palette after it (Stage 233)") {
	lab::ItemView v;
	const lab::OpticsScene scene = boiling_scene(v, nullptr, false, 1);
	REQUIRE(lab::check_O1(scene) == "");
	lab::OpticsFrames frames(104, 176, 82, 38);
	lab::OpticsScene at = scene;
	for (int k = 0; k < 40; ++k) {
		at.phase = static_cast<float>(5.0 + k / 60.0);
		at.phase_moved = k > 0;
		frames.frame(at);
	}
	double most = 0.0;
	for (int y = 178; y < 212; y += 3) {
		for (int x = 106; x < 184; x += 3) {
			double rgb[3], truth[3];
			frames.colour(at, x, y, rgb);
			lab::optics_truth(at, x, y, truth);
			const double signal = (rgb[0] + rgb[1] + rgb[2]) / 3.0, true_signal = (truth[0] + truth[1] + truth[2]) / 3.0;
			most = std::max(most, std::fabs(signal - true_signal) / std::max(true_signal, 1e-9));
		}
	}
	MESSAGE("the long-wave signal shown against the truth's at the phase: at most " << most * 100.0 << " % apart");
	CHECK(most < 0.01); // (measured 0.47 %: the frames' own settling, some 0.3 K)
}

TEST_CASE("bubbles as a texture: a boiling beaker's pixels settle in the mean scene while the phase moves, keep their histories, and show the truth at the phase from their two colours; an instrument reads the mean (Stage 233)") {
	lab::ItemView v;
	lab::OpticsScene scene = boiling_scene(v);
	REQUIRE(lab::check_O1(scene) == "");
	const int x0 = 104, y0 = 176, w = 82, h = 38; // the beaker's liquid, from 0.25 cm under 2.6 cm up to its floor
	lab::OpticsFrames frames(x0, y0, w, h);
	// the phase moving a frame at a time (60 a second), as the screen's
	int restarted = 0;
	for (int k = 0; k < 80; ++k) {
		scene.phase = static_cast<float>(3.0 + k / 60.0);
		scene.phase_moved = k > 0;
		frames.frame(scene);
		if (k >= 16) {
			for (int y = y0; y < y0 + h; ++y) {
				for (int x = x0; x < x0 + w; ++x) {
					restarted += frames.restarted(x, y) ? 1 : 0;
				}
			}
		}
	}
	MESSAGE("histories started again after the first 16 frames: " << restarted << "; the phase moving, the last frame's points: " << frames.points());
	CHECK(restarted == 0);
	CHECK(frames.points() == 0.0); // (settled as in a still scene: the bubbles cost a pixel nothing but its showing)
	// what it shows is the truth at its phase; and the bubbles are seen: the row is not the mean scene's
	double most = 0.0, spread = 0.0, mean_spread = 0.0;
	lab::OpticsScene mean = scene;
	mean.phase = -1.0f;
	double lo = 1e9, hi = -1e9, mean_lo = 1e9, mean_hi = -1e9;
	for (int x = x0 + 4; x < x0 + w - 4; x += 2) {
		for (const int y : { 205, 195 }) {
			double rgb[3], truth[3], flat[3];
			frames.colour(scene, x, y, rgb);
			lab::optics_truth(scene, x, y, truth);
			lab::optics_truth(mean, x, y, flat);
			const lab::CieLab a = lab_of(rgb), b = lab_of(truth), c = lab_of(flat);
			most = std::max(most, lab::eye_difference(a, b));
			lo = std::min(lo, b.l);
			hi = std::max(hi, b.l);
			mean_lo = std::min(mean_lo, c.l);
			mean_hi = std::max(mean_hi, c.l);
		}
	}
	spread = hi - lo;
	mean_spread = mean_hi - mean_lo;
	MESSAGE("shown against the truth at its phase: at most " << most << " apart; L* across the liquid " << lo << " to " << hi << " (the mean scene's " << mean_lo << " to " << mean_hi << ")");
	CHECK(most < 2.0);
	CHECK(spread > mean_spread + 3.0); // (bubbles a few L* brighter than the haze between them)
	// an instrument's sample reads the mean scene whatever the phase
	for (const int y : { 205, 195 }) {
		CHECK(lab::optics_point(scene, 140.5, y + 0.5, 550.0) == lab::optics_point(mean, 140.5, y + 0.5, 550.0));
	}
}

TEST_CASE("bubbles as a texture: a smooth change of rate, size, rise or depth is a smooth change of the weight, with no snap (decision 6; R-LIQ-8's row for the bubbles) (Stage 233)") {
	const Source base{ 1.0, 6.0, 0.12, 22.0, 8.0, 0.0 };
	// a rate rising by 0.2 % a step through three times itself: new bubbles grow from nothing
	smooth_sweep("rate", 550, [&](int k) { Source s = base; s.n = base.n * std::pow(1.002, k); return s; }, 6.0);
	// a falling rate, by 2 % a step to a ten-thousandth of itself: the last bubbles shrink to nothing
	smooth_sweep("rate to nothing", 4600, [&](int k) { Source s = base; s.n = base.n * std::pow(0.998, k); return s; }, 6.0, 0.06);
	smooth_sweep("size", 400, [&](int k) { Source s = base; s.r0 = base.r0 * (1.0 + k / 400.0); return s; }, 6.0);
	smooth_sweep("rise", 400, [&](int k) { Source s = base; s.u = base.u * (1.0 + k / 800.0); return s; }, 6.0);
	smooth_sweep("chord", 400, [&](int k) { Source s = base; s.chord = base.chord * (1.0 - k / 800.0); return s; }, 6.0);
	smooth_sweep("steam's end", 400, [&](int k) { Source s = base; s.end = 3.0 + k / 100.0; s.shrink = 1.5; return s; }, 6.0);
}

// (Stage 622, GAME_SPEC §12.2, §18 O51) a boiling beaker whose blue deepens step by step, seen through its own bending
// liquid: where a pixel's beam was kept (its colour alone changed), its second colour is its last one times its first's
// change, read exactly at most every 16th change. Each one by ratio is held to the exact one, read as well.
TEST_CASE("bubbles as a texture: a deepening blue's second colours taken by ratio lie within an eighth of what is visible of the exact ones, at most 15 changes after one read; O51 fires on a ratio a quarter too bright (Stage 622)") {
	const auto run = [](int how) {
		lab::OpticsFrames frames(128, 188, 34, 22);
		frames.ratio(how);
		int k = 0;
		for (int step = 0; step < 24; ++step) {
			lab::ItemView v;
			const lab::OpticsScene base = boiling_scene(v, nullptr, true, 0, 0.004 + 0.00004 * step);
			for (int f = 0; f < 6; ++f, ++k) {
				lab::OpticsScene scene = base;
				scene.phase = static_cast<float>(5.0 + k / 60.0);
				scene.phase_moved = k > 0;
				frames.frame(scene);
			}
		}
		return frames.ratio_held();
	};
	const lab::OpticsRatioHeld held = run(1);
	MESSAGE("by ratio " << held.taken << ", read " << held.read << ", over 1: " << held.over << ", the worst " << held.worst << ", at most " << held.most_since << " changes after a read");
	CHECK(held.taken > 1000);
	CHECK(held.most_since > 1);
	CHECK(held.most_since <= 15);
	CHECK(lab::check_O51(held) == "");
	// its self-test: the ratio a quarter too bright
	const lab::OpticsRatioHeld skewed = run(2);
	MESSAGE("skewed: over 1 " << skewed.over << " of " << skewed.taken << ", the worst " << skewed.worst);
	CHECK(lab::check_O51(skewed) != "");
	// and one that goes on by ratio past its 15th change
	lab::OpticsRatioHeld long_run = held;
	long_run.most_since = 16;
	CHECK(lab::check_O51(long_run) != "");
}
