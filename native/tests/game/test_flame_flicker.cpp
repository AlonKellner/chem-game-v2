// A flame moves (GAME_SPEC §12.5 "A flame moves", Stage 314): its cycle solved at build time as harmonics over its mean
// (chem_flamegen), read at the frame's phase as a closed form of the time (a frame's span averaged: sinc), smooth in the
// valve and in the time, and drawn by the pass from a pixel's two colours (Stage 233's cache): the truth at the phase.
#include "lab/colour.hpp"
#include "lab/flame_field.hpp"
#include "lab/optics_scene.hpp"

#include "chem/optics.hpp"

#include "approx.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace ff = lab::flame_field;

namespace {

// a channel's light over its box (its columns' total times the box's area)
double light_of(const ff::Field &f, int c) {
	return f.total(c) * f.half_width_m * f.height_m;
}

// the biggest change of any cell of a channel between two fields on the same grid, over the most of either
double apart_cells(const ff::Field &a, const ff::Field &b, int c, double most) {
	double d = 0.0;
	for (int z = 0; z < ff::GRID_Z; ++z) {
		for (int x = 0; x < ff::GRID_X; ++x) {
			d = std::max(d, std::abs(static_cast<double>(a.at(x, z, c)) - b.at(x, z, c)));
		}
	}
	return d / std::max(most, 1e-30);
}

double most_cell(const ff::Field &f, int c) {
	double m = 0.0;
	for (int z = 0; z < ff::GRID_Z; ++z) {
		for (int x = 0; x < ff::GRID_X; ++x) {
			m = std::max(m, static_cast<double>(f.at(x, z, c)));
		}
	}
	return m;
}

lab::CieLab lab_of(const double rgb[3]) {
	return lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
		0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
}

// A Bunsen's flame at a valve, its bodies as the screen makes them (ui_compose.cpp's flame_bodies): its mantle, its
// soot, its inner cone where it has one; drawn `wide` pixels across, its burner's top at (x, base); (Stage 523) at a gas and
// an air, under a floor `gap_m` over it (0: none)
struct Flame {
	ff::Field field;
	std::vector<lab::OpticsBody> bodies;
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
};
Flame bunsen_at(ff::Point valve, double gap_m, float cx, float base, float wide) {
	Flame f;
	f.field = ff::at(*ff::kind("bunsen"), valve, gap_m);
	const ff::Look &look = ff::look("bunsen");
	const ff::Blend blend = ff::blend("bunsen", valve); // (Stage 498)
	const double px_m = wide / (2.0 * f.field.half_width_m);
	f.w = wide;
	f.h = static_cast<float>(f.field.height_m * px_m);
	f.x = cx - 0.5f * wide;
	f.y = base - f.h;
	bool moving = false;
	for (const auto &g : f.field.wave) {
		moving = moving || std::any_of(g.begin(), g.end(), [](float v) { return v != 0.0f; });
	}
	const auto body = [&](int channel, int lwir, const char *row, int id) {
		lab::OpticsBody b;
		b.shape = lab::OpticsBody::Cone;
		b.x = f.x;
		b.y = f.y;
		b.w = f.w;
		b.h = f.h;
		b.id = id;
		b.kelvin = 2200.0;
		b.light = channel == ff::SOOT ? nullptr : look.emitter[static_cast<size_t>(channel)];
		b.thermal = channel == ff::SOOT ? look.emitter[static_cast<size_t>(channel)] : nullptr;
		b.field = &f.field.grid;
		b.field_wave = moving ? &f.field.wave : nullptr;
		b.field_hz = ff::flicker_hz("bunsen");
		b.field_hash = 7;
		b.field_channel = channel;
		b.field_lwir = lwir;
		b.field_scale = blend.light[static_cast<size_t>(channel)] * px_m;
		b.light_to = channel == ff::SOOT ? nullptr : blend.to[static_cast<size_t>(channel)];
		b.toward = blend.toward[static_cast<size_t>(channel)];
		b.field_lwir_row = row;
		b.field_lwir_factor = lwir >= 0 ? look.light[static_cast<size_t>(lwir)] / blend.light[static_cast<size_t>(channel)] : 1.0;
		b.field_x = { blend.xyz[0][0], blend.xyz[0][1], blend.xyz[0][2], blend.xyz[0][3] }; // (Stage 1293: the pass's four slots)
		b.field_weights = { blend.xyz[1][0], blend.xyz[1][1], blend.xyz[1][2], blend.xyz[1][3] }; // (Stage 1293: the pass's four slots)
		b.field_z = { blend.xyz[2][0], blend.xyz[2][1], blend.xyz[2][2], blend.xyz[2][3] }; // (Stage 1293: the pass's four slots)
		f.bodies.push_back(b);
	};
	body(ff::MANTLE, ff::HOT, "flame_blue", 3);
	if (f.field.total(ff::SOOT) > 0.0) {
		body(ff::SOOT, ff::SOOT, "flame_soot", 4);
	}
	if (look.light[ff::INNER] > 0.0 && f.field.total(ff::INNER) > 0.0) {
		body(ff::INNER, -1, nullptr, 5);
	}
	return f;
}

Flame bunsen_at(double valve, float cx, float base, float wide) {
	return bunsen_at(ff::Point{ valve, valve }, 0.0, cx, base, wide);
}

lab::OpticsScene scene_of(const Flame &f) {
	lab::OpticsRoom room;
	room.w = room.h = 400;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	lab::OpticsScene scene;
	lab::optics_compose(scene, room, f.bodies);
	return scene;
}

// frames over a rectangle with the phase moving a sixtieth of a second a frame (that span the frame's), then every
// `step`-th pixel as shown against the truth at that phase: the most apart (eye), the truth's L* spread over the
// phases asked (the flame's flicker) against the mean's at one phase
struct Against {
	double most = 0.0, most_mean = 0.0, spread = 0.0;
	int restarted = 0;
};
Against frames_against_truth(lab::OpticsScene scene, int x0, int y0, int w, int h, int frames_n, int step) {
	lab::OpticsFrames frames(x0, y0, w, h);
	Against r;
	std::vector<double> lo, hi;
	for (int k = 0; k < frames_n; ++k) {
		scene.phase = static_cast<float>(5.0 + k / 60.0);
		scene.phase_moved = k > 0;
		scene.phase_span = k > 0 ? 1.0f / 60.0f : 0.0f;
		frames.frame(scene);
		if (k >= frames_n / 2) {
			for (int y = y0; y < y0 + h; ++y) {
				for (int x = x0; x < x0 + w; ++x) {
					r.restarted += frames.restarted(x, y) ? 1 : 0;
				}
			}
		}
		if (k < frames_n - 8 || k % 2 != 0) {
			continue;
		}
		// the last few frames: each sampled pixel as shown against the truth at its phase
		lab::OpticsScene mean = scene;
		mean.phase = -1.0f;
		size_t n = 0;
		for (int y = y0 + 1; y < y0 + h - 1; y += step) {
			for (int x = x0 + 1; x < x0 + w - 1; x += step, ++n) {
				double rgb[3], truth[3], flat[3], flat_shown[3];
				frames.colour(scene, x, y, rgb);
				lab::optics_truth(scene, x, y, truth);
				const lab::CieLab b = lab_of(truth);
				if (lab::eye_difference(lab_of(rgb), b) > r.most && std::getenv("FLAME_WHY") != nullptr) {
					double m[3];
					lab::optics_truth(mean, x, y, m);
					MESSAGE("(" << x << ", " << y << ") frame " << k << ": shown L* " << lab_of(rgb).l << " a " << lab_of(rgb).a << " b " << lab_of(rgb).b << ", truth " << b.l << " " << b.a << " " << b.b << ", mean's truth " << lab_of(m).l << " " << lab_of(m).a << " " << lab_of(m).b);
				}
				r.most = std::max(r.most, lab::eye_difference(lab_of(rgb), b));
				if (k == frames_n - 2) {
					frames.colour(mean, x, y, flat_shown);
					lab::optics_truth(mean, x, y, flat);
					r.most_mean = std::max(r.most_mean, lab::eye_difference(lab_of(flat_shown), lab_of(flat)));
				}
				if (lo.size() <= n) {
					lo.push_back(b.l);
					hi.push_back(b.l);
				}
				lo[n] = std::min(lo[n], b.l);
				hi[n] = std::max(hi[n], b.l);
			}
		}
	}
	for (size_t n = 0; n < lo.size(); ++n) {
		r.spread = std::max(r.spread, hi[n] - lo[n]);
	}
	return r;
}

} // namespace

TEST_CASE("flame moves: a flame puffs where its first harmonics hold `cycle_held` of its fluctuation, stands still where they do not, and each burner is drawn at the mean of its puffing rungs' frequencies to a 64th of a hertz (Stage 488)") {
	for (const ff::Kind &k : ff::table()) {
		for (const ff::Rung &r : k.rungs) {
			bool still = true;
			for (const auto &g : r.wave) {
				still = still && std::all_of(g.begin(), g.end(), [](float v) { return v == 0.0f; });
			}
			const double held = r.captured.size() >= static_cast<size_t>(ff::HARMONICS) ? r.captured[ff::HARMONICS - 1] : 0.0;
			MESSAGE(k.name << " " << r.param << ": " << r.flicker_hz << " Hz, its first " << ff::HARMONICS << " harmonics hold " << held << (still ? " (it stands still)" : ""));
			// (Stage 488) a cycle whose first harmonics hold 0.4 of its fluctuation puffs (data/flame.json `cycle_held`);
			// less is the solver's noise: drawn still
			CHECK(still == !(r.flicker_hz > 0.0 && held >= 0.4));
			CHECK(ff::puffs(r) == !still);
		}
	}
	// (Stage 336) the lazy Bunsen, at a laboratory burner's gas, puffs at every setting with its air near closed.
	// (Stage 1014) A spirit flame no longer puffs: this case asserted that its tall flames did (Stage 488); a wick's
	// small flame in still air stands still (the test of Stage 1014 below)
	for (const double param : { 0.05, 0.15, 0.3 }) {
		CHECK(ff::at(*ff::kind("bunsen"), param).wave[0] != ff::Field{}.wave[0]);
	}
	// the Bunsen's puff (a diffusion flame with its air near closed) has a cycle; its stiff blue cone none
	CHECK(ff::at(*ff::kind("bunsen"), 0.3).wave[0] != ff::at(*ff::kind("bunsen"), 1.0).wave[0]);
	{
		const double hz = ff::flicker_hz("bunsen");
		MESSAGE("bunsen puffs at " << hz << " Hz");
		CHECK(hz * 64.0 == std::round(hz * 64.0)); // (a whole number of cycles in the pass's 64 s: its wrap no step)
	}
	// (Stage 488) the Bunsen's rate its solved puffs', within Cetegen and Ahmed's for its 13 mm bore by three tenths (its
	// scatter some 20 %; data/flame.json `puff_hz_sqrt_m`)
	CHECK(ff::flicker_hz("bunsen") == doctest::Approx(1.5 / std::sqrt(0.013)).epsilon(0.3));
}

TEST_CASE("flame moves: a spirit flame in still air stands still: each fuel's, at a low, the made and the highest wick, free or under a vessel, is the same at every phase over 2 s and has no frequency (Stage 1014)") {
	// (the phases are a probe's, 12 a second, not the flame's own frequency: a flame with no frequency is still asked)
	constexpr double PROBE_HZ = 12.0, FRAME = 1.0 / 60.0;
	for (const char *name : { "spirit", "spirit_methanol", "spirit_isopropanol" }) {
		CHECK_MESSAGE(ff::flicker_hz(name) == 0.0, name << " has a frequency of " << ff::flicker_hz(name) << " Hz");
		const ff::Kind *k = ff::kind(name);
		REQUIRE(k != nullptr);
		for (const double share : { 0.65, 1.0, 1.32 }) {
			for (const double gap : { 0.0, k->bench_gap_m }) {
				const ff::Field f = ff::at(*k, share, gap);
				const ff::Field first = f.at_phase(0.0, PROBE_HZ * FRAME);
				int moved = 0; // (frames that differ from the first)
				for (int frame = 1; frame <= 120; ++frame) {
					moved += f.at_phase(PROBE_HZ * FRAME * frame, PROBE_HZ * FRAME).grid != first.grid ? 1 : 0;
				}
				CHECK_MESSAGE(moved == 0, name << " at " << share << (gap > 0.0 ? " under a vessel" : "") << ": " << moved << " of 120 frames differ from the first");
			}
		}
	}
}

TEST_CASE("flame moves: a spirit flame is not cut off at the top of its box: in every free rung of every fuel, the top row's mantle and soot are at most 0.05 of their peak (Stage 1014)") {
	for (const char *name : { "spirit", "spirit_methanol", "spirit_isopropanol" }) {
		const ff::Kind *k = ff::kind(name);
		REQUIRE(k != nullptr);
		for (const ff::Rung &r : k->rungs) {
			for (const int c : { ff::MANTLE, ff::SOOT }) {
				double peak = 0.0, top = 0.0;
				for (int z = 0; z < ff::GRID_Z; ++z) {
					for (int x = 0; x < ff::GRID_X; ++x) {
						const double v = r.at(x, z, c);
						peak = std::max(peak, v);
						top = z == ff::GRID_Z - 1 ? std::max(top, v) : top;
					}
				}
				CHECK_MESSAGE(top <= 0.05 * peak, name << " " << r.param << (c == ff::SOOT ? " soot" : " mantle") << ": the top row holds " << (peak > 0.0 ? top / peak : 0.0) << " of its peak, its box " << r.height_m * 1e3 << " mm");
			}
		}
	}
}

TEST_CASE("flame moves: a closed form of the time: over a whole cycle (or a frame that spans one) it is its mean, at a moment it moves about its mean, and it is never under nought (Stage 314)") {
	const ff::Field f = ff::at(*ff::kind("bunsen"), 0.3);
	ff::Field at_rest = f; // (its mean, none of it under nought: the solver's soot dips a hair under in places)
	for (float &v : at_rest.grid) {
		v = std::max(v, 0.0f);
	}
	for (int c : { ff::MANTLE, ff::SOOT, ff::HOT }) {
		const double most = most_cell(f, c);
		// a frame whose span is a whole cycle: its mean, whatever its phase
		for (double at : { 0.0, 0.3, 0.71 }) {
			CHECK(apart_cells(f.at_phase(at, 1.0), at_rest, c, most) < 1e-5);
		}
		// the mean over 64 moments of a cycle: its mean (but where a moment's would be under nought)
		ff::Field sum = f;
		sum.grid.fill(0.0f);
		double moved = 0.0;
		for (int k = 0; k < 64; ++k) {
			const ff::Field g = f.at_phase(k / 64.0, 0.0);
			moved = std::max(moved, apart_cells(g, f, c, most));
			for (size_t i = 0; i < sum.grid.size(); ++i) {
				sum.grid[i] += g.grid[i] / 64.0f;
				CHECK(g.grid[i] >= 0.0f);
			}
		}
		MESSAGE("channel " << c << ": a moment moves a cell by up to " << moved << " of its most; the moments' mean is within " << apart_cells(sum, f, c, most) << " of the mean");
		CHECK(moved > 0.1); // (it moves)
		// (its harmonics' sum dips under nought where its soot's puff is sharp, and is cut there: its mean the more by that)
		CHECK(apart_cells(sum, f, c, most) < (c == ff::SOOT ? 0.1 : 0.01));
	}
}

TEST_CASE("flame moves: a smooth change of its valve or of the time is a smooth change of each channel at every phase, with no snap where its cycle fades to its stiff blue cone (R-LIQ-8's row for flames) (Stage 314)") {
	const ff::Kind &k = *ff::kind("bunsen");
	const double lo = k.rungs.front().param, hi = k.rungs.back().param;
	for (double phase : { 0.0, 0.25, 0.5, 0.75 }) {
		for (int c = 0; c < ff::CHANNELS; ++c) {
			double was = -1.0, most = 0.0, biggest = 0.0;
			for (int i = 0; i <= 400; ++i) {
				const double light = light_of(ff::at(k, lo + (hi - lo) * i / 400.0).at_phase(phase, 0.0), c);
				most = std::max(most, light);
				biggest = was >= 0.0 ? std::max(biggest, std::abs(light - was)) : biggest;
				was = light;
			}
			MESSAGE("phase " << phase << ", channel " << c << ": the biggest step of the valve's " << biggest / std::max(most, 1e-30) << " of its most");
			CHECK(biggest <= 0.02 * most);
		}
	}
	// the time: a 200th of a cycle a step moves no cell by more than a twentieth of its most (its soot, which puffs up to
	// one and a half times its mean, a tenth)
	const ff::Field f = ff::at(k, 0.3);
	for (int c : { ff::MANTLE, ff::SOOT }) {
		const double most = most_cell(f, c);
		double biggest = 0.0;
		for (int i = 0; i < 200; ++i) {
			biggest = std::max(biggest, apart_cells(f.at_phase(i / 200.0, 0.0), f.at_phase((i + 1) / 200.0, 0.0), c, most));
		}
		MESSAGE("channel " << c << ": a 200th of a cycle moves a cell by up to " << biggest << " of its most");
		CHECK(biggest < (c == ff::SOOT ? 0.1 : 0.05));
	}
}

// ctest: threads 4
TEST_CASE("flame moves: a Bunsen's flame flickering is drawn from each pixel's two colours as the truth at the frame's phase, its pixels settled and kept while the phase moves, and an instrument reads its mean (Stage 314)") {
	const Flame f = bunsen_at(0.3, 200.0f, 300.0f, 40.0f);
	const lab::OpticsScene scene = scene_of(f);
	REQUIRE(lab::check_O1(scene) == "");
	const int x0 = static_cast<int>(f.x), y0 = static_cast<int>(f.y), w = static_cast<int>(f.w), h = static_cast<int>(f.h);
	const Against r = frames_against_truth(scene, x0, y0, w, h, 48, 3);
	MESSAGE("a Bunsen at 0.3 open (" << w << " x " << h << " px): at most " << r.most << " from the truth at its phase (the mean's frames from its truth: " << r.most_mean << "); a pixel's L* spread over the last frames " << r.spread << "; restarted " << r.restarted);
	// (measured 2.8, the still flame's own frames 2.3: a ratio for each of X, Y and Z parts the yellow soot and the blue
	// mantle where they mix and puff unlike; one ratio for all was 5.1 off with the measured emitters: Stage 498.
	// (Stage 535) 4.4, its soot twice as bright: what its flame adds is its first estimate, which no correction settles,
	// and where the soot thins out that estimate's few per cent show. Under what is seen, 8: TDD 535, Open)
	CHECK(r.most < 5.0);
	CHECK(r.restarted == 0);
	CHECK(r.spread > 10.0);
	// a frame that stands for a whole cycle (or many: a speed-up) shows its mean, whatever its phase
	{
		lab::OpticsFrames frames(x0, y0, w, h);
		lab::OpticsScene fast = scene, mean = scene;
		for (int k = 0; k < 24; ++k) {
			fast.phase = static_cast<float>(5.0 + k * 0.37);
			fast.phase_moved = k > 0;
			fast.phase_span = k > 0 ? static_cast<float>(1.0 / ff::flicker_hz("bunsen")) : 0.0f;
			frames.frame(fast);
		}
		mean.phase = -1.0f;
		double most = 0.0;
		for (int y = y0 + 1; y < y0 + h - 1; y += 3) {
			for (int x = x0 + 1; x < x0 + w - 1; x += 3) {
				double a[3], b[3];
				frames.colour(fast, x, y, a);
				frames.colour(mean, x, y, b);
				most = std::max(most, lab::eye_difference(lab_of(a), lab_of(b)));
			}
		}
		MESSAGE("a frame a whole cycle long: at most " << most << " from its mean");
		CHECK(most < 0.05);
	}
	// an instrument reads the mean, whatever the phase
	lab::OpticsScene at = scene, mean = scene;
	at.phase = 7.3f;
	mean.phase = -1.0f;
	CHECK(lab::optics_point(at, f.x + 0.5 * f.w, f.y + 0.6 * f.h, 550.0) == lab::optics_point(mean, f.x + 0.5 * f.w, f.y + 0.6 * f.h, 550.0));
}

TEST_CASE("flame moves: no cell's light swings by more than light can: each harmonic within twice its mean, so no near-empty cell's ratio draws a block beside the flame (Stage 498)") {
	// (a light never under nought whose mean is m: its n-th harmonic's amplitude 2 |mean of f e^int| <= 2 m)
	double worst = 0.0;
	for (const ff::Kind &k : ff::table()) {
		const auto held = [&](const ff::Rung &r) {
			for (size_t i = 0; i < r.mean.size(); ++i) {
				const double most = 2.0 * std::max(0.0, static_cast<double>(r.mean[i]));
				for (size_t n = 0; n < static_cast<size_t>(ff::HARMONICS); ++n) {
					worst = std::max(worst, std::hypot(r.wave[2 * n][i], r.wave[2 * n + 1][i]) - most * (1.0 + 1e-6));
				}
			}
		};
		std::for_each(k.rungs.begin(), k.rungs.end(), held);
		for (const auto &list : k.floors) {
			std::for_each(list.begin(), list.end(), held);
		}
	}
	MESSAGE("the most a cell swings past it: " << worst);
	CHECK(worst < 1e-12); // (a float's rounding)
}

TEST_CASE("flame moves: a flame mixed between its solved gaps, gases and airs keeps each harmonic within twice its mean, so none of its pixels is a speck brighter than its flame or darker than nothing (Stage 523)") {
	// (the user's dark specks by a flame's corners under a flask: mixed as a + t (b - a) in floats, a cell bright at one
	// gap and all but dark at the next lost its mean and kept its harmonics: 164 of these valves and gaps)
	const ff::Kind &k = *ff::kind("bunsen");
	double worst = 0.0;
	int fields = 0;
	const auto held = [&](const ff::Field &f) {
		++fields;
		for (size_t i = 0; i < f.grid.size(); ++i) {
			const double mean = f.grid[i];
			REQUIRE(mean >= 0.0);
			for (size_t n = 0; n < static_cast<size_t>(ff::HARMONICS); ++n) {
				const double swing = std::hypot(static_cast<double>(f.wave[2 * n][i]), static_cast<double>(f.wave[2 * n + 1][i]));
				if (swing > 1e-36) { // (under it a float's own steps are coarse: nothing is drawn)
					worst = std::max(worst, swing / std::max(mean, 1e-300));
				}
			}
		}
	};
	for (int v = 1; v <= 20; ++v) {
		for (const double air : { 1.0, 0.5 }) { // (its air by its gas, and half of that)
			const ff::Point p{ v / 20.0, v / 20.0 * air };
			const double high = ff::at(k, p, 0.0).height_m;
			for (int s = 2; s <= 21; ++s) {
				held(ff::at(k, p, s / 20.0 * high));
			}
		}
	}
	MESSAGE(fields << " fields: a harmonic at most " << worst << " times its mean");
	CHECK(worst < 2.0 * (1.0 + 1e-5));
	// and drawn where the specks were (a Bunsen at 0.3 of its valve, its floor at 0.3 and 0.35 of its free flame, 185 px
	// high): no pixel at any phase much dimmer than the wall alone, none brighter than its flame can be
	const ff::Point p{ 0.3, 0.3 };
	double least = 1e9, most = 0.0, wall = 1e9;
	for (const double share : { 0.3, 0.35 }) {
		const double gap = share * ff::at(k, p, 0.0).height_m;
		const ff::Field field = ff::at(k, p, gap);
		const Flame f = bunsen_at(p, gap, 200.0f, 380.0f, static_cast<float>(2.0 * field.half_width_m * static_cast<double>(static_cast<float>(185.0 / gap))));
		lab::OpticsScene scene = scene_of(f);
		// (the flame's left half: it is the same either side)
		const int x0 = std::max(0, static_cast<int>(f.x)), y0 = static_cast<int>(f.y), w = 200 - x0, h = static_cast<int>(f.h) - 1;
		lab::OpticsFrames frames(x0, y0, w, h);
		{ // (the wall alone over the same pixels: Stage 648's flame under its gauze is wider, over the wall's dimmer corner)
			Flame none = f; // (its bodies as they are, lighting nothing)
			for (lab::OpticsBody &b : none.bodies) {
				b.field_scale = 0.0;
			}
			lab::OpticsScene bare = scene_of(none);
			lab::OpticsFrames bare_frames(x0, y0, w, h);
			bare.phase = 1.0f;
			bare_frames.frame(bare);
			for (int y = y0; y < y0 + h; ++y) {
				for (int x = x0; x < x0 + w; ++x) {
					double c[3];
					bare_frames.colour(bare, x, y, c);
					wall = std::min({ wall, c[0], c[1], c[2] });
				}
			}
		}
		for (int q = 0; q < 6; ++q) {
			scene.phase = 1.0f;
			frames.frame(scene);
		}
		for (int n = 0; n < 12; ++n) {
			scene.phase = static_cast<float>((20.0 + n / 12.0) / ff::flicker_hz("bunsen"));
			for (int y = y0; y < y0 + h; ++y) {
				for (int x = x0; x < x0 + w; ++x) {
					double c[3];
					frames.colour(scene, x, y, c);
					least = std::min({ least, c[0], c[1], c[2] });
					most = std::max({ most, c[0], c[1], c[2] });
				}
			}
		}
	}
	MESSAGE("drawn: its light from " << least << " to " << most << " of the room's white (the wall alone from " << wall << ")");
	// (its soot before the wall takes some of its light, as soot does: 0.82 of it under Stage 320's floor, 0.817 under
	// Stage 648's gauze, where its soot pools under the bottom; a speck, its harmonics past its mean, is the check above's)
	CHECK(least > 0.8 * wall);
	CHECK(most < 1000.0);
}
