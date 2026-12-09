// GAME_SPEC §11 Steam over a mouth (Stage 369): a plume, the fog on its mixing line, the cloud a mouth sends out
#include "chem/builtin_ids.hpp"
#include "lab/cloud.hpp"
#include "lab/colour.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace {

namespace cl = lab::cloud;
namespace ff = lab::flame_field;

const lab::ItemView *find(const lab::LabView &view, const std::string &id) {
	for (const lab::ItemView &v : view.items) {
		if (v.id == id) {
			return &v;
		}
	}
	return nullptr;
}

// water's vapour as the lab sends it (the built-in table's evaporation)
cl::Vapour water(double mol_s, double x_mouth, double x_room) {
	const chem::SpeciesTable &t = lab::table_of(nullptr);
	const chem::SpeciesDef &l = t.species(chem::builtin::water), &g = t.species(chem::builtin::steam);
	cl::Vapour v;
	v.mol_s = mol_s;
	v.x_mouth = x_mouth;
	v.x_room = x_room;
	v.dh = g.hf - l.hf;
	v.ds = g.s0 - l.s0;
	v.dcp = g.cp - l.cp;
	v.molar_kg = static_cast<double>(t.molar_mass_ug(chem::builtin::steam)) * 1e-9;
	v.liquid_kg_m3 = v.molar_kg / l.molar_volume;
	return v;
}

// a 250 mL beaker's boil as the lab sends it out (test_steam_cloud's lab: 128 mg/s of steam at 100 C, its mouth 3.5
// cm across its radius, the room at 20 C and 45 % RH), at `share` of its steam
cl::Source boil(double share = 1.0, double mouth_c = 100.0, double room_x = 0.0104, double mouth_m = 0.0352) {
	cl::Source s;
	s.mouth_m = mouth_m;
	s.mouth_k = mouth_c + 273.15;
	s.room_k = 293.15;
	s.pressure_pa = 101325.0;
	const double mol_s = 0.0071 * share;
	const double x_mouth = std::min(cl::Vapour(water(0, 0, 0)).saturation_pa(s.mouth_k) / s.pressure_pa, 0.99);
	s.vapours = { water(mol_s, x_mouth, room_x) };
	s.sensible_w = mol_s * 33.6 * (s.mouth_k - s.room_k);
	s.light_kg_s = mol_s * (0.02897 - 0.018015);
	return s;
}

// a cloud's optical depth at a place (m across from its axis, m over its mouth) at a phase (cycles; under nought its
// mean), as the pass reads it: its grid across its whole width, its rows at the square root of the height's share
double depth_at(const cl::Cloud &c, double x, double z, double cycles = -1.0) {
	const ff::Field &f = c.field;
	if (f.height_m <= 0.0 || std::fabs(x) > f.half_width_m || z < 0.0 || z > f.height_m) {
		return 0.0;
	}
	const ff::Field shown = cycles >= 0.0 ? f.at_phase(cycles, 0.0) : f;
	const double fx = std::clamp((x / f.half_width_m * 0.5 + 0.5) * ff::GRID_X - 0.5, 0.0, ff::GRID_X - 1.0);
	const double fz = std::clamp(std::sqrt(z / f.height_m) * ff::GRID_Z - 0.5, 0.0, ff::GRID_Z - 1.0);
	const int i = std::min(static_cast<int>(fx), ff::GRID_X - 2), j = std::min(static_cast<int>(fz), ff::GRID_Z - 2);
	const double ax = fx - i, az = fz - j;
	const auto at = [&](int a, int b) { return static_cast<double>(shown.at(a, b, ff::INNER)); };
	return std::max((1 - ax) * ((1 - az) * at(i, j) + az * at(i, j + 1)) + ax * ((1 - az) * at(i + 1, j) + az * at(i + 1, j + 1)), 0.0);
}

// the most any place's haze (1 - e^-depth) moves between two clouds, over a grid 0.8 m wide and 1 m high
// a cloud as drawn at a phase (cycles; under nought: its mean)
cl::Cloud shown_at(const cl::Cloud &c, double cycles) {
	cl::Cloud o = c;
	if (cycles >= 0.0 && c.field.height_m > 0.0) {
		o.field = c.field.at_phase(cycles, 0.0);
		o.field.height_m = c.field.height_m;
		o.field.half_width_m = c.field.half_width_m;
	}
	return o;
}

// the most any place's haze (1 - e^-depth) moves between two clouds, over a grid 0.8 m wide and 1 m high
double haze_step(const cl::Cloud &a_mean, const cl::Cloud &b_mean, double cycles = -1.0) {
	const cl::Cloud a = shown_at(a_mean, cycles), b = shown_at(b_mean, cycles);
	double most = 0.0;
	for (int k = 0; k < 40; ++k) {
		for (int j = 0; j < 60; ++j) {
			const double x = (k + 0.5) / 40.0 * 0.8 - 0.4, z = (j + 0.5) / 60.0;
			const double d = std::fabs(std::exp(-depth_at(a, x, z)) - std::exp(-depth_at(b, x, z)));
			if (d > most && std::getenv("STEAM_WHY") != nullptr) {
				MESSAGE("  most at x " << x << " z " << z << ": depth " << depth_at(a, x, z) << " -> " << depth_at(b, x, z));
			}
			most = std::max(most, d);
		}
	}
	return most;
}

lab::CieLab lab_of(const double rgb[3]) {
	return lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
		0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
}

// a cloud over a beaker's mouth in a room of its own, a dark board behind its left half, as the screen makes its body
// (ui_compose.cpp's cloud_bodies): `px_m` pixels a metre, its mouth's middle at (cx, top)
struct Scene {
	cl::Cloud cloud;
	lab::OpticsScene scene;
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
};
Scene scene_of(const cl::Source &src, float px_m, float cx, float top, float room_w, float room_h) {
	Scene s;
	s.cloud = cl::make(src, 11);
	lab::OpticsRoom room;
	room.w = room_w;
	room.h = room_h;
	room.bench = 0.92;
	room.elsewhere = 0.02;
	std::vector<lab::OpticsBody> bodies;
	lab::OpticsBody board;
	board.shape = lab::OpticsBody::Slab;
	board.w = cx;
	board.h = top - 20.0f;
	board.size = 2.0f;
	board.surface = "lcd_black";
	board.id = 1;
	bodies.push_back(board);
	s.w = 2.0f * static_cast<float>(s.cloud.field.half_width_m) * px_m;
	s.h = static_cast<float>(s.cloud.field.height_m) * px_m;
	s.x = cx - 0.5f * s.w;
	s.y = top - s.h;
	lab::OpticsBody b;
	b.shape = lab::OpticsBody::Cone;
	b.x = s.x;
	b.y = s.y;
	b.w = s.w;
	b.h = s.h;
	b.id = 2;
	b.field = &s.cloud.field.grid;
	b.field_hash = 7;
	b.field_channel = ff::INNER;
	b.field_lwir = -1;
	b.field_scale = 1.0;
	b.field_wave = &s.cloud.field.wave;
	b.field_hz = s.cloud.hz;
	b.field_weights = { 1.0f, 0.0f, 0.0f, 0.0f };
	b.field_cloud = true;
	b.scatter = "fog";
	bodies.push_back(b);
	lab::optics_compose(s.scene, room, bodies);
	return s;
}

} // namespace

TEST_CASE("steam: a plume's width grows as 6 alpha / 5, its volume a second as z^(5/3) and its speed as z^(-1/3): Morton, Taylor and Turner's equations integrated from the closed forms agree with them, and the rise's time is its speed's integral (Stage 369)") {
	cl::Plume p;
	p.radius_m = 0.035;
	p.buoyancy = 1.3e-3;
	constexpr double PI = 3.14159265358979323846;
	// dQ/dz = 2 alpha sqrt(pi) sqrt(M), dM/dz = F Q / M (top-hat, Q = pi b^2 w, M = pi b^2 w^2), from z = 0.05 to 1 m
	double z = 0.05, q = p.flow_at(z), m = q * p.speed_at(z), rise = 0.0;
	const double dz = 1e-4;
	const auto dq = [&](double mm) { return 2.0 * cl::ALPHA * std::sqrt(PI) * std::sqrt(mm); };
	const auto dm = [&](double qq, double mm) { return p.buoyancy * qq / mm; };
	while (z < 1.0 - 1e-12) {
		const double k1q = dq(m), k1m = dm(q, m);
		const double k2q = dq(m + 0.5 * dz * k1m), k2m = dm(q + 0.5 * dz * k1q, m + 0.5 * dz * k1m);
		const double k3q = dq(m + 0.5 * dz * k2m), k3m = dm(q + 0.5 * dz * k2q, m + 0.5 * dz * k2m);
		const double k4q = dq(m + dz * k3m), k4m = dm(q + dz * k3q, m + dz * k3m);
		rise += dz * (1.0 / p.axis_speed_at(z) + 4.0 / p.axis_speed_at(z + 0.5 * dz) + 1.0 / p.axis_speed_at(z + dz)) / 6.0;
		q += dz * (k1q + 2 * k2q + 2 * k3q + k4q) / 6.0;
		m += dz * (k1m + 2 * k2m + 2 * k3m + k4m) / 6.0;
		z += dz;
	}
	CHECK(q == doctest::Approx(p.flow_at(1.0)).epsilon(1e-6));
	CHECK(m / q == doctest::Approx(p.speed_at(1.0)).epsilon(1e-6));
	CHECK(p.radius_at(1.0) - p.radius_at(0.0) == doctest::Approx(6.0 * cl::ALPHA / 5.0));
	CHECK(p.radius_at(0.0) == doctest::Approx(p.radius_m)); // (as wide as its mouth there)
	CHECK(p.rise_s(1.0) - p.rise_s(0.05) == doctest::Approx(rise).epsilon(1e-6));
	MESSAGE("F " << p.buoyancy << ": at 1 m " << p.flow_at(1.0) * 1000 << " L/s, the axis " << p.axis_speed_at(1.0) << " m/s, risen in " << p.rise_s(1.0) << " s");
}

TEST_CASE("steam: the fog on a mixing line: a boil's steam in the room's air at 20 C and 45 % RH condenses only past a share of a percent or two, its own heat holding some back; the room's air alone, and a mouth's gas under saturation, make none (Stage 369)") {
	const cl::Source s = boil();
	// the room's water at its saturation: the table's (IAPWS 2339 Pa at 20 C)
	CHECK(s.vapours[0].saturation_pa(293.15) == doctest::Approx(2339.0).epsilon(0.02));
	CHECK(cl::condensed(s, 0.0) == 0.0);
	CHECK(cl::condensed(s, 0.01) == 0.0);
	CHECK(cl::condensed(s, 0.05) > 0.0);
	CHECK(cl::extinction(s, 0.05) > 0.0);
	double on = 1.0;
	for (int k = 0; k <= 1000; ++k) {
		if (cl::condensed(s, k / 1000.0) > 0.0) {
			on = k / 1000.0;
			break;
		}
	}
	MESSAGE("fog from a share of " << on << "; at 0.05 " << cl::condensed(s, 0.05) << " mol a mol, " << cl::extinction(s, 0.05) << " a metre; at 0.2 " << cl::extinction(s, 0.2));
	CHECK(on > 0.01);
	CHECK(on < 0.03);
	// what condenses is under what the line passes saturation by at its own temperature (its heat warms it back)
	const cl::Vapour &w = s.vapours[0];
	for (const double share : { 0.05, 0.2, 0.5 }) {
		const double t = s.room_k + share * (s.mouth_k - s.room_k), x = w.x_room + share * (w.x_mouth - w.x_room);
		CHECK(cl::condensed(s, share) < x - w.saturation_pa(t) / s.pressure_pa);
		CHECK(cl::condensed(s, share) > 0.0);
	}
	// a mouth's gas under the room's own saturation all along its line: none
	cl::Source dry = s;
	dry.mouth_k = 303.15;
	dry.vapours[0].x_mouth = 0.02;
	for (int k = 0; k <= 100; ++k) {
		CHECK(cl::condensed(dry, k / 100.0) == 0.0);
	}
	CHECK(cl::make(dry, 1).empty());
	// sending nothing: none
	CHECK_FALSE(boil(0.0).any());
	CHECK(cl::make(boil(0.0), 1).empty());
	// what a cloud costs to make (the screen makes it again where what is sent moved by a hundredth)
	const auto t0 = std::chrono::steady_clock::now();
	constexpr int MADE = 20;
	for (int k = 0; k < MADE; ++k) {
		(void)cl::make(boil(1.0 + 0.01 * k), 1);
	}
	const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / MADE;
	MESSAGE("a boil's cloud made in " << ms << " ms");
}

TEST_CASE("steam: a beaker of water heated to its boil sends out more steam the hotter it is; a cool one none to see, a boiling one a cloud over its mouth (Stage 369)") {
	std::string why;
	const char *bench = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7],
			"contents": {"water": {"g": 150}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";
	auto lab = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	{
		const lab::LabView view = lab->view();
		const lab::ItemView *v = find(view, "beaker");
		REQUIRE(v != nullptr);
		CHECK(cl::make(v->cloud, 1).empty()); // (at the room's temperature: what it sends is under the room's saturation)
	}
	REQUIRE_MESSAGE(lab->command(R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", why), why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	double next_c = 40.0, was = 0.0;
	int boiled = 0;
	for (int s = 0; s < 1200 && boiled < 30; ++s) {
		REQUIRE_MESSAGE(lab->command(R"({"do": "wait", "seconds": 1})", why), why);
		const lab::LabView view = lab->view();
		const lab::ItemView *v = find(view, "beaker");
		REQUIRE(v != nullptr);
		double sent = 0.0;
		for (const cl::Vapour &vap : v->cloud.vapours) {
			sent += vap.mol_s * vap.molar_kg * 1e6;
		}
		const cl::Cloud cloud = cl::make(v->cloud, 1);
		if (v->celsius >= next_c && next_c < 100.0) {
			next_c += 10.0;
			MESSAGE(v->celsius << " C: " << sent << " mg/s of steam, " << v->cloud.sensible_w << " W over the room's; share at the mouth " << cloud.share_mouth << ", cloud " << cloud.field.height_m * 100 << " cm high, the deepest line of sight " << depth_at(cloud, 0.0, 0.02));
			CHECK(sent > was);
			was = sent;
			if (v->celsius < 50.0) {
				CHECK(depth_at(cloud, 0.0, 0.02) < 1e-3);
			}
		}
		if (v->boiling && v->bubbles_surface) {
			++boiled;
			if (boiled == 30) {
				MESSAGE("boiling at " << v->celsius << " C: " << sent << " mg/s, a cloud " << cloud.field.height_m * 100 << " cm high and " << cloud.field.half_width_m * 200 << " cm wide, " << cloud.hz << " Hz; its depth over the mouth " << depth_at(cloud, 0.0, 0.02));
				CHECK(sent > 50.0);
				CHECK(cloud.field.height_m > 0.2);
				// a haze of a sixth over its mouth: a column some 5 cm across at a share of a fifth, its fog some 3 a metre
				CHECK(depth_at(cloud, 0.0, 0.02) > 0.1);
				// every gas sent is listed, each vapour among them (for what reads the composition over a mouth)
				CHECK(v->cloud.gases.size() >= v->cloud.vapours.size());
				for (const cl::Source::Gas &gas : v->cloud.gases) {
					CHECK(gas.species >= 0);
					CHECK(gas.mol_s > 0.0); // (its fraction may be the room's or under it: what the boil drives out carries the vessel's air)
				}
				for (const cl::Vapour &vap : v->cloud.vapours) {
					bool listed = false;
					for (const cl::Source::Gas &gas : v->cloud.gases) {
						listed = listed || (gas.mol_s == vap.mol_s && gas.x_mouth == vap.x_mouth);
					}
					CHECK(listed);
				}
				CHECK(cloud.share_mouth > 0.1);
			}
		}
	}
	CHECK(boiled == 30);
}

TEST_CASE("steam: on the screen, at a person's pace, a beaker of water heated to its boil grows a cloud over its mouth from nothing, its box moving a little each frame (Stage 369)") {
	namespace L = lab::optics_layout;
	std::string why;
	const char *bench = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7], "celsius": 75,
			"contents": {"water": {"g": 150}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";
	auto ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	// a cloud's body: a cone (FORM.x 5) whose field is read across its whole width (MORE.y 4)
	const auto cloud_of = [](const lab::OpticsScene &scene, float rect[4]) {
		const int count = scene.table.empty() ? 0 : static_cast<int>(scene.table[0]);
		for (int b = 0; b < count; ++b) {
			if (scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4] == 5.0f &&
				scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::MORE) * 4 + 1] == 4.0f) {
				for (int c = 0; c < 4; ++c) {
					rect[c] = scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4 + static_cast<size_t>(c)];
				}
				return true;
			}
		}
		return false;
	};
	// the beaker's body: of the bodies whose form is nought (a vessel; the bench's tray is the other), the tallest
	const auto vessel_w = [](const lab::OpticsScene &scene) {
		const int count = scene.table.empty() ? 0 : static_cast<int>(scene.table[0]);
		float w = -1.0f, h = 0.0f;
		for (int b = 0; b < count; ++b) {
			const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
			if (scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4] == 0.0f && r[3] > h) {
				w = r[2];
				h = r[3];
			}
		}
		return w;
	};
	int first = -1, made = 0;
	float was[4] = { 0, 0, 0, 0 }, most_h = 0.0f, most_fall = 0.0f, foot_moved = 0.0f;
	double most_haze = 0.0, most_haze_phase = 0.0;
	uint64_t key_was = 0;
	cl::Cloud cloud_was;
	constexpr int FRAMES = 60 * 60;
	for (int k = 0; k < FRAMES; ++k) {
		ui->frame(1.0 / 60.0);
		float rect[4] = { 0, 0, 0, 0 };
		const lab::OpticsScene &scene = ui->optics();
		const bool seen = cloud_of(scene, rect);
		// (its box in its beaker's widths: the view moves on its own, and the scene's rectangles are the view's)
		const float beaker_w = vessel_w(scene);
		REQUIRE(beaker_w > 0.0f);
		for (float &c : rect) {
			c /= beaker_w;
		}
		if (seen && first < 0) {
			first = k;
			MESSAGE("a cloud from frame " << k << " (" << k / 60.0 << " s): " << rect[2] << " x " << rect[3] << " beaker widths");
		}
		// the cloud the screen made this frame (its key's), against the frame before's: the haze it shows, its mean and
		// at a phase (none drawn: none's haze)
		{
			const lab::LabView now = ui->lab().view();
			const lab::ItemView *b = find(now, "beaker");
			REQUIRE(b != nullptr);
			const cl::Source src = cl::rounded(b->cloud);
			const uint64_t key = b->cloud.any() ? cl::key(src) : 0;
			if (key != key_was) {
				const cl::Cloud cloud = key != 0 ? cl::make(src, std::hash<std::string>{}("beaker")) : cl::Cloud{};
				most_haze = std::max(most_haze, haze_step(cloud_was, cloud));
				most_haze_phase = std::max(most_haze_phase, haze_step(cloud_was, cloud, 0.37));
				cloud_was = cloud;
				key_was = key;
				++made;
			}
		}
		if (seen && was[3] > 0.0f) {
			// (a box drawn at the view one frame and at the layout's the next fell by three quarters; its foot is its mouth)
			if (was[3] > 1.0f) {
				most_fall = std::max(most_fall, (was[3] - rect[3]) / was[3]);
			}
			foot_moved = std::max(foot_moved, std::fabs(rect[1] + rect[3] - was[1] - was[3]));
		}
		most_h = std::max(most_h, rect[3]);
		for (int c = 0; c < 4; ++c) {
			was[c] = rect[c];
		}
	}
	const lab::LabView seen = ui->lab().view();
	const lab::ItemView *v = find(seen, "beaker");
	REQUIRE(v != nullptr);
	MESSAGE("after " << FRAMES / 60 << " s: " << v->celsius << " C, boiling " << v->boiling << "; its cloud at most " << most_h << " beaker widths high, made " << made << " times; a frame's haze moved at most " << most_haze << " (at a phase " << most_haze_phase << "); its box fell at most " << most_fall * 100 << " % a frame, its foot moved at most " << foot_moved << " widths");
	CHECK(first > 0); // (from nothing: none at the start)
	CHECK(most_h > 5.0f); // (beaker widths: a boil's cloud some 60 cm high over a beaker some 7 cm across)
	CHECK(made < FRAMES / 4); // (made again a few times a second, not at every frame)
	CHECK(most_haze < 0.03);
	CHECK(most_haze_phase < 0.03);
	CHECK(most_fall < 0.2f);
	CHECK(foot_moved < 0.01f);
}

TEST_CASE("steam: a smooth change of what is sent, of the mouth's temperature, of the room's humidity or of the mouth's width is a smooth change of the cloud at every phase, from nothing; and of the time (R-LIQ-8's row for steam) (Stage 369)") {
	struct Sweep {
		const char *what;
		std::function<cl::Source(double)> at; // at a share 0 to 1 of its range
	};
	const std::vector<Sweep> sweeps = {
		{ "what is sent, from nothing to twice a boil's", [](double u) { return boil(2.0 * u); } },
		{ "the mouth's temperature, 60 to 100 C", [](double u) { return boil(1.0, 60.0 + 40.0 * u); } },
		{ "the room's humidity, 0 to 90 %", [](double u) { return boil(1.0, 100.0, 0.0208 * u); } },
		{ "the mouth's radius, 1 to 6 cm", [](double u) { return boil(1.0, 100.0, 0.0104, 0.01 + 0.05 * u); } },
	};
	constexpr int STEPS = 400;
	for (const Sweep &sw : sweeps) {
		for (const double cycles : { -1.0, 0.0, 0.37 }) {
			cl::Cloud was = cl::make(sw.at(0.0), 3);
			double biggest = 0.0;
			std::vector<double> steps;
			for (int k = 1; k <= STEPS; ++k) {
				const cl::Cloud now = cl::make(sw.at(static_cast<double>(k) / STEPS), 3);
				const double step = haze_step(was, now, cycles);
				if (std::getenv("STEAM_WHY") != nullptr && step > 0.004) {
					const std::string what = std::string(sw.what) + " step " + std::to_string(k) + " at " + std::to_string(cycles);
					MESSAGE(what << ": " << step << ", the box " << was.field.height_m << " -> " << now.field.height_m << " m high, " << was.field.half_width_m << " -> " << now.field.half_width_m << " m half wide");
				}
				biggest = std::max(biggest, step);
				steps.push_back(step);
				was = now;
			}
			std::sort(steps.begin(), steps.end());
			const std::string label = std::string(sw.what) + (cycles < 0.0 ? " (its mean)" : " (at a phase)");
			MESSAGE(label << ": a step's haze at most " << biggest << ", its median " << steps[steps.size() / 2]);
			CHECK(biggest < 0.03);
		}
	}
	// the time: 1/200 of a cycle a step, the haze at no place moving by more than 0.05
	const cl::Cloud c = cl::make(boil(), 3);
	double biggest = 0.0;
	for (int k = 0; k < 200; ++k) {
		biggest = std::max(biggest, haze_step(shown_at(c, k / 200.0), shown_at(c, (k + 1) / 200.0)));
	}
	MESSAGE("the time: a 200th of a cycle's step moves the haze by at most " << biggest);
	CHECK(biggest < 0.05);
}

TEST_CASE("steam: a boiling beaker's steam is drawn from each pixel's two colours as the truth at the frame's phase, its pixels kept while the phase moves; a frame a whole cycle long shows its mean, and an instrument reads its mean (Stage 369)") {
	const Scene s = scene_of(boil(), 1400.0f, 200.0f, 380.0f, 400.0f, 400.0f);
	REQUIRE(lab::check_O1(s.scene) == "");
	// the part over its mouth, half before the dark board and half before the wall
	const int x0 = 150, y0 = 200, w = 100, h = 170;
	lab::OpticsFrames frames(x0, y0, w, h);
	lab::OpticsScene scene = s.scene;
	double most = 0.0, spread = 0.0;
	int restarted = 0;
	std::vector<double> lo, hi;
	constexpr int FRAMES = 48;
	for (int k = 0; k < FRAMES; ++k) {
		scene.phase = static_cast<float>(5.0 + k / 60.0);
		scene.phase_moved = k > 0;
		scene.phase_span = k > 0 ? 1.0f / 60.0f : 0.0f;
		frames.frame(scene);
		for (int y = y0; y < y0 + h && k >= FRAMES / 2; ++y) {
			for (int x = x0; x < x0 + w; ++x) {
				restarted += frames.restarted(x, y) ? 1 : 0;
			}
		}
		if (k < FRAMES - 8 || k % 2 != 0) {
			continue;
		}
		size_t n = 0;
		for (int y = y0 + 1; y < y0 + h - 1; y += 3) {
			for (int x = x0 + 1; x < x0 + w - 1; x += 3, ++n) {
				double rgb[3], truth[3];
				frames.colour(scene, x, y, rgb);
				lab::optics_truth(scene, x, y, truth);
				const lab::CieLab b = lab_of(truth);
				if (lab::eye_difference(lab_of(rgb), b) > most && std::getenv("STEAM_WHY") != nullptr) {
					lab::OpticsScene m = scene;
					m.phase = -1.0f;
					double mt[3], ms[3];
					lab::optics_truth(m, x, y, mt);
					frames.colour(m, x, y, ms);
					MESSAGE("(" << x << ", " << y << ") frame " << k << ": shown L* " << lab_of(rgb).l << ", truth " << b.l << "; the mean's truth " << lab_of(mt).l << ", shown " << lab_of(ms).l);
				}
				most = std::max(most, lab::eye_difference(lab_of(rgb), b));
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
		spread = std::max(spread, hi[n] - lo[n]);
	}
	MESSAGE("a boil's steam: at most " << most << " from the truth at its phase; a pixel's L* spread over the last frames " << spread << "; restarted " << restarted);
	CHECK(most < 2.0);
	CHECK(restarted == 0);
	CHECK(spread > 3.0); // (its puffs are seen)
	// an instrument reads the mean, whatever the phase
	lab::OpticsScene at = s.scene, mean = s.scene;
	at.phase = 7.3f;
	mean.phase = -1.0f;
	CHECK(lab::optics_point(at, 190.0, 300.0, 550.0) == lab::optics_point(mean, 190.0, 300.0, 550.0));
	// the long-wave sees none of it: as the room without it
}

// (a look, by hand: STEAM_SHOTS=dir, STEAM_C=the beaker's temperature to wait for, 100: its boil) a beaker's steam
// by the truth's rays in a scene of its own (a beaker 90 pixels wide at the screen's scale, half the room's wall dark
// behind it): its mean, and a few phases of its puffs, each as raw 8-bit RGB with its size in its name
TEST_CASE("steam: pictures of a beaker's steam, by hand (Stage 369)") {
	const char *dir = std::getenv("STEAM_SHOTS");
	if (dir == nullptr) {
		return;
	}
	const double until_c = std::getenv("STEAM_C") ? std::atof(std::getenv("STEAM_C")) : 100.0;
	std::string why;
	const char *bench = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7],
			"contents": {"water": {"g": 150}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";
	auto lab = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", why), why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	lab::ItemView v;
	for (int s = 0; s < 1500; ++s) {
		REQUIRE_MESSAGE(lab->command(R"({"do": "wait", "seconds": 1})", why), why);
		const lab::LabView view = lab->view();
		v = *find(view, "beaker");
		if (v.celsius >= until_c - 0.01 && (until_c < 100.0 || v.boiling)) {
			break;
		}
	}
	const lab::cloud::Cloud made = lab::cloud::make(v.cloud, std::hash<std::string>{}("beaker"));
	double sent = 0.0;
	for (const lab::cloud::Vapour &vap : v.cloud.vapours) {
		sent += vap.mol_s * vap.molar_kg * 1e6;
	}
	MESSAGE(v.celsius << " C; " << sent << " mg/s sent; its cloud " << made.field.height_m * 100 << " cm high, " << made.field.half_width_m * 200 << " cm wide, share at its mouth "
					  << made.share_mouth);
	// the scene: the beaker 90 px wide (0.0704 cm a pixel), its top at y 620; the cloud over it; a dark board behind its
	// left half
	lab::OpticsRoom room;
	room.w = 600;
	room.h = 760;
	room.bench = 0.92;
	room.elsewhere = 0.02;
	const float px_m = 90.0f / 6.4f * 100.0f, top = 620.0f, cx = 300.0f;
	lab::ItemView shown = v;
	std::vector<lab::OpticsBody> bodies;
	lab::OpticsBody board;
	board.shape = lab::OpticsBody::Slab;
	board.x = 0;
	board.y = 0;
	board.w = 300;
	board.h = 560;
	board.size = 2.0f;
	board.surface = "lcd_black";
	bodies.push_back(board);
	bodies.push_back(lab::OpticsBody{ &shown, cx - 45.0f, top, 90, 112.5f });
	const float wide = static_cast<float>(made.field.half_width_m) * px_m, high = static_cast<float>(made.field.height_m) * px_m;
	lab::OpticsBody cloud;
	cloud.shape = lab::OpticsBody::Cone;
	cloud.x = cx - wide;
	cloud.y = top - high;
	cloud.w = 2.0f * wide;
	cloud.h = high;
	cloud.field = &made.field.grid;
	cloud.field_hash = 7;
	cloud.field_channel = 0;
	cloud.field_lwir = -1;
	cloud.field_scale = 1.0;
	cloud.field_wave = &made.field.wave;
	cloud.field_hz = made.hz;
	cloud.field_weights = { 1.0f, 0.0f, 0.0f, 0.0f };
	cloud.field_cloud = true;
	cloud.scatter = "fog";
	cloud.id = 99;
	bodies.push_back(cloud);
	lab::OpticsScene scene;
	lab::optics_compose(scene, room, bodies);
	for (const float phase : { -1.0f, 0.0f, 0.06f, 0.12f, 0.18f }) {
		scene.phase = phase;
		scene.phase_span = 0.0f;
		std::vector<unsigned char> rgb;
		for (int y = 0; y < room.h; ++y) {
			for (int x = 0; x < room.w; ++x) {
				double c[3];
				lab::optics_truth(scene, x, y, c);
				for (const double k : c) {
					rgb.push_back(static_cast<unsigned char>(std::clamp(k, 0.0, 1.0) * 255.0 + 0.5));
				}
			}
		}
		const std::string file = std::string(dir) + "/steam_" + std::to_string(static_cast<int>(until_c)) + "_" + std::to_string(static_cast<int>(phase * 100.0f)) + "_" +
								 std::to_string(room.w) + "x" + std::to_string(room.h) + ".rgb";
		std::FILE *out = std::fopen(file.c_str(), "wb");
		REQUIRE(out != nullptr);
		std::fwrite(rgb.data(), 1, rgb.size(), out);
		std::fclose(out);
	}
}

