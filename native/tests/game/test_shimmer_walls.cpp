// Heat shimmer from a vessel's outside (GAME_SPEC §12.5 Heat shimmer, Stage 380): a warm or cold vessel's sides' boundary
// layer and the plume its outside's convective heat makes, rising from its top or sinking from its floor (lab/shimmer.hpp's
// of_wall, lab/plume.hpp). Drawn as a pixel is shown, never state.
#include "lab/cloud.hpp"
#include "lab/flame.hpp"
#include "lab/glassware.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/plume.hpp"
#include "lab/shimmer.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "lab/walls.hpp"

#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace {

// the lab's screen at 1x (a centimetre 5.875 px), its wall half of a 750 mm bench behind its plane (Stage 319)
constexpr double PX_M = 587.5, WALL_PX = 0.5 * 75.0 * 5.875, ROOM_K = 293.15;

// a vessel's outside drawn at `zoom`: a beaker's (a cylinder 7 cm across, 9.5 cm tall: a 250 mL's), its foot at (cx, base)
struct Vessel {
	lab::shimmer::Wall wall;
	lab::OpticsBody body;
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
};
Vessel vessel_at(double wall_k, double convective_w, float cx, float base, double zoom = 1.0, double top_share = 1.0) {
	Vessel v;
	v.wall = lab::shimmer::Wall{ 0.095, 0.035, 0.035, 0.035 * top_share, wall_k, convective_w };
	const double px_m = PX_M * zoom;
	v.w = static_cast<float>(2.0 * v.wall.half_width_m * px_m);
	v.h = static_cast<float>(v.wall.height_m * px_m);
	v.x = cx - 0.5f * v.w;
	v.y = base - v.h;
	v.body.shape = lab::OpticsBody::Slab;
	v.body.surface = "burner_metal";
	v.body.x = v.x;
	v.body.y = v.y;
	v.body.w = v.w;
	v.body.h = v.h;
	v.body.shimmer = lab::shimmer::of_wall(v.wall, ROOM_K).slots();
	return v;
}

lab::OpticsScene scene_of(const std::vector<lab::OpticsBody> &bodies, double zoom = 1.0, float size = 4000.0f) {
	lab::OpticsRoom room;
	room.w = room.h = size;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	room.wall_px = WALL_PX * zoom;
	room.gap_px = 120.0 * zoom;
	lab::OpticsScene scene;
	lab::optics_compose(scene, room, bodies);
	return scene;
}

// its plume's heat flux read back from what it bends at `from` px past where it begins (over its top; a cold one's under
// its floor): its column across (the bend's integral over its refractivity), the plume's speed there (lab/plume.hpp)
double flux_read(const lab::OpticsFrames &frames, const lab::OpticsScene &scene, const Vessel &v, double zoom, double from) {
	const auto &sh = v.body.shimmer;
	const double hw_m = sh[1], hw_px = 0.5 * v.w, px_m = hw_px / hw_m;
	const double k = lab::shimmer::refractivity(ROOM_K) * px_m * WALL_PX * zoom;
	const bool cold = sh[5] < 0.0;
	const double y = cold ? v.y + v.h + from : v.y - from, step = 0.25;
	const double s = (sh[2] + from / hw_px) / sh[2];
	const double speed_m_s = sh[3] * std::pow(s, -1.0 / 3.0) * hw_m;
	const double wide = 6.0 * sh[6] * s * hw_px + 4.0;
	double column = 0.0, area = 0.0, b[2];
	for (double x = v.x + hw_px - wide; x < v.x + hw_px + wide; x += step) {
		frames.bend(scene, x, y, b);
		column -= b[0] * step / k;
		area += column * step / px_m;
	}
	const lab::plume::Constants &c = lab::plume::constants();
	const double lambda = 1.0 / c.ratio, rho = 101325.0 / (c.r_air * ROOM_K);
	return rho * c.cp * ROOM_K * speed_m_s * area / (1.0 + lambda * lambda);
}

} // namespace

TEST_CASE("measured: a vessel's sides' boundary layer (Squire and Eckert's integral solution: its excess (1 - y / delta)^2 across it) passes the heat Churchill and Chu's laminar correlation does (Lienhard eq. 8.13a, the walls' own), within 9 % over a laboratory vessel's walls (the integral solution's own error) (Stage 380)") {
	// its mean coefficient over a wall L tall: its wall's gradient 2 dT / delta(x), averaged; against walls::into_air's
	for (const double dt : { 5.0, 20.0, 50.0, 80.0, -15.0 }) {
		for (const double l : { 0.04, 0.095, 0.2 }) {
			const double wall_k = ROOM_K + dt;
			const lab::walls::Air air = lab::walls::air_at(0.5 * (wall_k + ROOM_K));
			double h = 0.0;
			const int n = 4000;
			for (int i = 0; i < n; ++i) {
				const double x = (i + 0.5) * l / n;
				h += 2.0 * air.k / lab::shimmer::layer_m(x, wall_k, ROOM_K) / n;
			}
			const double theirs = lab::walls::into_air(l, wall_k, ROOM_K);
			CAPTURE(dt);
			CAPTURE(l);
			CHECK(h / theirs == doctest::Approx(1.0).epsilon(0.09));
		}
	}
}

TEST_CASE("shimmer: a warm vessel's plume carries the heat its outside gives the air by convection, no more: read back from what it bends, the same at every height over its top; a cold vessel's sinks from its floor carrying what the air gives it; a beaker a few degrees off the room's makes a plume no zoom shows (Stage 380)") {
	lab::OpticsFrames frames(0, 0, 1, 1);
	const double zoom = 4.0;
	struct Case {
		const char *name;
		double wall_k, w;
	};
	CHECK(lab::shimmer::of_wall(lab::shimmer::Wall{ 0.095, 0.035, 0.035, 0.035, ROOM_K + 25.0, 2.2 }, ROOM_K).reach == 0.0);
	CHECK(lab::shimmer::of_wall(lab::shimmer::Wall{ 0.095, 0.035, 0.035, 0.035, ROOM_K - 19.0, -1.4 }, ROOM_K).reach == 0.0);
	for (const Case &k : { Case{ "a beaker of water near boiling", ROOM_K + 75.0, 9.0 }, Case{ "a hot beaker", ROOM_K + 150.0, 25.0 }, Case{ "a beaker of dry ice in acetone", ROOM_K - 95.0, -12.0 } }) {
		const Vessel v = vessel_at(k.wall_k, k.w, 2000.0f, k.wall_k > ROOM_K ? 3800.0f : 400.0f, zoom);
		REQUIRE_MESSAGE(v.body.shimmer[1] > 0.0, k.name);
		const lab::OpticsScene scene = scene_of({ v.body }, zoom);
		const double reach_px = v.body.shimmer[7] * 0.5 * v.w;
		CAPTURE(std::string(k.name));
		CHECK(reach_px > 20.0);
		for (const double share : { 0.25, 0.5, 0.75 }) {
			const double read = flux_read(frames, scene, v, zoom, share * reach_px);
			MESSAGE(std::string(k.name) << ": " << share << " of its reach (" << share * reach_px << " px): " << read << " W of " << k.w);
			CHECK(read == doctest::Approx(k.w).epsilon(0.03));
		}
	}
}

TEST_CASE("shimmer: a vessel's sides' layer is seen beside its glass, as thick as Squire and Eckert's (thicker up a warm wall, down a cold one), bent toward the denser air, nothing past it; its column continuous as the eye crosses it (Stage 380)") {
	lab::OpticsFrames frames(0, 0, 1, 1);
	const double zoom = 8.0;
	const Vessel warm = vessel_at(ROOM_K + 70.0, 0.0, 2000.0f, 3800.0f, zoom);
	const lab::OpticsScene scene = scene_of({ warm.body }, zoom);
	const double px_m = PX_M * zoom;
	const double right = warm.x + warm.w;
	double b[2];
	// how far out it bends, near its foot and near its top
	const auto extent = [&](double y) {
		double last = 0.0;
		for (double x = right + 0.25; x < right + 200.0; x += 0.25) {
			frames.bend(scene, x, y, b);
			if (std::abs(b[0]) > 1e-6) {
				last = x - right;
			}
		}
		return last;
	};
	const double low = extent(warm.y + 0.9 * warm.h), high = extent(warm.y + 0.1 * warm.h);
	const double theirs_low = lab::shimmer::layer_m(0.1 * warm.wall.height_m, warm.wall.wall_k, ROOM_K) * px_m, theirs_high = lab::shimmer::layer_m(0.9 * warm.wall.height_m, warm.wall.wall_k, ROOM_K) * px_m;
	MESSAGE("its layer beside its foot " << low << " px (Squire and Eckert's " << theirs_low << "), beside its top " << high << " (" << theirs_high << ")");
	CHECK(high > low);
	CHECK(low == doctest::Approx(theirs_low).epsilon(0.15));
	CHECK(high == doctest::Approx(theirs_high).epsilon(0.15));
	// a warm wall's layer is lighter than the room: the wall past it seen moved away from the glass (toward the denser air)
	frames.bend(scene, right + 0.5 * theirs_high, warm.y + 0.5 * warm.h, b);
	CHECK(b[0] > 0.0);
	// its bend, pixel to pixel out from its glass (past the pixel at its glass, where it is steepest), changes as its
	// profile's gradient does: (1 - s / delta)^(3/2), at most 3/2 of its most over its thickness's pixels a pixel
	double most = 0.0, step = 0.0, was = 0.0;
	for (double x = right + 1.5; x < right + theirs_high + 4.0; x += 1.0) {
		frames.bend(scene, x, warm.y + 0.2 * warm.h, b);
		most = std::max(most, std::abs(b[0]));
		if (x > right + 1.6) {
			step = std::max(step, std::abs(b[0] - was));
		}
		was = b[0];
	}
	const double thick = lab::shimmer::layer_m(0.8 * warm.wall.height_m, warm.wall.wall_k, ROOM_K) * px_m;
	MESSAGE("its bend's most " << most << " px, its most step " << step << " px over a layer " << thick << " px thick");
	CHECK(most > 0.05);
	CHECK(step < 1.5 * most / thick * 1.2);
	// a cold wall's grows down it
	const Vessel cold = vessel_at(ROOM_K - 20.0, 0.0, 2000.0f, 3800.0f, zoom);
	const lab::OpticsScene cold_scene = scene_of({ cold.body }, zoom);
	const auto cold_extent = [&](double y) {
		double last = 0.0;
		for (double x = right + 0.25; x < right + 200.0; x += 0.25) {
			frames.bend(cold_scene, x, y, b);
			if (std::abs(b[0]) > 1e-6) {
				last = x - right;
			}
		}
		return last;
	};
	CHECK(cold_extent(cold.y + 0.9 * cold.h) > cold_extent(cold.y + 0.1 * cold.h));
	frames.bend(cold_scene, right + 0.5 * theirs_high, cold.y + 0.5 * cold.h, b);
	CHECK(b[0] < 0.0);
}

TEST_CASE("shimmer: a vessel as warm as the room is no source, nor one whose layer and plume bend less than any zoom shows; a conical flask's layer follows its glass to its neck (Stage 380)") {
	CHECK(lab::shimmer::of_wall(lab::shimmer::Wall{ 0.095, 0.035, 0.035, 0.035, ROOM_K, 0.0 }, ROOM_K).half_width_m == 0.0);
	CHECK(lab::shimmer::of_wall(lab::shimmer::Wall{ 0.095, 0.035, 0.035, 0.035, ROOM_K + 0.002, 1e-5 }, ROOM_K).half_width_m == 0.0);
	const double zoom = 8.0;
	const Vessel flask = vessel_at(ROOM_K + 60.0, 0.0, 2000.0f, 3800.0f, zoom, 0.3);
	const lab::OpticsScene scene = scene_of({ flask.body }, zoom);
	lab::OpticsFrames frames(0, 0, 1, 1);
	double b[2];
	// near its neck: bent beside the neck's glass, not beside its box's edge
	const double y = flask.y + 0.03 * flask.h;
	const double neck_x = flask.x + 0.5 * flask.w + (0.3 + 0.7 * 0.03) * 0.5 * flask.w; // (its glass there: a frustum's)
	frames.bend(scene, neck_x + 2.0, y, b);
	CHECK(std::abs(b[0]) > 0.01);
	frames.bend(scene, flask.x + flask.w + 1.0, y, b);
	CHECK(std::abs(b[0]) < 1e-6);
}

TEST_CASE("shimmer: in the game, a beaker of water over a Bunsen is a source of its own once its glass is warm: its outside's convective heat the lab's (its rings' loss to the room less what they radiate), the walls' law at its glass's temperature (Stage 380)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/shimmer_vessel.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "8x"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	REQUIRE(play.mark() == "8x");
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "wait", "seconds": 120})", why), why);
	for (int i = 0; i < 4; ++i) {
		ui->frame(1.0 / 120.0);
	}
	const lab::LabView view = ui->lab().view();
	const lab::ItemView *beaker = nullptr;
	for (const lab::ItemView &v : view.items) {
		beaker = v.id == "beaker" ? &v : beaker;
	}
	REQUIRE(beaker != nullptr);
	const double room_k = view.room_celsius + 273.15, dt = beaker->outside_k - room_k;
	MESSAGE("its glass " << beaker->outside_k - 273.15 << " C, its outside to the air " << beaker->outside_air_w << " W");
	CHECK(dt > 20.0);
	// its sides' convection as the walls' own law has it at its glass's mean temperature, within a tenth (its rings
	// differ); its floor's base, over the flame, gives more, which its plume carries too
	const lab::glass::Vessel *g = lab::glass::find(beaker->glassware, beaker->nominal_ml);
	REQUIRE(g != nullptr);
	double side_cm2 = 0.0;
	for (const lab::walls::Ring &r : lab::walls::rings_of(*g)) {
		side_cm2 += r.outside_cm2 - r.base_cm2;
	}
	const double theirs = lab::walls::into_air(g->height * 1e-2, beaker->outside_k, room_k) * side_cm2 * 1e-4 * dt;
	MESSAGE("the walls' law at its mean: " << theirs << " W");
	MESSAGE("its floor's base to the air " << beaker->floor_air_w << " W");
	// (Stage 1839; the Judge, 2027-01-02) where the flame's gas washes them the room's air does not touch them: the law over the part not
	// washed, each ring at its own temperature, within the same tenth. How much is washed is worked out here from the flame itself
	const lab::ItemView *burner = nullptr;
	for (const lab::ItemView &v : view.items) {
		burner = v.kind == "burner" && v.gas_mol_s > 0.0 ? &v : burner;
	}
	REQUIRE(burner != nullptr);
	const lab::flame::Bunsen &make = lab::flame::bunsen();
	const double open = burner->collared ? burner->air : burner->valve;
	const double each = lab::flame::gas_at(make, burner->valve, open, 1.0).mol_s;
	REQUIRE(each > 0.0);
	const lab::flame::Flame flame = lab::flame::burnt(make, lab::flame::gas_at(make, burner->valve, open, burner->gas_mol_s / each), lab::flame::methane_j_mol(lab::builtin_table()), lab::shimmer::bunsen_light(open), room_k, make.gap);
	const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(*g);
	REQUIRE(beaker->wall_profile.size() > 1);
	const auto wall_at = [&](double cm) { // (its glass by height, from its floor's top up)
		const auto &p = beaker->wall_profile;
		size_t k = 1;
		while (k + 1 < p.size() && p[k].first < cm) {
			++k;
		}
		const double share = std::clamp((cm - p[k - 1].first) / std::max(p[k].first - p[k - 1].first, 1e-9), 0.0, 1.0);
		return p[k - 1].second + share * (p[k].second - p[k - 1].second);
	};
	std::vector<double> tops, left;
	for (const lab::walls::Ring &r : rings) {
		tops.push_back(r.to);
	}
	lab::flame::reached_shares(flame, *g, tops, beaker->wall_c.front() + 273.15, &left); // (the base's first, then each ring's)
	REQUIRE(left.size() == rings.size() + 1);
	double bare_w = 0.0;
	for (size_t k = 0; k < rings.size(); ++k) {
		const double ring_k = (rings[k].floor ? beaker->wall_c.front() : wall_at(0.5 * (rings[k].from + rings[k].to))) + 273.15;
		bare_w += (1.0 - left[k + 1]) * lab::walls::into_air(g->height * 1e-2, ring_k, room_k) * (rings[k].outside_cm2 - rings[k].base_cm2) * 1e-4 * (ring_k - room_k);
		MESSAGE("ring " << k << ": " << ring_k - 273.15 << " C, washed " << left[k + 1]);
	}
	MESSAGE("the walls' law over what the flame does not wash: " << bare_w << " W");
	CHECK(beaker->outside_air_w == doctest::Approx(bare_w).epsilon(0.1));
	CHECK(beaker->floor_air_w > 0.0);
	namespace L = lab::optics_layout;
	const lab::OpticsScene scene = ui->optics();
	CHECK(scene.table[static_cast<size_t>(L::SHIMMER_VEC) * 4] >= 2.0f); // (its flame's, its own)
	const float *second = &scene.table[static_cast<size_t>(L::SOURCE_BASE + L::SOURCE_VECS) * 4];
	CHECK(second[L::S_WHERE * 4] == 0.0f); // (a body with no field: a vessel's)
	// the flame out, the room's air is on all of them, and the law holds within its tenth, as it did over the flame before Stage 1839
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 0})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "wait", "seconds": 1})", why), why);
	const lab::LabView later = ui->lab().view();
	for (const lab::ItemView &v : later.items) {
		if (v.id == "beaker") {
			const double over = v.outside_k - room_k, law = lab::walls::into_air(g->height * 1e-2, v.outside_k, room_k) * side_cm2 * 1e-4 * over;
			MESSAGE("the flame out: its glass " << v.outside_k - 273.15 << " C, its outside to the air " << v.outside_air_w << " W, the walls' law " << law << " W");
			CHECK(v.outside_air_w == doctest::Approx(law).epsilon(0.1));
		}
	}
}

TEST_CASE("shimmer: in the game, a beaker over a Bunsen and its flame rise as one plume of their summed heat from the beaker's top: the flame's gas passes up its sides into it, its own plume to the beaker's top alone (Stages 616, 624)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/shimmer_vessel.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "8x"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	REQUIRE(play.mark() == "8x");
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "wait", "seconds": 120})", why), why);
	for (int i = 0; i < 4; ++i) {
		ui->frame(1.0 / 120.0);
	}
	const lab::LabView view = ui->lab().view();
	const lab::ItemView *beaker = nullptr, *burner = nullptr;
	for (const lab::ItemView &v : view.items) {
		beaker = v.id == "beaker" ? &v : beaker;
		burner = v.kind == "burner" && v.flame_shows() ? &v : burner;
	}
	REQUIRE(beaker != nullptr);
	REQUIRE(burner != nullptr);
	const double room_k = view.room_celsius + 273.15;
	REQUIRE(beaker->outside_k > room_k);
	REQUIRE(burner->plume_w > 0.0);
	const lab::glass::Vessel *g = lab::glass::find(beaker->glassware, beaker->nominal_ml);
	REQUIRE(g != nullptr);
	// the beaker's outside as the screen gives it (ui_compose.cpp), its heat alone and with its flame's
	const double rise = std::min(0.05, 0.25 * g->height);
	lab::shimmer::Wall alone{ g->height * 1e-2, g->widest() * 1e-2, g->radius_outside(rise) * 1e-2, g->radius_outside(g->height - rise) * 1e-2, beaker->outside_k, beaker->outside_air_w + beaker->floor_air_w };
	lab::shimmer::Wall merged = alone;
	merged.convective_w += burner->plume_w;
	// (Stage 706) and what its open mouth sends, its steam
	const lab::shimmer::Mouth mouth = lab::shimmer::mouth_of(lab::cloud::rounded(beaker->cloud));
	const std::array<double, 15> mine = lab::shimmer::of_wall(alone, room_k).slots(), ours = lab::shimmer::of_wall(merged, room_k, mouth).slots();
	MESSAGE("its flame's plume " << burner->plume_w << " W, the beaker's outside " << alone.convective_w << " W");
	namespace L = lab::optics_layout;
	const lab::OpticsScene scene = ui->optics();
	REQUIRE(scene.table[static_cast<size_t>(L::SHIMMER_VEC) * 4] >= 2.0f);
	const float *flame = &scene.table[static_cast<size_t>(L::SOURCE_BASE) * 4];
	const float *vessel = &scene.table[static_cast<size_t>(L::SOURCE_BASE + L::SOURCE_VECS) * 4];
	REQUIRE(flame[L::S_WHERE * 4] != 0.0f); // (its field's: the flame's, first)
	REQUIRE(vessel[L::S_WHERE * 4] == 0.0f); // (a vessel's)
	// the flame's own: its plume from the beaker's floor to its top alone, eased out there (Stage 624: cut at the floor,
	// its hot gas ended within a pixel)
	CHECK(flame[L::S_MORE * 4 + 1] > 0.0f); // (its plume's excess where it begins)
	CHECK(flame[L::S_MORE * 4 + 3] > 0.0f); // (how far past that it is drawn, half widths)
	CHECK(flame[L::S_MORE * 4 + 3] * flame[L::S_PLUME * 4 + 1] <= doctest::Approx(g->height * 1e-2).epsilon(1e-5)); // (to the beaker's top)
	// the beaker's: the plume of their summed heat, hotter and further than its own alone
	MESSAGE("its plume's excess where it begins: " << vessel[L::S_MORE * 4 + 1] << " (its own alone " << mine[5] << ", summed " << ours[5] << ")");
	CHECK(vessel[L::S_MORE * 4 + 1] == doctest::Approx(ours[5]).epsilon(1e-5));
	CHECK(vessel[L::S_PLUME * 4 + 2] == doctest::Approx(ours[2]).epsilon(1e-5));
	CHECK(ours[5] > 1.5 * mine[5]);
	CHECK(ours[7] > mine[7]);
	// its heat, read back from the summed plume at heights over its top: the two sources' together
	const lab::plume::Plume p{ merged.convective_w, room_k };
	CHECK(lab::plume::check_heat(p, { ours[2] * merged.half_width_m, 0.2, 0.5 }, 1e-6).empty());
}
