// (Stage 648, the user's look, 2026-12-22) a crucible over a Bunsen with its air turned down: between ~90 % and ~60 %
// air its bottom drew pale, the wall through it. Five bodies met at its bottom (the crucible, its soot film, a flame's
// mantle, soot and inner cone, each over its field's whole box), where the optical pass keeps four a pixel: one was
// dropped and the crucible's refraction lost it. (The inbox, q359 A) A flame is one body now, its channels its parts
// (GAME_SPEC §12.5 A flame's fields), so it takes one layer whatever overlaps it; and the pass counts the pixels whose
// path dropped a body (optics_dropped), so a fifth body anywhere fails a test instead of showing pale.
#include "lab/flame_field.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace ff = lab::flame_field;

namespace {

std::string slurp(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

constexpr int PASS_KEEPS = 4; // the bodies a pixel's path holds (optics_pixel.glsl MAX_LAYERS; the truth's the same)

// the most bodies whose rectangles hold any one pixel of the crucible's rectangle, as the pass lists them
int most_at_crucible(lab::Ui &ui) {
	float cx = 0, cy = 0;
	REQUIRE(ui.locate("item:crucible", cx, cy));
	namespace L = lab::optics_layout;
	const lab::OpticsScene &scene = ui.optics();
	const auto vec = [&scene](int k) { return &scene.table[static_cast<size_t>(k) * 4]; };
	const float *grid = vec(5);
	int most = 0;
	for (int py = static_cast<int>(cy) - 15; py <= static_cast<int>(cy) + 30; ++py) {
		for (int px = static_cast<int>(cx) - 20; px <= static_cast<int>(cx) + 20; px += 2) {
			const float x = px + 0.5f, y = py + 0.5f;
			const int c = std::clamp(static_cast<int>(std::floor((x - grid[0]) / grid[2])), 0, L::GRID_COLS - 1);
			const int r = std::clamp(static_cast<int>(std::floor((y - grid[1]) / grid[2])), 0, L::GRID_ROWS - 1);
			const int square = L::GRID_BASE + L::GRID_VECS * (r * L::GRID_COLS + c);
			const int listed = static_cast<int>(vec(square)[0]);
			int n = 0;
			for (int k = 0; k < listed && k < L::GRID_SLOTS; ++k) {
				const int b = static_cast<int>(vec(square + (k + 1) / 4)[(k + 1) % 4]);
				const float *rect = vec(L::HEADER_VECS + b * L::BODY_VECS);
				n += x >= rect[0] && x <= rect[0] + rect[2] && y >= rect[1] && y <= rect[1] + rect[3] ? 1 : 0;
			}
			most = std::max(most, n);
		}
	}
	return most;
}

lab::OpticsRoom room_of(int w, int h) {
	lab::OpticsRoom room;
	room.w = w;
	room.h = h;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	return room;
}

// A Bunsen's flame at a gas and an air, its channels as the screen makes them (ui_compose.cpp's flame_bodies): its mantle,
// its soot, its inner cone where it has one, each a body (`one`: false), or one body with the others its parts
struct Flame {
	ff::Field field;
	std::vector<lab::OpticsBody> bodies;
};
Flame bunsen(ff::Point at, float cx, float base, float wide, bool one) {
	Flame f;
	f.field = ff::at(*ff::kind("bunsen"), at, 0.0);
	const ff::Look &look = ff::look("bunsen");
	const ff::Blend blend = ff::blend("bunsen", at);
	const double px_m = wide / (2.0 * f.field.half_width_m);
	const float h = static_cast<float>(f.field.height_m * px_m);
	const auto part = [&](int channel, int lwir, const char *row) {
		lab::OpticsBody::FieldPart p;
		p.channel = channel;
		p.lwir = lwir;
		p.scale = blend.light[static_cast<size_t>(channel)] * px_m;
		p.light = channel == ff::SOOT ? nullptr : look.emitter[static_cast<size_t>(channel)];
		p.thermal = channel == ff::SOOT ? look.emitter[static_cast<size_t>(channel)] : nullptr;
		if (blend.to[static_cast<size_t>(channel)] != nullptr && blend.toward[static_cast<size_t>(channel)] > 0.0) {
			p.light_to = blend.to[static_cast<size_t>(channel)];
			p.toward = blend.toward[static_cast<size_t>(channel)];
		}
		p.lwir_row = row;
		p.lwir_factor = lwir >= 0 && p.scale > 0.0 ? look.light[static_cast<size_t>(lwir)] * px_m / p.scale : 1.0;
		return p;
	};
	std::vector<lab::OpticsBody::FieldPart> parts{ part(ff::MANTLE, ff::HOT, "flame_blue") };
	if (f.field.total(ff::SOOT) > 0.0) {
		parts.push_back(part(ff::SOOT, ff::SOOT, "flame_soot"));
	}
	if (look.light[ff::INNER] > 0.0 && f.field.total(ff::INNER) > 0.0) {
		parts.push_back(part(ff::INNER, -1, nullptr));
	}
	for (size_t k = 0; k < parts.size(); ++k) {
		if (one && k > 0) {
			f.bodies.front().field_parts[static_cast<size_t>(f.bodies.front().field_part_count++)] = parts[k];
			continue;
		}
		lab::OpticsBody b;
		b.shape = lab::OpticsBody::Cone;
		b.x = cx - 0.5f * wide;
		b.y = base - h;
		b.w = wide;
		b.h = h;
		b.id = 3 + k;
		b.kelvin = 2200.0;
		b.field = &f.field.grid;
		b.field_hash = 7;
		b.field_x = { blend.xyz[0][0], blend.xyz[0][1], blend.xyz[0][2], blend.xyz[0][3] }; // (Stage 1293: the pass's four slots)
		b.field_weights = { blend.xyz[1][0], blend.xyz[1][1], blend.xyz[1][2], blend.xyz[1][3] }; // (Stage 1293: the pass's four slots)
		b.field_z = { blend.xyz[2][0], blend.xyz[2][1], blend.xyz[2][2], blend.xyz[2][3] }; // (Stage 1293: the pass's four slots)
		b.field_hz = ff::flicker_hz("bunsen");
		b.light = parts[k].light;
		b.light_to = parts[k].light_to;
		b.toward = parts[k].toward;
		b.thermal = parts[k].thermal;
		b.field_channel = parts[k].channel;
		b.field_lwir = parts[k].lwir;
		b.field_scale = parts[k].scale;
		b.field_lwir_row = parts[k].lwir_row;
		b.field_lwir_factor = parts[k].lwir_factor;
		f.bodies.push_back(b);
	}
	return f;
}

lab::OpticsBody slab(float x, float y, float w, float h) {
	lab::OpticsBody b;
	b.shape = lab::OpticsBody::Slab;
	b.x = x;
	b.y = y;
	b.w = w;
	b.h = h;
	b.size = 2.0f;
	b.surface = "burner_metal";
	return b;
}

} // namespace

TEST_CASE("flame: the pass counts the pixels whose path dropped a body: none where four bodies overlap, each pixel where five do (Stage 648)") {
	for (const int many : { 4, 5 }) {
		std::vector<lab::OpticsBody> bodies;
		for (int k = 0; k < many; ++k) {
			bodies.push_back(slab(100.0f + 4.0f * k, 100.0f, 60.0f, 40.0f));
		}
		lab::OpticsScene scene;
		lab::optics_compose(scene, room_of(400, 300), bodies);
		int x = -1, y = -1;
		const int64_t dropped = lab::optics_dropped(scene, 1, &x, &y);
		MESSAGE(many << " slabs: " << dropped << " pixels dropped a body, the first at (" << x << ", " << y << ")");
		if (many <= PASS_KEEPS) {
			CHECK(dropped == 0);
		} else {
			// every pixel inside all five (x 116 to 160, y 100 to 140), and none outside the first's rectangle
			CHECK(dropped >= 44 * 40);
			CHECK(dropped <= 76 * 42);
			CHECK(x >= 115);
			CHECK(x <= 161);
		}
	}
}

TEST_CASE("flame: a flame drawn as one body with its channels its parts is drawn as its three bodies were, and takes one layer of a pixel's path (Stage 648)") {
	// a sooty flame (its soot, mantle and inner cone all lit) and a blue one, each against the truth of its three bodies
	for (const ff::Point at : { ff::Point{ 1.0, 0.7 }, ff::Point{ 1.0, 1.0 }, ff::Point{ 0.6, 0.0 } }) {
		const Flame three = bunsen(at, 200.0f, 250.0f, 60.0f, false), one = bunsen(at, 200.0f, 250.0f, 60.0f, true);
		REQUIRE(one.bodies.size() == 1);
		MESSAGE("gas " << at.gas << ", air " << at.air << ": " << three.bodies.size() << " bodies, one with " << one.bodies.front().field_part_count << " parts");
		lab::OpticsScene apart, together;
		lab::optics_compose(apart, room_of(400, 300), three.bodies);
		lab::optics_compose(together, room_of(400, 300), one.bodies);
		const lab::OpticsBody &b = one.bodies.front();
		double most = 0.0, brightest = 0.0;
		for (int y = static_cast<int>(b.y) + 1; y < static_cast<int>(b.y + b.h); y += 3) {
			for (int x = static_cast<int>(b.x) + 1; x < static_cast<int>(b.x + b.w); x += 3) {
				double was[3], is[3];
				lab::optics_truth(apart, x, y, was);
				lab::optics_truth(together, x, y, is);
				for (int c = 0; c < 3; ++c) {
					most = std::max(most, std::abs(is[c] - was[c]));
					brightest = std::max(brightest, was[c]);
				}
			}
		}
		MESSAGE("  the most apart: " << most << " of the brightest " << brightest);
		CHECK(brightest > 0.0);
		CHECK(most <= 1e-5 * brightest);
		// and a fifth body over the flame drops nothing: the flame is one of the four
		std::vector<lab::OpticsBody> over = one.bodies;
		for (int k = 0; k < 3; ++k) {
			over.push_back(slab(b.x + b.w * 0.5f - 8.0f + 2.0f * k, b.y + b.h * 0.5f, 12.0f, 12.0f));
		}
		lab::OpticsScene crowded;
		lab::optics_compose(crowded, room_of(400, 300), over);
		CHECK(lab::optics_dropped(crowded, 1) == 0);
	}
}

TEST_CASE("flame: a crucible over a Bunsen, its air turned down to 70 % until its soot film is laid, lies in no more bodies at any pixel than the optical pass keeps, and no pixel of the screen drops a body (Stage 648)") {
	std::string why;
	auto ui = lab::Ui::open(slurp("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(slurp("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return slurp("data/" + path); }), why);
	const std::string steps = R"({"format": "chem-play/1", "steps": [
		{"to": "menu:experiments", "button": "click"}, {"to": "experiment:magnesium_oxide", "button": "click"}, {"frames": 60},
		{"do": {"do": "heat", "burner": "burner", "vessel": "crucible"}}, {"do": {"do": "valve", "burner": "burner", "to": 1.0}},
		{"do": {"do": "collar", "burner": "burner", "to": 1.0}}, {"do": {"do": "wait", "seconds": 5}}, {"frames": 60},
		{"do": {"do": "collar", "burner": "burner", "to": 0.7}}, {"do": {"do": "wait", "seconds": 20}}, {"frames": 60}]})";
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(steps, play, why), why);
	for (int i = 0; i < 20000 && play.next(*ui, 1.0 / 120.0); ++i) {
		ui->frame(1.0 / 120.0);
	}
	CHECK(play.refused().empty());
	const int most = most_at_crucible(*ui);
	MESSAGE("the most bodies at a pixel of the crucible: " << most);
	CHECK(most <= PASS_KEEPS);
	int x = -1, y = -1;
	const int64_t dropped = lab::optics_dropped(ui->optics(), 2, &x, &y);
	MESSAGE("pixels of the screen (every second) whose path dropped a body: " << dropped << ", the first at (" << x << ", " << y << ")");
	CHECK(dropped == 0);
}
