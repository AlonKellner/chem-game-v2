// Heat shimmer (GAME_SPEC §12.5 Heat shimmer, Stage 319; the roadmap's T-LIQ-10, R-LIQ-11): what is seen past a flame's
// hot gas is bent by it (Gladstone and Dale's: air's index as its density), at its true size, a closed form of the
// frame's time drawn as a pixel is shown, never state: an instrument reads none of it.
#include "lab/flame_field.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/shimmer.hpp"
#include "lab/ui.hpp"

#include "approx.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace ff = lab::flame_field;

namespace {

// the lab's screen at 1x: a centimetre of the bench 5.875 px (Stage 134's half scale), its wall half of a 750 mm bench
// behind its plane (Stage 319)
constexpr double PX_M = 587.5, WALL_PX = 0.5 * 75.0 * 5.875;

// A flame as the screen makes it (ui_compose.cpp's flame_bodies), its mantle alone (the body its shimmer is read off),
// at its true size `zoom` times the screen's 1x, its burner's top at (cx, base)
struct Flame {
	ff::Field field;
	std::vector<lab::OpticsBody> bodies;
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
};
Flame flame_at(const char *kind, double param, float cx, float base, double zoom = 1.0, bool shimmers = true) {
	Flame f;
	f.field = ff::at(*ff::kind(kind), param);
	const ff::Look &look = ff::look(kind);
	const double px_m = PX_M * zoom * look.drawn;
	f.w = static_cast<float>(2.0 * f.field.half_width_m * px_m);
	f.h = static_cast<float>(f.field.height_m * px_m);
	f.x = cx - 0.5f * f.w;
	f.y = base - f.h;
	bool moving = false;
	for (const auto &g : f.field.wave) {
		moving = moving || std::any_of(g.begin(), g.end(), [](float v) { return v != 0.0f; });
	}
	lab::OpticsBody b;
	b.shape = lab::OpticsBody::Cone;
	b.x = f.x;
	b.y = f.y;
	b.w = f.w;
	b.h = f.h;
	b.id = 3;
	b.kelvin = 2200.0;
	b.light = look.emitter[ff::MANTLE];
	b.field = &f.field.grid;
	b.field_wave = moving ? &f.field.wave : nullptr;
	b.field_hz = ff::flicker_hz(kind);
	b.field_hash = 7;
	b.field_channel = ff::MANTLE;
	b.field_lwir = ff::HOT;
	b.field_scale = look.light[ff::MANTLE] * px_m;
	b.field_lwir_row = "flame_blue";
	b.field_lwir_factor = look.light[ff::HOT] / look.light[ff::MANTLE];
	for (int c = 0; c < ff::CHANNELS; ++c) {
		b.field_weights[static_cast<size_t>(c)] = static_cast<float>(look.light[static_cast<size_t>(c)] * look.luminance[static_cast<size_t>(c)]);
	}
	if (shimmers) {
		b.shimmer = lab::shimmer::of(f.field, look, 293.15).slots();
	}
	f.bodies.push_back(b);
	return f;
}

// its scene in a room `size` pixels square, the wall behind it ruled in upright stripes `stripe` pixels wide (0: plain)
lab::OpticsScene scene_of(const Flame &f, double zoom = 1.0, float size = 400.0f, float stripe = 0.0f) {
	lab::OpticsRoom room;
	room.w = room.h = size;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	room.wall_px = WALL_PX * zoom;
	room.gap_px = 120.0 * zoom;
	for (float x = 0.0f; stripe > 0.0f && x < size; x += 2.0f * stripe) {
		room.shapes.push_back(lab::OpticsShape{ x, 0.0f, stripe, size, 0.2 });
	}
	lab::OpticsScene scene;
	lab::optics_compose(scene, room, f.bodies);
	return scene;
}

double length(const double b[2]) {
	return std::sqrt(b[0] * b[0] + b[1] * b[1]);
}

// what a flame bends what is seen past it over its box and up to `up` px over it, at the scene's phase: its most (px),
// and its sum over the screen (px of bend times px^2: how much of the picture moves, and how far)
struct Bends {
	double most = 0.0, sum = 0.0;
	double at_x = 0.0, at_y = 0.0; // (where its most is, over its box's width and height from its axis and its burner)
};
Bends bends(const lab::OpticsFrames &frames, const lab::OpticsScene &scene, const Flame &f, double up = 300.0, double step = 0.5) {
	Bends out;
	double b[2];
	const double wide = std::max(static_cast<double>(f.w), 40.0);
	for (double y = f.y + 1.06 * f.h; y > f.y - up; y -= step) {
		for (double x = f.x + 0.5 * f.w - wide; x < f.x + 0.5 * f.w + wide; x += step) {
			frames.bend(scene, x, y, b);
			if (length(b) > out.most) {
				out.most = length(b);
				out.at_x = (x - f.x - 0.5 * f.w) / f.w;
				out.at_y = (f.y + f.h - y) / f.h;
			}
			out.sum += length(b) * step * step;
		}
	}
	return out;
}
double most_bend(const lab::OpticsFrames &frames, const lab::OpticsScene &scene, const Flame &f) {
	return bends(frames, scene, f).most;
}

} // namespace

TEST_CASE("measured: dry air's refractivity is Edlen's standard air's at its own conditions (n - 1 = 2.7713e-4 at 15 C, 101.325 kPa, 589.3 nm, from his dispersion formula), and goes as its density, Gladstone and Dale's (Stage 319)") {
	// Edlén (1966), Metrologia 2, 71: (n - 1) 10^8 = 8342.13 + 2406030 / (130 - sigma^2) + 15997 / (38.9 - sigma^2), sigma in
	// inverse micrometres (vacuum)
	const double sigma2 = 1.0 / (0.5893 * 0.5893);
	const double edlen = (8342.13 + 2406030.0 / (130.0 - sigma2) + 15997.0 / (38.9 - sigma2)) * 1e-8;
	CHECK(lab::shimmer::refractivity(288.15) == testing_support::within(edlen, 1e-6, 1e-8));
	// its density's share: the ideal gas's at one atmosphere
	const double standard = lab::shimmer::refractivity(288.15);
	CHECK(lab::shimmer::refractivity(2 * 288.15) == doctest::Approx(0.5 * standard).epsilon(1e-12));
	CHECK(lab::shimmer::refractivity(273.15) == doctest::Approx(standard * 288.15 / 273.15).epsilon(1e-12));
}

TEST_CASE("shimmer: a flame bends what is seen past it at its true size, by its own hot gas: its bend's angle as hot as it is, how much of the picture it moves as large as it is (a Bunsen's, lazy or wide open, more than a spirit burner's), twice as far at twice the zoom, and nothing far from it (Stage 319)") {
	lab::OpticsFrames frames(0, 0, 1, 1);
	double bend[2];
	const auto of = [&](const char *kind, double param, double zoom) {
		const Flame f = flame_at(kind, param, 600.0f, 1000.0f, zoom);
		lab::OpticsScene scene = scene_of(f, zoom, 1100.0f);
		scene.phase = -1.0f; // (its mean)
		return bends(frames, scene, f, 300.0 * zoom, zoom >= 4.0 ? 1.0 : 0.5);
	};
	const Bends open = of("bunsen", 1.0, 1.0), lazy = of("bunsen", 0.3, 1.0), least = of("bunsen", 0.2, 1.0), spirit = of("spirit", 1.0, 1.0);
	MESSAGE("at 1x, its most bend (px) and its sum (px^3): a Bunsen wide open " << open.most << ", " << open.sum << "; at 0.3 " << lazy.most << ", " << lazy.sum << "; at its least " << least.most << ", " << least.sum << "; a spirit burner's " << spirit.most << ", " << spirit.sum);
	// at true size: a tenth of a pixel or so at 1x, the angle (the bend over the wall's depth) some 1e-4 to 1e-3 rad,
	// the order a schlieren picture of a small flame shows; as hot gas bends a line of sight by its temperature's
	// contrast over the path through it, about as much for a small flame as a large one
	CHECK(open.most > 0.03);
	CHECK(open.most < 1.0);
	CHECK(open.most / WALL_PX > 1e-4);
	CHECK(open.most / WALL_PX < 3e-3);
	CHECK(spirit.most > 0.3 * open.most);
	// how much it moves goes with its size: its flame's width and height, its plume (a Bunsen's air closed makes it taller
	// and lazier, so the valve's least moves about as much as its most)
	CHECK(open.sum > 2.0 * spirit.sum);
	CHECK(lazy.sum > 2.0 * spirit.sum);
	CHECK(least.sum > 2.0 * spirit.sum);
	// resolved (its edge many pixels across), twice the zoom bends twice as far
	const Bends four = of("bunsen", 1.0, 4.0), eight = of("bunsen", 1.0, 8.0);
	MESSAGE("a Bunsen wide open, its most bend at 4x " << four.most << " px (at " << four.at_x << ", " << four.at_y << " of its box), at 8x " << eight.most << " (at " << eight.at_x << ", " << eight.at_y << ")");
	CHECK(eight.most == doctest::Approx(2.0 * four.most).epsilon(0.15));
	// nothing beside it, nor under its burner's top
	const Flame f = flame_at("bunsen", 1.0, 200.0f, 390.0f);
	lab::OpticsScene scene = scene_of(f);
	scene.phase = 3.0f;
	frames.bend(scene, f.x - 8.0 * f.w, f.y + 0.5 * f.h, bend);
	CHECK(length(bend) == 0.0);
	frames.bend(scene, f.x + 0.5 * f.w, f.y + 1.05 * f.h + 3.0, bend);
	CHECK(length(bend) == 0.0);
	// none drawn for a flame that has none
	const Flame none = flame_at("bunsen", 1.0, 200.0f, 390.0f, 1.0, false);
	CHECK(most_bend(frames, scene_of(none), none) == 0.0);
}

TEST_CASE("shimmer: a closed form of the time: the same at the same moment, smooth as the time moves in small steps, its waves averaged over a frame's span, no step where the phase wraps at 64 s, and its plume's turbulence moving over the flame's top (R-LIQ-8's row) (Stage 319)") {
	lab::OpticsFrames frames(0, 0, 1, 1);
	const Flame f = flame_at("bunsen", 1.0, 200.0f, 390.0f);
	lab::OpticsScene scene = scene_of(f);
	// places over its box's top, in its plume
	std::vector<std::pair<double, double>> places;
	for (int k = 1; k <= 4; ++k) {
		places.emplace_back(f.x + 0.5 * f.w + 0.3 * f.w * (k - 2), f.y - k * 0.5 * f.w);
	}
	const auto bend_at = [&](float phase, size_t k, double b[2]) {
		scene.phase = phase;
		frames.bend(scene, places[k].first, places[k].second, b);
	};
	double a[2], b[2];
	// the same at the same moment
	bend_at(7.25f, 1, a);
	bend_at(7.25f, 1, b);
	CHECK(a[0] == b[0]);
	CHECK(a[1] == b[1]);
	// it moves, and in small steps of the time by small steps
	std::vector<double> steps;
	double spread = 0.0, snap = 0.0;
	for (size_t k = 0; k < places.size(); ++k) {
		double lo = 1e30, hi = -1e30;
		bend_at(5.0f, k, a);
		for (int i = 1; i <= 600; ++i) {
			bend_at(static_cast<float>(5.0 + i / 1200.0), k, b);
			steps.push_back(std::hypot(b[0] - a[0], b[1] - a[1]));
			lo = std::min(lo, b[0]);
			hi = std::max(hi, b[0]);
			a[0] = b[0];
			a[1] = b[1];
		}
		spread = std::max(spread, hi - lo);
		// no snap: each step about as long as the steps either side of it (its waves are many steps a cycle)
		for (size_t i = steps.size() - 599; i + 1 < steps.size(); ++i) {
			snap = std::max(snap, steps[i] / std::max({ steps[i - 1], steps[i + 1], 1e-6 }));
		}
	}
	std::vector<double> sorted = steps;
	std::sort(sorted.begin(), sorted.end());
	const double median = sorted[sorted.size() / 2], biggest = sorted.back();
	MESSAGE("over half a second in steps of 1/1200 s: its bend moves over " << spread << " px; its biggest step " << biggest << " px, its median " << median << "; a step at most " << snap << " of the longer beside it");
	CHECK(spread > 0.05);
	CHECK(snap < 1.5);
	// the wrap: 64 s is a whole number of every wave's cycles, so the moment before it and the one after are a step apart
	// as any two are
	bend_at(64.0f - 1.0f / 1200.0f, 2, a);
	bend_at(1.0f / 1200.0f, 2, b);
	CHECK(std::hypot(b[0] - a[0], b[1] - a[1]) <= 2.0 * biggest);
	// a frame that spans many of its waves' cycles (a speed-up) shows little of them
	scene.phase_span = 1.0f;
	bend_at(9.0f, 2, a);
	bend_at(9.37f, 2, b);
	const double fast = std::hypot(b[0] - a[0], b[1] - a[1]);
	scene.phase_span = 0.0f;
	MESSAGE("a frame a second long: two frames 0.37 s apart " << fast << " px apart");
	CHECK(fast < 0.25 * spread);
}

TEST_CASE("shimmer: its gas turbulent from where its light ends, not over its box alone: still in its flame, moving over its tip within its box; and swaying with the room's draught, a stronger flame less (Stage 319)") {
	const Flame f = flame_at("bunsen", 1.0, 300.0f, 900.0f, 4.0);
	const lab::shimmer::Shape sh = lab::shimmer::of(f.field, ff::look("bunsen"), 293.15);
	MESSAGE("a Bunsen wide open: its light ends " << sh.tip << " of its box's height up; its sway's tilt " << sh.tilt << " rad");
	REQUIRE(sh.tip > 0.05);
	REQUIRE(sh.tip < 0.95);
	lab::OpticsScene scene = scene_of(f, 4.0, 1100.0f);
	lab::OpticsFrames frames(0, 0, 1, 1);
	const double tip_y = f.y + f.h * (1.0 - sh.tip), hw = 0.5 * f.w;
	// how far the bend at (x, y) moves over half a second
	const auto moves = [&](double x, double y) {
		double lo = 1e30, hi = -1e30;
		for (int i = 0; i <= 120; ++i) {
			scene.phase = static_cast<float>(3.0 + i / 240.0);
			double b[2];
			frames.bend(scene, x, y, b);
			lo = std::min(lo, b[0]);
			hi = std::max(hi, b[0]);
		}
		return hi - lo;
	};
	const double in_flame = moves(f.x + hw * 0.6, tip_y + 0.3 * (f.y + f.h - tip_y));
	const double over_tip = moves(f.x + hw * 0.6, tip_y - 0.5 * (tip_y - f.y));
	MESSAGE("its bend moves over half a second by " << in_flame << " px in its flame, " << over_tip << " px over its tip in its box");
	CHECK(in_flame < 1e-6); // (a wide-open Bunsen's flame stands still)
	CHECK(over_tip > 0.02);
	// its sway: the room's draught over its rise; a flame that rises faster leans less, none more than tilt_most
	const lab::shimmer::Shape lazy = lab::shimmer::of(ff::at(*ff::kind("bunsen"), 0.3), ff::look("bunsen"), 293.15);
	const lab::shimmer::Shape spirit = lab::shimmer::of(ff::at(*ff::kind("spirit"), 1.0), ff::look("spirit"), 293.15);
	for (const lab::shimmer::Shape *x : { &sh, &lazy, &spirit }) {
		const double rise_m_s = x->rise * x->half_width_m;
		CHECK(x->tilt == doctest::Approx(std::min(lab::shimmer::constants().draught_m_s / rise_m_s, lab::shimmer::constants().tilt_most)));
		CHECK(x->tilt > 0.0);
	}
	MESSAGE("its tilt: a Bunsen wide open " << sh.tilt << ", at 0.3 " << lazy.tilt << ", a spirit burner's " << spirit.tilt);
	// and where its light ends moves smoothly with the valve: no step more than twice the longer beside it (the ladder
	// has a steep stretch near 0.44 open, some 0.02 of its box's height a step for a few steps)
	std::vector<double> tips;
	for (int i = 0; i <= 200; ++i) {
		tips.push_back(lab::shimmer::of(ff::at(*ff::kind("bunsen"), 0.2 + 0.8 * i / 200.0), ff::look("bunsen"), 293.15).tip);
	}
	double biggest = 0.0, snap = 0.0;
	for (size_t i = 1; i + 1 < tips.size(); ++i) {
		const double step = std::abs(tips[i] - tips[i - 1]), before = i >= 2 ? std::abs(tips[i - 1] - tips[i - 2]) : step, after = std::abs(tips[i + 1] - tips[i]);
		biggest = std::max(biggest, step);
		snap = std::max(snap, step / std::max({ before, after, 1e-3 }));
	}
	MESSAGE("where its light ends, over the valve in 200 steps: its biggest step " << biggest << " of its box's height, a step at most " << snap << " of the longer beside it");
	CHECK(biggest < 0.03);
	CHECK(snap < 2.0);
}

TEST_CASE("shimmer: over its box its plume fades as it rises: its bend smaller and slower the higher (its eddies growing with its width), faded to nothing at its reach, not cut, at the same height at every zoom (what an eye at the bench sees) (Stage 319)") {
	double cm[2] = { 0.0, 0.0 };
	for (int z = 0; z < 2; ++z) {
		const double zoom = z == 0 ? 4.0 : 8.0;
		const Flame f = flame_at("bunsen", 1.0, 300.0f, static_cast<float>(250.0 * zoom), zoom);
		lab::OpticsScene scene = scene_of(f, zoom, static_cast<float>(275.0 * zoom));
		lab::OpticsFrames frames(0, 0, 1, 1);
		const double hw = 0.5 * f.w, cx = f.x + hw;
		// at a height over its box's top (half widths): its most bend over 4 s (beside its axis, where it is steepest), and
		// how many times a second it turns about
		const auto at = [&](double over, double &most, double &turns) {
			most = 0.0;
			int changes = 0;
			double last = 0.0, sum = 0.0;
			std::vector<double> xs;
			for (int i = 0; i <= 960; ++i) {
				scene.phase = static_cast<float>(10.0 + i / 240.0);
				double b[2];
				frames.bend(scene, cx + 0.5 * hw * (1.0 + over / 6.0), f.y - over * hw, b);
				xs.push_back(b[0]);
				sum += b[0];
				most = std::max(most, std::hypot(b[0], b[1]));
			}
			const double mean = sum / static_cast<double>(xs.size());
			for (size_t i = 0; i < xs.size(); ++i) {
				const double d = xs[i] - mean;
				changes += i > 0 && (d > 0.0) != (last > 0.0) ? 1 : 0;
				last = d;
			}
			turns = changes / 2.0 / 4.0;
		};
		std::vector<double> mosts, rates;
		double reach = 0.0;
		for (double over = 1.0; over < 40.0; over += 1.0) {
			double m = 0.0, r = 0.0;
			at(over, m, r);
			if (m > 0.0) {
				reach = over;
				mosts.push_back(m);
				rates.push_back(r);
				MESSAGE(over << " half widths over its box (" << over * f.field.half_width_m * ff::look("bunsen").drawn * 100.0 << " cm): its most bend " << m << " px (the wall moved " << m / (PX_M * zoom) * 1000.0 << " mm), turning " << r << " times a second");
			}
		}
		cm[z] = reach * f.field.half_width_m * ff::look("bunsen").drawn * 100.0;
		MESSAGE("at " << zoom << "x drawn to " << reach << " half widths over its box (" << cm[z] << " cm)");
		CHECK(reach > 3.0);
		CHECK(reach < 30.0); // (faded to nothing well before the cap)
		// smaller and slower the higher: its last sampled heights' under its first's
		CHECK(mosts.size() >= 3);
		CHECK(mosts.back() < 0.25 * mosts.front());
		CHECK(rates[rates.size() / 2] < rates.front());
		// faded, not cut: its bend at its reach's last half width under a fiftieth of its most
		CHECK(mosts.back() < 0.02 * mosts.front());
	}
	// what a person at the bench sees: its height the same at every zoom (to a half width), and no more than a hand's
	// span over its flame
	CHECK(std::abs(cm[0] - cm[1]) < 1.0);
	CHECK(cm[0] < 20.0);
}

TEST_CASE("shimmer: a smooth turn of the valve is a smooth change of the bend, with no snap at the ladder's rungs (R-LIQ-8's row) (Stage 319)") {
	lab::OpticsFrames frames(0, 0, 1, 1);
	std::vector<double> steps;
	double was = -1.0, most = 0.0;
	const double lo = 0.2, hi = 1.0;
	for (int i = 0; i <= 160; ++i) {
		const Flame f = flame_at("bunsen", lo + (hi - lo) * i / 160.0, 200.0f, 390.0f);
		lab::OpticsScene scene = scene_of(f);
		scene.phase = -1.0f;
		const double now = bends(frames, scene, f, 150.0, 1.0).sum;
		most = std::max(most, now);
		if (was >= 0.0) {
			steps.push_back(std::abs(now - was));
		}
		was = now;
	}
	std::vector<double> sorted = steps;
	std::sort(sorted.begin(), sorted.end());
	MESSAGE("its bend summed over the screen, over the valve: biggest step " << sorted.back() / most << " of its most, median " << sorted[sorted.size() / 2] / most);
	CHECK(sorted.back() <= 0.02 * most);
	CHECK(sorted.back() <= 6.0 * sorted[sorted.size() / 2]);
}

TEST_CASE("shimmer: the wall seen past a flame is moved by its bend, the wall seen through it too; an instrument reads the mean, none of it; and none of it is state (Stage 319)") {
	const Flame f = flame_at("bunsen", 1.0, 200.0f, 390.0f, 4.0); // (at 4x: the wall's stripes moved by most of a pixel)
	const Flame none = flame_at("bunsen", 1.0, 200.0f, 390.0f, 4.0, false);
	const float size = 400.0f;
	lab::OpticsScene with = scene_of(f, 4.0, size, 3.0f), without = scene_of(none, 4.0, size, 3.0f);
	with.phase = without.phase = 2.5f;
	const int x0 = static_cast<int>(f.x - f.w), w = static_cast<int>(3.0f * f.w), y0 = 0, h = static_cast<int>(f.y + f.h);
	lab::OpticsFrames a(x0, y0, w, h), b(x0, y0, w, h);
	for (int k = 0; k < 4; ++k) {
		a.frame(with);
		b.frame(without);
	}
	int moved_bare = 0, moved_flame = 0, apart_colour = 0;
	double most = 0.0;
	for (int y = y0; y < y0 + h; y += 2) {
		for (int x = x0; x < x0 + w; ++x) {
			double p[4], q[4], c[3], d[3];
			a.shown(with, x, y, p);
			b.shown(without, x, y, q);
			const double apart = std::max({ std::abs(p[0] - q[0]), std::abs(p[1] - q[1]), std::abs(p[2] - q[2]) });
			most = std::max(most, apart);
			const bool in_box = x >= f.x && x < f.x + f.w && y >= f.y;
			if (apart > 0.02) {
				(in_box ? moved_flame : moved_bare) += 1;
			}
			// what an instrument reads: the mean, the same with its shimmer or without
			a.colour(with, x, y, c);
			b.colour(without, x, y, d);
			apart_colour += (c[0] != d[0] || c[1] != d[1] || c[2] != d[2]) ? 1 : 0;
		}
	}
	MESSAGE("at 4x over a striped wall: " << moved_bare << " bare pixels and " << moved_flame << " through its flame moved by more than 0.02; the most " << most);
	CHECK(moved_bare > 0);
	CHECK(moved_flame > 0);
	CHECK(apart_colour == 0);
}

TEST_CASE("shimmer: in the game's own scene the wall over a flame's box moves with its plume: the wall's rows read over a bent pixel's box, so a bend under half a pixel moves a line across them (Stage 319)") {
	// (data/plays/shimmer.json: a Bunsen wide open at the screen's 4x, its plume over it in view)
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/shimmer.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "8x"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	REQUIRE(play.mark() == "8x");
	const lab::OpticsScene scene = ui->optics();
	namespace L = lab::optics_layout;
	const int body = static_cast<int>(scene.table[static_cast<size_t>(L::SHIMMER_VEC) * 4] + 0.5f) - 1;
	REQUIRE(body >= 0);
	const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
	// over its box: its plume, as wide as its box and more, up to 150 px over it
	const int x0 = static_cast<int>(rect[0] - rect[2]), w = static_cast<int>(3.0f * rect[2]), y0 = std::max(0, static_cast<int>(rect[1]) - 150), h = static_cast<int>(rect[1]) - y0;
	REQUIRE(h > 40);
	lab::OpticsScene a = scene, b = scene, none = scene;
	a.phase = 4.0f;
	b.phase = 4.05f;
	none.phase = 4.0f;
	none.table[static_cast<size_t>(L::SHIMMER_VEC) * 4] = 0.0f; // (no flame shimmers)
	lab::OpticsFrames fa(x0, y0, w, h), fb(x0, y0, w, h), fn(x0, y0, w, h);
	for (int k = 0; k < 4; ++k) {
		fa.frame(a);
		fb.frame(b);
		fn.frame(none);
	}
	int moving = 0, bent = 0;
	for (int y = y0; y < y0 + h; ++y) {
		for (int x = x0; x < x0 + w; ++x) {
			double p[4], q[4], n[4];
			fa.shown(a, x, y, p);
			fb.shown(b, x, y, q);
			fn.shown(none, x, y, n);
			moving += std::max({ std::abs(p[0] - q[0]), std::abs(p[1] - q[1]), std::abs(p[2] - q[2]) }) > 1.0 / 255.0 ? 1 : 0;
			bent += std::max({ std::abs(p[0] - n[0]), std::abs(p[1] - n[1]), std::abs(p[2] - n[2]) }) > 1.0 / 255.0 ? 1 : 0;
		}
	}
	MESSAGE("over its box (" << w << " x " << h << " px): " << moving << " pixels moved a level or more in 0.05 s, " << bent << " apart from the wall unbent");
	CHECK(moving > 20);
	CHECK(bent > 20);
}
