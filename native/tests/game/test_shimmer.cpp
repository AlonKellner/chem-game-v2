// Heat shimmer (GAME_SPEC §12.5 Heat shimmer, Stage 319; the roadmap's T-LIQ-10, R-LIQ-11): what is seen past a flame's
// hot gas is bent by it (Gladstone and Dale's: air's index as its density), at its true size, a closed form of the
// frame's time drawn as a pixel is shown, never state: an instrument reads none of it.
#include "chem/builtin_ids.hpp"
#include "lab/flame.hpp"
#include "lab/flame_field.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/plume.hpp"
#include "lab/shimmer.hpp"
#include "lab/tables.hpp"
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
// a burner's heat as the lab gives it: a Bunsen's its gas burnt (less its light and the vessel's); a spirit burner's its
// wick's ethanol at `param` of its rate burnt to steam, less its light (the lab's radiant fraction, 0.22)
lab::shimmer::Heat heat_of(const char *kind, double param, double vessel_w = 0.0) {
	const chem::SpeciesTable &t = lab::builtin_table();
	if (std::string(kind) == "bunsen") {
		return lab::shimmer::bunsen_heat(param, t, vessel_w);
	}
	const double j_mol = -(2.0 * t.species(chem::builtin::carbon_dioxide).hf + 3.0 * t.species(chem::builtin::steam).hf - t.species(chem::builtin::ethanol).hf - 3.0 * t.species(chem::builtin::oxygen).hf);
	const double released = lab::flame::wick_kg_s(lab::flame::spirit()) * param / 0.04607 * j_mol;
	return lab::shimmer::Heat{ released, std::max(released * (1.0 - 0.22) - vessel_w, 0.0), 2.0 * lab::flame::spirit().wick_radius, 0.0 };
}

Flame flame_at(const char *kind, double param, float cx, float base, double zoom = 1.0, bool shimmers = true, double gap_m = 0.0, double vessel_radius_m = 0.0, double vessel_w = 0.0) {
	Flame f;
	f.field = ff::at(*ff::kind(kind), param, gap_m);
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
		lab::shimmer::Heat heat = heat_of(kind, param, vessel_w);
		heat.vessel_radius_m = gap_m > 0.0 ? vessel_radius_m : 0.0;
		b.shimmer = lab::shimmer::of(f.field, look, 293.15, heat).slots();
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
	frames.bend(scene, f.x + 0.5 * f.w, f.y + 1.1 * f.h + 3.0, bend);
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
	REQUIRE(scene.table[static_cast<size_t>(L::SHIMMER_VEC) * 4] >= 1.0f);
	const float *rect = &scene.table[static_cast<size_t>(L::SOURCE_BASE + L::S_RECT) * 4]; // (its first source: the flame's)
	// over its box: its plume, as wide as its box and more, up to 150 px over it
	const int x0 = static_cast<int>(rect[0] - rect[2]), w = static_cast<int>(3.0f * rect[2]), y0 = std::max(0, static_cast<int>(rect[1]) - 150), h = static_cast<int>(rect[1]) - y0;
	REQUIRE(h > 40);
	lab::OpticsScene a = scene, b = scene, none = scene;
	a.phase = 4.0f;
	b.phase = 4.05f;
	none.phase = 4.0f;
	none.table[static_cast<size_t>(L::SHIMMER_VEC) * 4] = 0.0f; // (no source shimmers)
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

TEST_CASE("measured: a Bunsen's heat is its gas burnt: methane's lower heating value from the table's products and NIST's methane (802 kJ/mol), a laboratory burner's kilowatt or so wide open, less what it radiates (NIST TN 1926's 10 to 14 % for a methane flame with no air, a few per cent premixed) and what its vessel takes (Stage 319)") {
	const chem::SpeciesTable &t = lab::builtin_table();
	const double lhv = -(t.species(chem::builtin::carbon_dioxide).hf + 2.0 * t.species(chem::builtin::steam).hf - t.species(chem::builtin::methane).hf);
	MESSAGE("methane's lower heating value " << lhv / 1000.0 << " kJ/mol");
	CHECK(lhv == testing_support::within(802.3e3, 1e-12, 1.5e3)); // (to 1.5 kJ/mol: Stage 1440, its share and margin had changed places)
	// (its valve turns its gas and its air together: at 0 it is off; turned down, less gas with less air, lazier and
	// brighter, its light's share toward a diffusion flame's)
	const lab::shimmer::Heat open = lab::shimmer::bunsen_heat(1.0, t, 0.0), low = lab::shimmer::bunsen_heat(0.2, t, 0.0), off = lab::shimmer::bunsen_heat(0.0, t, 0.0), taken = lab::shimmer::bunsen_heat(1.0, t, 300.0);
	MESSAGE("wide open: " << open.released_w << " W released, " << open.plume_w << " W to its plume; at 0.2: " << low.released_w << ", " << low.plume_w << "; under a vessel taking 300 W: " << taken.plume_w);
	CHECK(open.released_w > 500.0);
	CHECK(open.released_w < 2000.0);
	CHECK(low.released_w < open.released_w);
	CHECK(low.released_w > 0.0);
	const lab::shimmer::Constants &c = lab::shimmer::constants();
	CHECK(open.plume_w == doctest::Approx(open.released_w * (1.0 - c.radiant_premixed)).epsilon(1e-9));
	CHECK(low.plume_w == doctest::Approx(low.released_w * (1.0 - (c.radiant_diffusion + 0.2 * (c.radiant_premixed - c.radiant_diffusion)))).epsilon(1e-9));
	CHECK(off.released_w == 0.0);
	CHECK(off.plume_w == 0.0);
	CHECK(taken.plume_w == doctest::Approx(open.plume_w - 300.0).epsilon(1e-9));
	CHECK(lab::shimmer::bunsen_heat(1.0, t, 1e6).plume_w == 0.0);
}

namespace {

// a flame's plume's heat flux (W) at `up` px over its box, read back from what it bends: its column across, -1 / k the
// bend's sum from far to its left (k its pixels of bend a metre of column a pixel: the shader's), times the room's
// heat a unit of delta and its centreline's speed there, over 1 + lambda^2 (lab/plume.hpp's Gaussian profiles)
double flux_read(const lab::OpticsFrames &frames, const lab::OpticsScene &scene, const Flame &f, double zoom, double up) {
	const auto &sh = f.bodies[0].shimmer;
	const double hw_m = sh[1], hw_px = 0.5 * f.w, px_m = hw_px / hw_m;
	const double k = lab::shimmer::refractivity(293.15) * px_m * WALL_PX * zoom;
	const double y = f.y - up, step = 0.25;
	const double over = (f.y + f.h * (1.0 - sh[8]) - y) / hw_px; // (half widths over where its plume begins)
	const double s = (sh[2] + over) / sh[2];
	const double speed_m_s = sh[3] * std::pow(s, -1.0 / 3.0) * hw_m;
	const double wide = 6.0 * sh[6] * s * hw_px + 4.0;
	double column = 0.0, area = 0.0, b[2];
	for (double x = f.x + hw_px - wide; x < f.x + hw_px + wide; x += step) {
		frames.bend(scene, x, y, b);
		column -= b[0] * step / k;
		area += column * step / px_m;
	}
	const lab::plume::Constants &c = lab::plume::constants();
	const double lambda = 1.0 / c.ratio, rho = 101325.0 / (c.r_air * 293.15);
	return rho * c.cp * 293.15 * speed_m_s * area / (1.0 + lambda * lambda);
}

} // namespace

TEST_CASE("shimmer: its plume carries the heat its flame gives the air, no more: read back from what it bends, its heat flux the same at every height over its box (lab/plume.hpp's energy), under a vessel what it does not take; so its contrast falls as it spreads (Stage 319)") {
	lab::OpticsFrames frames(0, 0, 1, 1);
	const double zoom = 4.0;
	struct Case {
		const char *name, *kind;
		double param, gap_m, radius_m, vessel_w;
	};
	for (const Case &k : { Case{ "a Bunsen wide open", "bunsen", 1.0, 0.0, 0.0, 0.0 }, Case{ "a Bunsen at 0.3", "bunsen", 0.3, 0.0, 0.0, 0.0 }, Case{ "a spirit burner", "spirit", 1.0, 0.0, 0.0, 0.0 }, Case{ "a Bunsen under a beaker taking 300 W", "bunsen", 1.0, 0.03, 0.035, 300.0 } }) {
		const Flame f = flame_at(k.kind, k.param, 2000.0f, 3800.0f, zoom, true, k.gap_m, k.radius_m, k.vessel_w);
		lab::OpticsScene scene = scene_of(f, zoom, 4000.0f);
		scene.phase = -1.0f; // (its mean)
		const double want = heat_of(k.kind, k.param, k.vessel_w).plume_w;
		const double reach_px = f.bodies[0].shimmer[7] * 0.5 * f.w;
		REQUIRE(reach_px > 50.0);
		std::vector<double> read;
		for (const double share : { 0.1, 0.3, 0.6 }) {
			read.push_back(flux_read(frames, scene, f, zoom, std::min(share * reach_px, 3000.0)));
		}
		MESSAGE(std::string(k.name) << ": " << want << " W to its plume; read back at a tenth, three tenths, six of its reach (" << reach_px / (PX_M * zoom) << " m): " << read[0] << ", " << read[1] << ", " << read[2] << " W");
		for (const double r : read) {
			CHECK(r == doctest::Approx(want).epsilon(0.04));
		}
	}
}

TEST_CASE("shimmer: its plume's bend falls as it rises and spreads, to nothing at its reach; it stands upright with no sway (its time's mean its mean, either side its mirror); and the frame's time and its zoom move it as they move a flame (Stage 319)") {
	lab::OpticsFrames frames(0, 0, 1, 1);
	const Flame f = flame_at("bunsen", 1.0, 1000.0f, 1900.0f, 4.0);
	lab::OpticsScene scene = scene_of(f, 4.0, 2000.0f);
	scene.phase = -1.0f;
	const double hw_px = 0.5 * f.w, axis = f.x + hw_px;
	const double reach_px = f.bodies[0].shimmer[7] * hw_px;
	// its law begins no hotter than its hottest (Heskestad's 900 K over the room): nearer its flame is its own field
	for (const double v : { 0.2, 0.5, 1.0 }) {
		const Flame g = flame_at("bunsen", v, 1000.0f, 1900.0f, 4.0);
		CHECK(g.bodies[0].shimmer[5] <= lab::plume::constants().most_k / 293.15 * (1.0 + 1e-9));
		CHECK(g.bodies[0].shimmer[8] <= 1.0);
	}
	// the most bend across at heights over its box: falling
	std::vector<double> mosts;
	double b[2], c[2];
	for (const double up : { 5.0, 40.0, 160.0, 640.0 }) {
		double most = 0.0;
		for (double x = axis - 20.0 * hw_px; x < axis + 20.0 * hw_px; x += 0.5) {
			frames.bend(scene, x, f.y - up, b);
			most = std::max(most, length(b));
		}
		mosts.push_back(most);
	}
	MESSAGE("its most bend at 5, 40, 160, 640 px over its box (4x): " << mosts[0] << ", " << mosts[1] << ", " << mosts[2] << ", " << mosts[3] << "; its reach " << reach_px << " px");
	for (size_t i = 1; i < mosts.size(); ++i) {
		CHECK(mosts[i] < mosts[i - 1]);
	}
	frames.bend(scene, axis + 3.0, f.y - reach_px - 2.0, b);
	CHECK(length(b) == 0.0);
	// either side its mirror
	for (const double up : { 20.0, 200.0 }) {
		for (const double d : { 1.5, 4.0, 9.0 }) {
			frames.bend(scene, axis + d * hw_px, f.y - up, b);
			frames.bend(scene, axis - d * hw_px, f.y - up, c);
			CHECK(b[0] == testing_support::within(-c[0], 1e-3, 1e-9)); // (Stage 1440: a thousandth, not a thousandth of the bend in px)
			CHECK(b[1] == testing_support::within(c[1], 1e-3, 1e-9));
		}
	}
	// its time's mean its mean: no sway, no lean (over 64 s in steps of an irrational part of a second)
	const double x = axis + 1.2 * hw_px, y = f.y - 60.0;
	frames.bend(scene, x, y, b);
	double sum = 0.0;
	const int n = 4000;
	for (int i = 0; i < n; ++i) {
		scene.phase = static_cast<float>(std::fmod(i * 0.0161803398875 * 997.0, 64.0));
		frames.bend(scene, x, y, c);
		sum += c[0];
	}
	MESSAGE("at 1.2 of its half width aside, 60 px over its box: its mean bend " << b[0] << " px, its time's mean " << sum / n);
	CHECK(sum / n == doctest::Approx(b[0]).epsilon(0.1));
}

TEST_CASE("shimmer: its gas is turbulent from where its light ends, within its box as over it, and moves at a person's frame rate (a frame of 1/60 s averages its fastest waves, not its slower ones); under its tip it stands still (Stage 319)") {
	lab::OpticsFrames frames(0, 0, 1, 1);
	const Flame f = flame_at("bunsen", 1.0, 1000.0f, 1900.0f, 4.0);
	lab::OpticsScene scene = scene_of(f, 4.0, 2000.0f);
	scene.phase_span = 1.0f / 60.0f;
	const auto &sh = f.bodies[0].shimmer;
	const double hw = 0.5 * f.w, axis = f.x + hw;
	REQUIRE(sh[10] < sh[8]); // (its tip under where its plume's law begins)
	// at a share of its box's height: its mean bend's most across, and its flicker's (its rms over time)
	const auto at = [&](double share, double &mean, double &flicker) {
		mean = flicker = 0.0;
		const double y = f.y + f.h * (1.0 - share);
		for (double d = 0.2; d < 6.0; d += 0.2) {
			double s = 0.0, s2 = 0.0, b[2];
			const int n = 240;
			for (int i = 0; i < n; ++i) {
				scene.phase = static_cast<float>(3.0 + i * 0.0137);
				frames.bend(scene, axis + d * hw, y, b);
				s += b[0];
				s2 += b[0] * b[0];
			}
			const double m = s / n;
			mean = std::max(mean, std::abs(m));
			flicker = std::max(flicker, std::sqrt(std::max(s2 / n - m * m, 0.0)));
		}
	};
	double mean = 0.0, flicker = 0.0;
	at(0.5 * sh[10], mean, flicker);
	MESSAGE("under its tip (" << 0.5 * sh[10] << " of its box): its mean bend " << mean << " px, its flicker " << flicker << " px");
	CHECK(flicker < 1e-6);
	for (const double share : { sh[10] + 0.15, 0.5 * (sh[10] + sh[8]) + 0.05, 1.0, 1.5 }) {
		at(share, mean, flicker);
		MESSAGE("at " << share << " of its box (its tip " << sh[10] << ", its plume's law from " << sh[8] << "): its mean bend " << mean << " px at 4x, its flicker " << flicker << " px");
		CHECK(flicker > 0.05);
		CHECK(flicker < mean + 0.1);
	}
}

TEST_CASE("shimmer: no tear, no step: each pixel reads the wall over where its box is seen past the shimmer, its edges its neighbours' (so the boxes tile the wall: none of its light missed or seen twice), and the bend changes smoothly from pixel to pixel, its flame's gas handed to its plume over a quarter of its box at least whatever its heat (a Bunsen all but shut, the user's), under a vessel too, still or moving (Stage 319)") {
	lab::OpticsFrames frames(0, 0, 1, 1);
	struct Case {
		const char *name, *kind;
		double param, gap_m, radius_m, vessel_w;
	};
	double worst = 0.0, apart = 0.0, least = 1e9, most_side = 0.0, free_side = 0.0, free_least = 1e9;
	for (const Case &k : { Case{ "a Bunsen all but shut (0.03)", "bunsen", 0.03, 0.0, 0.0, 0.0 }, Case{ "a Bunsen at 0.2", "bunsen", 0.2, 0.0, 0.0, 0.0 }, Case{ "a Bunsen at 0.5", "bunsen", 0.5, 0.0, 0.0, 0.0 }, Case{ "a Bunsen wide open", "bunsen", 1.0, 0.0, 0.0, 0.0 }, Case{ "a spirit burner", "spirit", 1.0, 0.0, 0.0, 0.0 }, Case{ "a Bunsen under a beaker", "bunsen", 1.0, 0.06, 0.035, 300.0 }, Case{ "a Bunsen under a beaker at the bench gap", "bunsen", 1.0, 0.05445, 0.035, 300.0 }, Case{ "a Bunsen under a beaker coming down", "bunsen", 1.0, 0.15, 0.035, 300.0 } }) {
		const double zoom = 7.0;
		double case_side = 0.0, case_least = 1e9;
		const Flame f = flame_at(k.kind, k.param, 1500.0f, 2900.0f, zoom, true, k.gap_m, k.radius_m, k.vessel_w);
		lab::OpticsScene scene = scene_of(f, zoom, 3000.0f);
		const double hw = 0.5 * f.w, cx = f.x + hw;
		for (const float phase : { -1.0f, 4.0f }) {
			scene.phase = phase;
			scene.phase_span = phase < 0.0f ? 0.0f : 1.0f / 60.0f;
			// from under its box to three of its heights over it: the bend's change from a pixel to the next, across and up;
			// each pixel's box seen against its neighbours'
			double most = 0.0, step = 0.0, step_u = 0.0, step_up = 0.0;
			std::vector<std::array<double, 2>> was;
			std::vector<std::array<double, 4>> was_box;
			for (double y = f.y + 1.15 * f.h; y > f.y - 3.0 * f.h; y -= 1.0) {
				std::vector<std::array<double, 2>> row;
				std::vector<std::array<double, 4>> row_box;
				for (double x = cx - 8.0 * hw; x <= cx + 8.0 * hw; x += 1.0) {
					double b[2], r[4];
					frames.bend(scene, x, y, b);
					frames.seen_box(scene, x, y, 1.0, r);
					most = std::max(most, std::hypot(b[0], b[1]));
					const double aside = row.empty() ? 0.0 : std::hypot(b[0] - row.back()[0], b[1] - row.back()[1]);
					const double under = was.empty() ? 0.0 : std::hypot(b[0] - was[row.size()][0], b[1] - was[row.size()][1]);
					if (std::max(aside, under) > step) {
						step = std::max(aside, under);
						step_u = (x - cx) / hw;
						step_up = (f.y + f.h - y) / f.h;
					}
					// its left edge its left neighbour's right, its lower (larger y) edge the row under's upper
					if (!row_box.empty()) {
						apart = std::max(apart, std::abs(r[0] - row_box.back()[1]));
					}
					if (!was_box.empty()) {
						apart = std::max(apart, std::abs(r[3] - was_box[row_box.size()][2]));
					}
					least = std::min({ least, r[1] - r[0], r[3] - r[2] });
					most_side = std::max({ most_side, r[1] - r[0], r[3] - r[2] });
					case_side = std::max({ case_side, r[1] - r[0], r[3] - r[2] });
					case_least = std::min({ case_least, r[1] - r[0], r[3] - r[2] });
					row.push_back({ b[0], b[1] });
					row_box.push_back({ r[0], r[1], r[2], r[3] });
				}
				was = row;
				was_box = row_box;
			}
			MESSAGE((std::string(k.name) + (phase < 0.0f ? ", still" : ", moving")) << ": its most bend " << most << " px at 7x, its most change from a pixel to the next " << step << " px (at " << step_u << " of its half width aside, " << step_up << " of its box's height up)");
			// (Stage 648) under a vessel at the bench's gap, its hot gas a layer 2-3 mm thick turned along the bottom (its
			// column 0.041, 0.089, 0.081 of the hot channel's scale over its last three rows, solved as drawn) and seen
			// across it: a lens there, the bend changing up to 1.9 px a pixel at 7x (a pixel seeing up to 3 px of the wall,
			// and past the lens's focus a sliver of it seen turned over, which the wall's read takes by its span; at 1x a
			// fifth of that), its boxes tiling the wall still. Free, and anywhere else, as before
			const bool under = k.gap_m > 0.0 && k.gap_m < 0.1;
			worst = std::max(worst, step);
			CHECK(step < (under ? 2.1 : 0.6));
			CHECK(step < (under ? 0.4 : 0.5) * most + 0.02);
			if (!under) {
				free_side = std::max(free_side, case_side);
				free_least = std::min(free_least, case_least);
			}
		}
	}
	MESSAGE("every case: the bend's most change from a pixel to the next " << worst << " px; a pixel's box seen from " << least << " to " << most_side << " px a side (" << free_side << " under no vessel); its edges and its neighbours' apart by at most " << apart << " px");
	CHECK(apart < 1e-3); // (the pass's single precision at some 1500 px)
	CHECK(free_least > 0.3);
	CHECK(least > -0.2); // (under the vessel's lens, past its focus: a sliver seen turned over, less than a fifth of a pixel)
	CHECK(free_side < 1.7);
	CHECK(most_side < 3.3);
}

TEST_CASE("shimmer: a flame's shimmer is in no tag a kept beam is held to: as the heat its vessel takes moves its plume at every step, what is seen through the vessel over it is not traced again (the user's speckle on a flask's sides) (Stage 319)") {
	// (data/plays/shimmer_vessel.json: a Bunsen wide open under a beaker of water warming, its plume carrying what the beaker
	// does not take)
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/shimmer_vessel.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "8x"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	REQUIRE(play.mark() == "8x");
	namespace L = lab::optics_layout;
	const lab::OpticsScene a = ui->optics();
	for (int i = 0; i < 240; ++i) {
		ui->frame(1.0 / 120.0);
	}
	const lab::OpticsScene b = ui->optics();
	REQUIRE(a.table[static_cast<size_t>(L::SHIMMER_VEC) * 4] >= 1.0f);
	const int source = L::SOURCE_BASE; // (its first source: the flame's, on its first body)
	const int body = static_cast<int>(a.table[static_cast<size_t>(source + L::S_WHERE) * 4] + 0.5f) - 1;
	REQUIRE(body >= 0);
	const auto vec = [&](const lab::OpticsScene &s, int v, int c) { return s.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + v) * 4 + static_cast<size_t>(c)]; };
	// (Stage 616: its plume merged into the beaker's, the next source's, once the beaker is warm: either moves)
	bool moved = false;
	const int sources = static_cast<int>(a.table[static_cast<size_t>(L::SHIMMER_VEC) * 4] + 0.5f);
	for (int k = 0; k < sources; ++k) {
		const int at = source + k * L::SOURCE_VECS;
		for (int c = 0; c < 4; ++c) {
			moved = moved || a.table[static_cast<size_t>(at + L::S_PLUME) * 4 + c] != b.table[static_cast<size_t>(at + L::S_PLUME) * 4 + c] || a.table[static_cast<size_t>(at + L::S_MORE) * 4 + c] != b.table[static_cast<size_t>(at + L::S_MORE) * 4 + c];
		}
	}
	CHECK_MESSAGE(moved, "its plume as it was two seconds before: the check holds nothing");
	CHECK(vec(a, L::BUBBLES_DRAWN, 3) == vec(b, L::BUBBLES_DRAWN, 3)); // (its light's tag, Stage 281)
	CHECK(a.lies[static_cast<size_t>(body) * L::SHAPE_BLOCK * 4 + 28] == b.lies[static_cast<size_t>(body) * L::SHAPE_BLOCK * 4 + 28]); // (its shape's)
}
