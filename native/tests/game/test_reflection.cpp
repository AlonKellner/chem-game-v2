// Reflection traced (GAME_SPEC §12.3, Stage 78): a metal is its complex index n + ik, and what comes to it is turned
// back by Fresnel's reflectance and never goes in. Liquid mercury in a beaker, held to the closed form ray by ray, the
// pass's tracer to the truth's (O9), and what its pixels show to the truth's rays (O4 on the CPU).
#include "chem/builtin_ids.hpp"
#include "chem/optics.hpp"
#include "lab/colour.hpp"
#include "lab/contents.hpp"
#include "lab/glassware.hpp"
#include "lab/optics_scene.hpp"
#include "lab/optics_trace.hpp"

#include "sparse.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

using lab::ItemView;
using lab::OpticsScene;
using lab::SubstanceView;

namespace {

constexpr float X = 300, Y = 200, W = 90;

lab::OpticsRoom room() {
	lab::OpticsRoom r;
	r.w = r.h = 1000;
	r.bench = 0.7305;
	r.elsewhere = 0.02;
	for (int c = 0; c < 12; ++c) { // a grid, as the game draws on its wall
		r.shapes.push_back(lab::OpticsShape{ 40.0f + 60.0f * static_cast<float>(c), 0.0f, 1.0f, 1000.0f, 0.55 });
		r.shapes.push_back(lab::OpticsShape{ 0.0f, 30.0f + 60.0f * static_cast<float>(c), 1000.0f, 1.0f, 0.55 });
	}
	return r;
}

SubstanceView substance(const char *species, char phase, double mol, double g, double ml, bool wall = false) {
	SubstanceView s;
	s.species = species;
	s.phase = phase;
	s.mol = mol;
	s.g = g;
	s.ml = ml;
	s.wall = wall;
	return s;
}

// a 250 mL beaker of liquid mercury (13.534 g/mL), or of water
ItemView beaker(double ml, bool mercury) {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250);
	REQUIRE(g != nullptr);
	ItemView it;
	it.id = "beaker";
	it.kind = "vessel";
	it.glassware = "beaker";
	it.nominal_ml = 250;
	it.volume_ml = g->capacity();
	it.celsius = 20.0;
	it.liquid_ml = ml;
	it.condensed_ml = ml;
	it.contents = { mercury ? substance("mercury", 'l', ml * 13.534 / 200.59, ml * 13.534, ml) : substance("water", 'l', ml / 18.015, ml, ml), substance("glass", 's', 0.83, 50.0, 0.0, true) };
	it.wall_mm = 10.0 * g->wall;
	it.floor_mm = 10.0 * g->floor;
	return it;
}

float height_px() {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250);
	return static_cast<float>(W * g->height / (2.0 * g->widest()));
}

// the room as the game makes it (ui.cpp): a cube twice the screen's width, its edge cells black, the wall beyond the
// screen and (Stage 78) its faces ruled as the wall is, a line each way every 40 pixels
lab::OpticsRoom cube_room() {
	lab::OpticsRoom r = room();
	const double white = 0.7305, ruled = 0.55, sq = 40.0, share = 2.0 / sq - 1.0 / (sq * sq);
	r.beyond = white - share * (white - ruled);
	r.cube = 3840.0;
	r.cube_cell = 240.0;
	r.edge = 0.0;
	r.cube_x = 500.0;
	r.cube_y = 500.0;
	const double black = 1.0 - (14.0 / 16.0) * (14.0 / 16.0);
	r.front = (1.0 - black) * r.beyond;
	r.face_white = white;
	r.face_ruled = ruled;
	r.face_pitch = sq;
	r.face_line = 1.0;
	return r;
}

OpticsScene scene_of(const ItemView &item, bool cube = false) {
	lab::OpticsBody b{ &item, X, Y, W, height_px() };
	OpticsScene scene;
	lab::optics_compose(scene, cube ? cube_room() : room(), { b });
	REQUIRE(lab::check_O1(scene) == "");
	return scene;
}

// the screen's row of a height over the beaker's base (cm)
double row_of(double y_cm) {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250);
	const double cm = 2.0 * g->widest() / W;
	return Y + height_px() - y_cm / cm;
}

double level_cm(double ml) {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250);
	return lab::contents::lying(*g, 0.0, ml, 0.0, 0.0, 1).liquid_level;
}

double eye(const double a[3], const double b[3]) {
	const auto seen = [](const double c[3]) {
		return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2],
				0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	return lab::eye_difference(seen(a), seen(b));
}

} // namespace

TEST_CASE("reflection: a ray straight at liquid mercury is turned back by its complex Fresnel reflectance, in the pass and in the truth (Stage 78)") {
	const ItemView item = beaker(150.0, true);
	const OpticsScene scene = scene_of(item);
	const double y = row_of(0.5 * level_cm(150.0)), x = X + W / 2.0; // the beaker's axis, half way up the mercury
	const chem::optics::Spectrum &n_glass = chem::optics::refractive_index(chem::builtin::glass);
	const chem::optics::Spectrum &n_hg = chem::optics::refractive_index(chem::builtin::mercury), &k_hg = chem::optics::extinction_index(chem::builtin::mercury);
	for (const int nm : { 420, 550, 680 }) {
		CAPTURE(nm);
		const size_t i = static_cast<size_t>(nm - 380);
		// into the glass and out again at normal incidence, turned back by the mercury behind it between
		const double into = 1.0 - chem::optics::fresnel_reflectance(1.0, 0.0, n_glass[i], 0.0, 1.0);
		const double back = chem::optics::fresnel_reflectance(n_glass[i], 0.0, n_hg[i], k_hg[i], 1.0);
		// and what the glass takes in on the way, through its wall and back (its row's absorption per cm, as both tracers
		// read it)
		const double alpha = scene.rows[static_cast<size_t>(lab::optics_layout::WALL_ROW * lab::optics_layout::ROW) + i];
		const double expected = into * back * into * std::exp(-alpha * 2.0 * lab::glass::find("beaker", 250)->wall);
		CHECK(back > 0.69); // (glass onto mercury: less than air's 0.78, the index step smaller)
		for (const bool truth : { false, true }) {
			CAPTURE(truth);
			const lab::OpticsRay r = truth ? lab::optics_exact_ray(scene, x, y, nm) : lab::optics_ray(scene, x, y, nm);
			REQUIRE(r.bent >= 1);
			CHECK(r.chord[0] == 0.0); // it never goes into the mercury
			CHECK(r.pass[0] == doctest::Approx(expected).epsilon(1e-6));
			CHECK(!r.lands); // back toward the eye: to the room in front
		}
	}
	// over water the same ray goes through to the wall, as it always did
	const OpticsScene water = scene_of(beaker(150.0, false));
	const lab::OpticsRay w = lab::optics_ray(water, x, y, 550.0);
	CHECK(w.lands);
	CHECK(w.chord[0] > 1.0);
}

TEST_CASE("O9: through and beside a beaker of mercury, the pass's rays are the truth's (Stage 78)") {
	const ItemView item = beaker(150.0, true);
	const OpticsScene scene = scene_of(item);
	const int top = static_cast<int>(row_of(level_cm(150.0))) - 6, foot = static_cast<int>(Y + height_px()) + 1;
	CHECK(lab::check_O9(scene, static_cast<int>(X) - 2, top, static_cast<int>(X + W) + 2, foot, sparse() > 1 ? 3 : 1) == "");
}

TEST_CASE("reflection: what a beaker of mercury shows is what the truth's rays bring, across it and over its surface (Stage 78)") {
	const ItemView item = beaker(150.0, true);
	const OpticsScene scene = scene_of(item);
	const int level = static_cast<int>(row_of(level_cm(150.0))), middle = static_cast<int>(row_of(0.5 * level_cm(150.0)));
	std::vector<std::pair<int, int>> places;
	for (int d = 1; d < static_cast<int>(W) - 1; d += 4 * sparse()) {
		places.push_back({ static_cast<int>(X) + d, middle }); // across the mercury, rim to rim
	}
	places.push_back({ static_cast<int>(X + W / 2), middle }); // (and its middle, however sparsely)
	for (int d = -6; d <= 10; d += 2 * sparse()) {
		places.push_back({ static_cast<int>(X + W / 2), level + d }); // down through its surface
	}
	double worst = 0.0, grey = 0.0;
	int compared = 0;
	for (const auto &[px, py] : places) {
		if (lab::optics_cover(scene, px, py) <= 0.0) {
			continue;
		}
		double shown[3], truth[3];
		lab::optics_truth(scene, px, py, shown);
		lab::optics_area_truth(scene, px, py, 6, truth);
		double e = eye(shown, truth);
		if (e >= lab::EYE_VISIBLE) {
			// (where a pixel's rays part, a rim, the pixel is what its rays bring over the frames)
			lab::OpticsFrames settle(px, py, 1, 1);
			for (int f = 0; f < 400; ++f) {
				settle.frame(scene);
			}
			settle.colour(scene, px, py, shown);
			lab::optics_area_truth(scene, px, py, 16, truth);
			e = eye(shown, truth);
		}
		CAPTURE(px);
		CAPTURE(py);
		CHECK(e < lab::EYE_VISIBLE);
		worst = std::max(worst, e);
		if (py == middle && std::abs(px - static_cast<int>(X + W / 2)) < 4) {
			grey = (shown[0] + shown[1] + shown[2]) / 3.0;
			CHECK(std::max({ shown[0], shown[1], shown[2] }) - std::min({ shown[0], shown[1], shown[2] }) < 0.06 * grey); // neutral: mercury's reflectance is flat
		}
		++compared;
	}
	CHECK(compared > 30 / sparse());
	// the middle of the mercury: the room in front, turned back by glass and mercury, neutral grey (no colour of its own)
	CHECK(grey > 0.15);
	MESSAGE("mercury: " << compared << " pixels, the worst " << worst << " on the eye metric; its middle " << grey);
}

TEST_CASE("O28: a beaker of mercury in the room shows the room's ruled faces, where the truth's rays find them (Stage 78)") {
	const ItemView item = beaker(150.0, true);
	const OpticsScene scene = scene_of(item, true);
	const int top = static_cast<int>(row_of(level_cm(150.0))) - 6, foot = static_cast<int>(Y + height_px()) + 1, middle = static_cast<int>(row_of(0.5 * level_cm(150.0)));
	// ray by ray: the faces' places the pass puts its rays at are the truth's (O9)
	CHECK(lab::check_O9(scene, static_cast<int>(X) - 2, top, static_cast<int>(X + W) + 2, foot, sparse() > 1 ? 3 : 1) == "");
	// pixel by pixel down the mercury's middle and across it: what is shown is what the truth's rays bring
	double least = 1.0, most = 0.0, worst = 0.0;
	int compared = 0;
	std::vector<std::pair<int, int>> places;
	for (int d = 2; d < static_cast<int>(W) - 2; d += 3 * sparse()) {
		places.push_back({ static_cast<int>(X) + d, middle });
	}
	for (int y = top + 8; y < foot - 4; y += 2 * sparse()) {
		places.push_back({ static_cast<int>(X + W / 2), y });
	}
	for (const auto &[px, py] : places) {
		if (lab::optics_cover(scene, px, py) <= 0.0) {
			continue; // (beside the beaker: the wall as drawn)
		}
		double shown[3], truth[3];
		lab::OpticsFrames settle(px, py, 1, 1);
		for (int f = 0; f < 400; ++f) {
			settle.frame(scene);
		}
		settle.colour(scene, px, py, shown);
		lab::optics_area_truth(scene, px, py, 16, truth);
		const double e = eye(shown, truth);
		CAPTURE(px);
		CAPTURE(py);
		CHECK(e < lab::EYE_VISIBLE);
		worst = std::max(worst, e);
		++compared;
	}
	// down its middle, every row (the truth's alone): the front face's lines across, darker rows among lighter ones
	for (int y = top + 8; y < foot - 4; ++y) {
		double truth[3];
		lab::optics_area_truth(scene, static_cast<int>(X + W / 2), y, 4, truth);
		least = std::min(least, truth[1]);
		most = std::max(most, truth[1]);
	}
	// down its middle the mirror shows the front face's lines across: darker rows among lighter ones
	CHECK(most - least > 0.05);
	MESSAGE("mercury in the room: " << compared << " pixels, the worst " << worst << " on the eye metric; down its middle from " << least << " to " << most);
}


TEST_CASE("reflection: a thing beside a beaker of mercury and one in hand are seen in it, as the truth's rays see them (Stage 78)") {
	const ItemView item = beaker(150.0, true);
	const int middle = static_cast<int>(row_of(0.5 * level_cm(150.0)));
	// a red part's face standing beside it on the bench (a box as deep as it is wide), and a held one nearer the eye
	lab::OpticsBody beside;
	beside.shape = lab::OpticsBody::Slab;
	beside.x = X + W + 12.0f;
	beside.y = 150.0f;
	beside.w = 60.0f;
	beside.h = 200.0f;
	beside.surface = "alarm_face";
	beside.id = 7;
	lab::OpticsBody held = beside;
	held.x = X - 260.0f;
	held.w = 240.0f;
	held.y = 100.0f;
	held.h = 300.0f;
	held.layer = 1;
	held.id = 8;
	const lab::OpticsBody vessel{ &item, X, Y, W, height_px() };
	OpticsScene alone, with;
	lab::optics_compose(alone, cube_room(), { vessel });
	lab::optics_compose(with, cube_room(), { vessel, beside, held });
	REQUIRE(lab::check_O1(with) == "");
	// ray by ray, the pass's walk is the truth's
	CHECK(lab::check_O9(with, static_cast<int>(X) - 2, middle - 20, static_cast<int>(X + W) + 2, middle + 20, sparse() > 1 ? 3 : 1) == "");
	// across the mercury: where the mirror shows them, the picture changes, and what is shown is the truth
	int changed = 0, compared = 0, visible = 0;
	double worst = 0.0;
	for (int px = static_cast<int>(X) + 1; px < static_cast<int>(X + W) - 1; px += sparse()) {
		if (lab::optics_cover(with, px, middle) <= 0.0) {
			continue;
		}
		double before[3], after[3], shown[3];
		lab::optics_area_truth(alone, px, middle, 8, before);
		lab::optics_area_truth(with, px, middle, 8, after);
		changed += eye(before, after) > 2.0 ? 1 : 0;
		lab::OpticsFrames settle(px, middle, 1, 1);
		for (int f = 0; f < 400; ++f) {
			settle.frame(with);
		}
		settle.colour(with, px, middle, shown);
		const double e = eye(shown, after);
		CAPTURE(px);
		// (Stage 133, the user's sign-off: one pixel of its rim may settle visibly off, none past 12, as O4 allows: a later
		// branch's light varies a hundredfold across it and its history settles early, TDD 133's Open)
		CHECK(e < 12.0);
		visible += e >= lab::EYE_VISIBLE ? 1 : 0;
		worst = std::max(worst, e);
		++compared;
	}
	CHECK(visible <= 1);
	CHECK(changed >= 2);
	MESSAGE("mercury beside a part and under a held one: " << changed << " of " << compared << " pixels show them, the worst " << worst << " on the eye metric, " << visible << " visible");
}

TEST_CASE("reflection: a thing beside a beaker of water and one in hand are seen in its glass's first reflection, as the truth's rays see them (Stage 109)") {
	// the first clear surface a ray meets turns a share of it back along the mirror: a ray of its own, walked as a ray
	// mercury turns back is (the layers in front, then the room's faces); so what mercury shows, glass shows, faintly
	const ItemView item = beaker(150.0, false);
	const int middle = static_cast<int>(row_of(0.5 * level_cm(150.0)));
	lab::OpticsBody beside;
	beside.shape = lab::OpticsBody::Slab;
	beside.x = X + W + 12.0f;
	beside.y = 150.0f;
	beside.w = 60.0f;
	beside.h = 200.0f;
	beside.surface = "alarm_face";
	beside.id = 7;
	lab::OpticsBody held = beside;
	held.x = X - 260.0f;
	held.w = 240.0f;
	held.y = 100.0f;
	held.h = 300.0f;
	held.layer = 1;
	held.id = 8;
	const lab::OpticsBody vessel{ &item, X, Y, W, height_px() };
	OpticsScene alone, with;
	lab::optics_compose(alone, cube_room(), { vessel });
	lab::optics_compose(with, cube_room(), { vessel, beside, held });
	REQUIRE(lab::check_O1(with) == "");
	CHECK(lab::check_O9(with, static_cast<int>(X) - 2, middle - 20, static_cast<int>(X + W) + 2, middle + 20, sparse() > 1 ? 3 : 1) == "");
	int changed = 0, compared = 0;
	double worst = 0.0, most = 0.0;
	for (int px = static_cast<int>(X) + 1; px < static_cast<int>(X + W) - 1; px += sparse()) {
		if (lab::optics_cover(with, px, middle) <= 0.0) {
			continue;
		}
		double before[3], after[3], shown[3];
		lab::optics_area_truth(alone, px, middle, 8, before);
		lab::optics_area_truth(with, px, middle, 8, after);
		const double seen = eye(before, after);
		changed += seen > 1.0 ? 1 : 0;
		most = std::max(most, seen);
		lab::OpticsFrames settle(px, middle, 1, 1);
		for (int f = 0; f < 400; ++f) {
			settle.frame(with);
		}
		settle.colour(with, px, middle, shown);
		const double e = eye(shown, after);
		CAPTURE(px);
		CHECK(e < lab::EYE_VISIBLE);
		worst = std::max(worst, e);
		++compared;
	}
	CHECK(changed >= 2);
	MESSAGE("water beside a part and under a held one: " << changed << " of " << compared << " pixels show them (the most " << most << "), the worst " << worst << " on the eye metric");
}

TEST_CASE("O27: a correction's ray draws its later branch fairly: over many draws its light is the truth's, every branch summed (Stage 133)") {
	// a beaker of water and one of mercury, each beside a part and under a held one: at points across each (its face, a
	// rim), the mean of many drawn rays against the truth's ray at that point (the main ray, the first surface's mirror
	// and every later surface's branch, each walked), within the draws' own spread
	for (const bool mercury : { false, true }) {
		const ItemView item = beaker(150.0, mercury);
		const int middle = static_cast<int>(row_of(0.5 * level_cm(150.0)));
		lab::OpticsBody beside;
		beside.shape = lab::OpticsBody::Slab;
		beside.x = X + W + 12.0f;
		beside.y = 150.0f;
		beside.w = 60.0f;
		beside.h = 200.0f;
		beside.surface = "alarm_face";
		beside.id = 7;
		lab::OpticsBody held = beside;
		held.x = X - 260.0f;
		held.w = 240.0f;
		held.y = 100.0f;
		held.h = 300.0f;
		held.layer = 1;
		held.id = 8;
		const lab::OpticsBody vessel{ &item, X, Y, W, height_px() };
		OpticsScene with;
		lab::optics_compose(with, cube_room(), { vessel, beside, held });
		int compared = 0;
		double worst = 0.0;
		for (const double px : { X + 1.5, X + 4.25, X + 15.5, X + 45.5, X + W - 15.5, X + W - 4.25, X + W - 1.5 }) {
			for (const double nm : { 450.0, 600.0 }) {
				const double truth = lab::optics_point_truth(with, px, middle + 0.5, nm);
				constexpr int DRAWS = 4000;
				double sum = 0.0, squares = 0.0;
				for (int i = 0; i < DRAWS; ++i) {
					const double v = lab::optics_point_drawn(with, px, middle + 0.5, nm, (i + 0.5) / DRAWS);
					sum += v;
					squares += v * v;
				}
				const double mean = sum / DRAWS, spread = std::sqrt(std::max(squares / DRAWS - mean * mean, 0.0) / DRAWS);
				CAPTURE(mercury);
				CAPTURE(px);
				CAPTURE(nm);
				CHECK(std::fabs(mean - truth) <= 4.0 * spread + 1.0e-6 * std::max(1.0, truth));
				worst = std::max(worst, std::fabs(mean - truth) / std::max(spread, 1.0e-12));
				++compared;
			}
		}
		MESSAGE(std::string(mercury ? "mercury" : "water") << ": " << compared << " points, the worst " << worst << " of the draws' spread from the truth");
	}
}

TEST_CASE("reflection: mercury under water: the water over it bends light as water, not as half a metal (Stage 99); the mercury's band is a mirror, not a dark band (Stage 127)") {
	// 100 mL of water over 30 mL of mercury in one beaker, each its own layer
	ItemView item = beaker(130.0, false);
	const SubstanceView water_part = substance("water", 'l', 100.0 / 18.015, 100.0, 100.0), mercury_part = substance("mercury", 'l', 30.0 * 13.534 / 200.59, 30.0 * 13.534, 30.0);
	item.contents = { water_part, mercury_part, substance("glass", 's', 0.83, 50.0, 0.0, true) };
	lab::LayerView upper, lower;
	upper.liquid_ml = 100.0;
	upper.celsius = 20.0;
	// (the water holds its trace of mercury, five parts in a thousand million: atoms apart, no metal to the light)
	upper.contents = { water_part, substance("mercury", 'l', 3.0e-8, 6.0e-6, 4.4e-7) };
	upper.apart = true; // (Stage 127: it meets the mercury at a boundary, as the column says)
	lower.liquid_ml = 30.0;
	lower.celsius = 20.0;
	lower.contents = { mercury_part };
	item.layers = { upper, lower };
	const OpticsScene scene = scene_of(item);
	const OpticsScene water = scene_of(beaker(130.0, false));
	namespace layout = lab::optics_layout;
	for (const int nm : { 420, 550, 680 }) {
		CAPTURE(nm);
		const size_t i = static_cast<size_t>(nm - 380);
		// its liquid: water's index, no extinction (the mean of water and mercury by volume was half a metal's)
		CHECK(scene.rows[static_cast<size_t>(layout::LIQUID_INDEX_ROW * layout::ROW) + i] == water.rows[static_cast<size_t>(layout::LIQUID_INDEX_ROW * layout::ROW) + i]);
		CHECK(scene.rows[static_cast<size_t>(layout::LIQUID_K_ROW * layout::ROW) + i] == 0.0f);
	}
	const double x = X + W / 2.0;
	// a ray through the water over the mercury goes through to the wall, as through water alone
	const double over = row_of(0.5 * (level_cm(30.0) + level_cm(130.0)));
	const lab::OpticsRay through = lab::optics_ray(scene, x, over, 550.0), plain = lab::optics_ray(water, x, over, 550.0);
	CHECK(through.lands);
	CHECK(through.chord[0] == doctest::Approx(plain.chord[0]).scale(0.0).epsilon(1e-6));
	CHECK(through.pass[0] == doctest::Approx(plain.pass[0]).scale(0.0).epsilon(1e-3));
	CHECK(through.pass[0] > 0.5);
	// (Stage 127) the mercury's band is the mirror it is alone, at the glass: the room in front turned back, in the pass
	// and in the truth (Stage 99 drew a dark band no light crossed); through the water over it, the wall as through
	// water alone
	const int px = static_cast<int>(x), in_mercury = static_cast<int>(row_of(0.5 * level_cm(30.0))), in_water = static_cast<int>(over);
	double band[3], band_truth[3], clear[3], clear_plain[3];
	lab::optics_truth(scene, px, in_mercury, band);
	lab::optics_area_truth(scene, px, in_mercury, 6, band_truth);
	lab::optics_truth(scene, px, in_water, clear);
	lab::optics_truth(water, px, in_water, clear_plain);
	MESSAGE("through the mercury's band: " << band[0] << ", " << band[1] << ", " << band[2] << "; through the water over it: " << clear[0] << ", " << clear[1] << ", " << clear[2]);
	double alone_band[3];
	lab::optics_area_truth(scene_of(beaker(30.0, true)), px, in_mercury, 6, alone_band);
	CHECK(band_truth[1] > 0.15);
	CHECK(eye(band, band_truth) < lab::EYE_VISIBLE);
	CHECK(eye(band_truth, alone_band) < lab::EYE_VISIBLE); // (as 30 mL of mercury alone shows there)
	CHECK(eye(clear, clear_plain) < lab::EYE_VISIBLE);
	// mercury alone in a beaker is still the mirror (Stage 78)
	const OpticsScene alone = scene_of(beaker(150.0, true));
	CHECK(alone.rows[static_cast<size_t>(layout::LIQUID_K_ROW * layout::ROW) + 170] > 4.0f);
}

// ---- a vessel's liquids, each its own medium (GAME_SPEC §12.3, Stage 127)

namespace {

// a 250 mL beaker of dodecane over water over mercury, each a layer of its own (the two upper ones hold their trace of
// mercury dissolved); `apart`: whether the layers say they meet the liquid under them at a boundary, as the column says
// of liquids that do not mix
ItemView three_liquids(double oil_ml, double water_ml, double mercury_ml, bool apart = true) {
	ItemView item = beaker(oil_ml + water_ml + mercury_ml, false);
	const SubstanceView oil = substance("dodecane", 'l', oil_ml * 0.7457 / 170.33, oil_ml * 0.7457, oil_ml);
	const SubstanceView water = substance("water", 'l', water_ml / 18.015, water_ml, water_ml);
	const SubstanceView mercury = substance("mercury", 'l', mercury_ml * 13.534 / 200.59, mercury_ml * 13.534, mercury_ml);
	const SubstanceView trace = substance("mercury", 'l', 3.0e-8, 6.0e-6, 4.4e-7);
	item.contents = { oil, water, mercury, substance("glass", 's', 0.83, 50.0, 0.0, true) };
	lab::LayerView top, middle, bottom;
	top.liquid_ml = oil_ml;
	top.contents = { oil, trace };
	middle.liquid_ml = water_ml;
	middle.contents = { water, trace };
	bottom.liquid_ml = mercury_ml;
	bottom.contents = { mercury };
	top.celsius = middle.celsius = bottom.celsius = 20.0;
	top.apart = middle.apart = apart;
	item.layers = { top, middle, bottom };
	return item;
}

constexpr double OIL_ML = 40.0, WATER_ML = 60.0, MERCURY_ML = 70.0; // (the mercury deep enough to stand over the floor's fillet)

// a stratum's index and k at a wavelength, as the scene holds them (its set's rows); and the body's glass's
struct Media {
	double n = 1.0, k = 0.0;
};
Media stratum_at(const OpticsScene &scene, int j, int nm) {
	namespace layout = lab::optics_layout;
	const size_t set = static_cast<size_t>(scene.shapes_exact[static_cast<size_t>(layout::STRATA_SETS + j)]), i = static_cast<size_t>(nm - 380);
	return Media{ scene.rows[(set * layout::ROWS_PER_SET + layout::LIQUID_INDEX_ROW) * layout::ROW + i], scene.rows[(set * layout::ROWS_PER_SET + layout::LIQUID_K_ROW) * layout::ROW + i] };
}
double glass_at(const OpticsScene &scene, int nm) {
	namespace layout = lab::optics_layout;
	return scene.rows[static_cast<size_t>(layout::WALL_INDEX_ROW * layout::ROW) + static_cast<size_t>(nm - 380)];
}

// what a surface between two clear media passes, the light arriving at an angle from its normal (unpolarised)
double passes(double n1, double n2, double sine) {
	return 1.0 - chem::optics::fresnel_reflectance(n1, 0.0, n2, 0.0, std::sqrt(1.0 - sine * sine));
}

} // namespace

TEST_CASE("strata: a beaker of dodecane over water over mercury is three strata, each with its own liquid's index, their boundaries where the layers meet; what a liquid holds dissolved of another is not weighed; layers that mix are one liquid (Stage 127)") {
	namespace layout = lab::optics_layout;
	const OpticsScene scene = scene_of(three_liquids(OIL_ML, WATER_ML, MERCURY_ML));
	REQUIRE(scene.shapes_exact.size() >= static_cast<size_t>(layout::SHAPE_BLOCK) * 4);
	const double *lie = scene.shapes_exact.data();
	REQUIRE(lie[layout::STRATA_LIE] == 3.0);
	CHECK(lie[layout::STRATA_LIE + 1] == doctest::Approx(level_cm(MERCURY_ML)).scale(0.0).epsilon(2e-3));
	CHECK(lie[layout::STRATA_LIE + 2] == doctest::Approx(level_cm(MERCURY_ML + WATER_ML)).scale(0.0).epsilon(2e-3));
	CHECK(lie[15] == doctest::Approx(level_cm(MERCURY_ML + WATER_ML + OIL_ML)).scale(0.0).epsilon(2e-3));
	const chem::SpeciesTable &table = chem::builtin_species();
	const chem::optics::Spectrum &n_hg = chem::optics::refractive_index(chem::builtin::mercury), &k_hg = chem::optics::extinction_index(chem::builtin::mercury);
	const chem::optics::Spectrum &n_water = chem::optics::refractive_index(table.find("water")), &n_oil = chem::optics::refractive_index(table.find("dodecane"));
	for (const int nm : { 420, 550, 680 }) {
		CAPTURE(nm);
		const size_t i = static_cast<size_t>(nm - 380);
		CHECK(stratum_at(scene, 0, nm).n == static_cast<float>(n_hg[i]));
		CHECK(stratum_at(scene, 0, nm).k == static_cast<float>(k_hg[i]));
		CHECK(stratum_at(scene, 1, nm).n == static_cast<float>(n_water[i])); // (its trace of mercury: atoms apart)
		CHECK(stratum_at(scene, 1, nm).k == 0.0);
		CHECK(stratum_at(scene, 2, nm).n == static_cast<float>(n_oil[i]));
		CHECK(stratum_at(scene, 2, nm).k == 0.0);
	}
	CHECK(n_oil[170] > n_water[170] + 0.05);
	// layers that do not say they stand apart are one liquid, as before
	const OpticsScene mixed = scene_of(three_liquids(OIL_ML, WATER_ML, MERCURY_ML, false));
	CHECK(mixed.shapes_exact[layout::STRATA_LIE] == 0.0);
	// and a beaker of one liquid has none
	CHECK(scene_of(beaker(150.0, false)).shapes_exact[layout::STRATA_LIE] == 0.0);
}

TEST_CASE("invariant O32: straight in, each stratum is its own lens and the mercury under them a mirror at the glass: chords by Bouguer with the stratum's index, in the pass and in the truth; it fires on strata read with their mean index (Stage 127)") {
	const OpticsScene scene = scene_of(three_liquids(OIL_ML, WATER_ML, MERCURY_ML)), mixed = scene_of(three_liquids(OIL_ML, WATER_ML, MERCURY_ML, false));
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250);
	const double cm = 2.0 * g->widest() / W, m = level_cm(MERCURY_ML), w = level_cm(MERCURY_ML + WATER_ML), o = level_cm(MERCURY_ML + WATER_ML + OIL_ML);
	const double heights[3] = { 0.8 * m, 0.5 * (m + w), 0.5 * (w + o) }; // (the mercury's: where the wall stands upright)
	for (const int nm : { 420, 550, 680 }) {
		CAPTURE(nm);
		const double n_glass = glass_at(scene, nm);
		for (const bool truth : { false, true }) {
			CAPTURE(truth);
			const auto ray = [&](const OpticsScene &of, double x, double y) { return truth ? lab::optics_exact_ray(of, x, y, nm) : lab::optics_ray(of, x, y, nm); };
			for (int j = 1; j < 3; ++j) { // the water, the oil
				CAPTURE(j);
				const Media liquid = stratum_at(scene, j, nm);
				const double r = g->radius_inside(heights[j]), y = row_of(heights[j]);
				// along a diameter: four surfaces head on, by the stratum's own index
				const lab::OpticsRay axis = ray(scene, X + W / 2.0, y);
				REQUIRE(axis.bent >= 1);
				CHECK(axis.lands);
				CHECK(axis.chord[0] == doctest::Approx(2.0 * r).scale(0.0).epsilon(1e-6));
				const double through = passes(1.0, n_glass, 0.0) * passes(n_glass, liquid.n, 0.0);
				CHECK(axis.pass[0] == doctest::Approx(through * through).scale(0.0).epsilon(1e-5));
				// a distance b from the axis: n r sin i = b through its circles, so its chord is 2 sqrt(r^2 - (b / n)^2)
				const double b = 0.55 * r, chord = 2.0 * std::sqrt(r * r - (b / liquid.n) * (b / liquid.n));
				const lab::OpticsRay off = ray(scene, X + W / 2.0 + b / cm, y);
				CHECK(off.chord[0] == doctest::Approx(chord).scale(0.0).epsilon(1e-5));
				// it fires: the layers not said to stand apart, the liquid one index (their mean)
				CHECK(std::fabs(ray(mixed, X + W / 2.0 + b / cm, y).chord[0] - chord) > 1.0e-3);
			}
			// at the mercury's height: turned back at the glass by glass against mercury, never in the liquid
			const Media hg = stratum_at(scene, 0, nm);
			const lab::OpticsRay mirror = ray(scene, X + W / 2.0, row_of(heights[0]));
			REQUIRE(mirror.bent >= 1);
			CHECK(!mirror.lands);
			CHECK(mirror.chord[0] == 0.0);
			const double into = passes(1.0, n_glass, 0.0), back = chem::optics::fresnel_reflectance(n_glass, 0.0, hg.n, hg.k, 1.0);
			const double alpha = scene.rows[static_cast<size_t>(lab::optics_layout::WALL_ROW * lab::optics_layout::ROW) + static_cast<size_t>(nm - 380)];
			CHECK(mirror.pass[0] == doctest::Approx(into * back * into * std::exp(-alpha * 2.0 * g->wall)).scale(0.0).epsilon(1e-5));
		}
	}
}

TEST_CASE("invariant O32: a ray aslant down the beaker bends at each boundary by Snell and is turned back by the mercury with the reflectance from water, not from air: what it passes, its chord, the way it leaves, in the pass's tracer and the truth's; it fires on strata read with their mean index (Stage 127)") {
	namespace layout = lab::optics_layout;
	const OpticsScene scene = scene_of(three_liquids(OIL_ML, WATER_ML, MERCURY_ML)), mixed = scene_of(three_liquids(OIL_ML, WATER_ML, MERCURY_ML, false));
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250);
	const double *lie = scene.shapes_exact.data();
	const double m = lie[layout::STRATA_LIE + 1], w = lie[layout::STRATA_LIE + 2], o = lie[15]; // the levels as drawn
	const Media hg = stratum_at(scene, 0, 550), water = stratum_at(scene, 1, 550), oil = stratum_at(scene, 2, 550);
	const double n_glass = glass_at(scene, 550), n_body = scene.rows[static_cast<size_t>(layout::LIQUID_INDEX_ROW * layout::ROW) + 170];
	// in the plane through the axis, 45 degrees down, from beside the beaker: through the wall over the liquid, down
	// through the oil and the water to the mercury, back up through both and out through the far wall
	const double s = std::sqrt(0.5);
	const double from[3] = { -(g->widest() + 1.0), o + 1.6, 0.0 }, heading[3] = { s, -s, 0.0 };
	// the wall's two surfaces keep the ray's slope (parallel, air on both sides); a level surface keeps n times its
	// way across
	const double wall = passes(1.0, n_glass, s) * passes(n_glass, 1.0, s / n_glass);
	const double in_oil = s / oil.n, in_water = s / water.n;
	const double levels = passes(1.0, oil.n, s) * passes(oil.n, water.n, in_oil);
	const double turned = chem::optics::fresnel_reflectance(water.n, 0.0, hg.n, hg.k, std::sqrt(1.0 - in_water * in_water));
	const double expected = wall * levels * turned * levels * wall;
	const double chord = 2.0 * ((o - w) / std::sqrt(1.0 - in_oil * in_oil) + (w - m) / std::sqrt(1.0 - in_water * in_water));
	// (the reflectance from water is not the one from air: what the closed form holds the tracers to)
	CHECK(std::fabs(turned - chem::optics::fresnel_reflectance(1.0, 0.0, hg.n, hg.k, s)) > 0.02);
	CHECK(turned == doctest::Approx(0.73).epsilon(0.02));
	// the pass's tracer
	const lab::OpticsPassage p = lab::optics_passage(scene, 0, from, heading, n_glass, n_body, false);
	CHECK(!p.solid);
	CHECK(p.pass == doctest::Approx(expected).scale(0.0).epsilon(1e-5));
	CHECK(p.chord == doctest::Approx(chord).scale(0.0).epsilon(1e-5));
	CHECK(p.toward[0] == doctest::Approx(s).epsilon(1e-6));
	CHECK(p.toward[1] == doctest::Approx(s).epsilon(1e-6));
	CHECK(std::fabs(p.toward[2]) < 1.0e-6);
	// the truth's
	lab::trace::Inside inside;
	inside.liquid = true;
	inside.liquid_level = o;
	inside.slug_count = 3;
	inside.slugs[0] = lab::trace::Slug{ m, true, hg.n, 0.0, hg.k };
	inside.slugs[1] = lab::trace::Slug{ w, true, water.n, 0.0, 0.0 };
	inside.slugs[2] = lab::trace::Slug{ o, true, oil.n, 0.0, 0.0 };
	const std::array<double, lab::trace::MAX_MEDIA> index{ 1.0, n_glass, n_body, 1.0 };
	const lab::trace::Landing l = lab::trace::trace(lab::trace::revolved_of(*g), lab::trace::Vec3{ from[0], from[1], from[2] }, lab::trace::Vec3{ heading[0], heading[1], heading[2] }, 1.0e9, index, &inside);
	CHECK(!l.solid);
	CHECK(l.mismatched == 0);
	CHECK(l.pass == doctest::Approx(expected).scale(0.0).epsilon(1e-9));
	CHECK(l.chord[lab::trace::CORE] == doctest::Approx(chord).scale(0.0).epsilon(1e-9));
	CHECK(l.slug[0] == 0.0); // it never goes into the mercury
	CHECK(l.slug[1] == doctest::Approx(2.0 * (w - m) / std::sqrt(1.0 - in_water * in_water)).scale(0.0).epsilon(1e-9));
	CHECK(l.slug[2] == doctest::Approx(2.0 * (o - w) / std::sqrt(1.0 - in_oil * in_oil)).scale(0.0).epsilon(1e-9));
	CHECK(l.toward.x == doctest::Approx(s).epsilon(1e-9));
	CHECK(l.toward.y == doctest::Approx(s).epsilon(1e-9));
	CHECK(l.pass + l.absorbed + l.turned == doctest::Approx(1.0).epsilon(1e-12)); // (O22: what is turned away and taken in is counted)
	// it fires: the layers not said to stand apart (one liquid of their mean index, no mirror under it)
	const lab::OpticsPassage one = lab::optics_passage(mixed, 0, from, heading, n_glass, mixed.rows[static_cast<size_t>(layout::LIQUID_INDEX_ROW * layout::ROW) + 170], false);
	CHECK((one.solid || std::fabs(one.chord - chord) > 1.0e-3));
	lab::trace::Inside plain = inside;
	plain.slug_count = 0;
	const lab::trace::Landing q = lab::trace::trace(lab::trace::revolved_of(*g), lab::trace::Vec3{ from[0], from[1], from[2] }, lab::trace::Vec3{ heading[0], heading[1], heading[2] }, 1.0e9, index, &plain);
	CHECK(std::fabs(q.pass - expected) > 1.0e-3);
}

TEST_CASE("O9, O15: through a beaker of dodecane over water over mercury, upright and tipped, the pass's rays are the truth's, and in single precision its own (Stage 127)") {
	const ItemView item = three_liquids(OIL_ML, WATER_ML, MERCURY_ML);
	const int foot = static_cast<int>(Y + height_px()) + 1, top = static_cast<int>(row_of(level_cm(OIL_ML + WATER_ML + MERCURY_ML))) - 6;
	{
		const OpticsScene scene = scene_of(item);
		const std::string held = lab::check_O9(scene, static_cast<int>(X) - 2, top, static_cast<int>(X + W) + 2, foot, sparse() > 1 ? 3 : 1);
		CHECK_MESSAGE(held == "", held);
		const std::string single = lab::check_O15(scene);
		CHECK_MESSAGE(single == "", single);
	}
	{
		// tipped a fifth of a radian about its right lip: its boundaries level in the room, aslant in its frame
		lab::OpticsBody b{ &item, X, Y, W, height_px() };
		b.angle = 0.2f;
		b.pivot_x = X + W;
		b.pivot_y = Y;
		OpticsScene scene;
		lab::optics_compose(scene, room(), { b });
		REQUIRE(lab::check_O1(scene) == "");
		REQUIRE(scene.shapes_exact[lab::optics_layout::STRATA_LIE] == 3.0);
		const float *rect = &scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + lab::optics_layout::RECT) * 4];
		const std::string held = lab::check_O9(scene, static_cast<int>(rect[0]) - 2, static_cast<int>(rect[1]) + 20, static_cast<int>(rect[0] + rect[2]) + 2, static_cast<int>(rect[1] + rect[3]) + 2, sparse() > 1 ? 4 : 2);
		CHECK_MESSAGE(held == "", held);
		const std::string single = lab::check_O15(scene);
		CHECK_MESSAGE(single == "", single);
	}
}

TEST_CASE("strata: what a beaker of dodecane over water over mercury shows is what the truth's rays bring: down its middle through every boundary and across each liquid; the mercury's band a mirror of the room, neutral, not a dark band (Stage 127)") {
	const ItemView item = three_liquids(OIL_ML, WATER_ML, MERCURY_ML);
	const OpticsScene scene = scene_of(item, true);
	const double m = level_cm(MERCURY_ML), w = level_cm(MERCURY_ML + WATER_ML), o = level_cm(MERCURY_ML + WATER_ML + OIL_ML);
	std::vector<std::pair<int, int>> places;
	for (const double h : { 0.5 * m, 0.5 * (m + w), 0.5 * (w + o) }) {
		for (int d = 3; d < static_cast<int>(W) - 3; d += 12 * sparse()) {
			places.push_back({ static_cast<int>(X) + d, static_cast<int>(row_of(h)) }); // across each liquid
		}
	}
	for (int y = static_cast<int>(row_of(o)) - 4; y < static_cast<int>(row_of(0.0)) - 6; y += 5 * sparse()) {
		places.push_back({ static_cast<int>(X + W / 2), y }); // down its middle
	}
	double worst = 0.0;
	int compared = 0;
	for (const auto &[px, py] : places) {
		if (lab::optics_cover(scene, px, py) <= 0.0) {
			continue;
		}
		double shown[3], truth[3];
		lab::OpticsFrames settle(px, py, 1, 1);
		for (int f = 0; f < 400; ++f) {
			settle.frame(scene);
		}
		settle.colour(scene, px, py, shown);
		lab::optics_area_truth(scene, px, py, 16, truth);
		const double e = eye(shown, truth);
		CAPTURE(px);
		CAPTURE(py);
		CHECK(e < lab::EYE_VISIBLE);
		worst = std::max(worst, e);
		++compared;
	}
	CHECK(compared > 12 / sparse());
	// the mercury's middle: the room in front turned back by glass and mercury, neutral (Stage 99 drew a dark band there)
	double mirror[3], clear[3];
	lab::optics_area_truth(scene, static_cast<int>(X + W / 2), static_cast<int>(row_of(0.5 * m)), 8, mirror);
	lab::optics_area_truth(scene, static_cast<int>(X + W / 2), static_cast<int>(row_of(0.5 * (m + w))), 8, clear);
	const double grey = (mirror[0] + mirror[1] + mirror[2]) / 3.0;
	CHECK(grey > 0.15);
	CHECK(std::max({ mirror[0], mirror[1], mirror[2] }) - std::min({ mirror[0], mirror[1], mirror[2] }) < 0.06 * grey);
	MESSAGE("three liquids: " << compared << " pixels, the worst " << worst << " on the eye metric; the mercury's middle " << grey << ", the water's " << (clear[0] + clear[1] + clear[2]) / 3.0);
}
