// A ray's next body (GAME_SPEC §12.3, Stage 83): a body's own depth, a body standing in another traced inside it as
// one group (where the ray is, the innermost body it is in), and a ray leaving a group going on to the nearest group of
// its layer. A test tube of copper sulfate solution standing in a beaker of water, held to the closed form (O29) and
// the pass's tracer to the truth's (O9, O15, O16); two cylinders crossing at different depths.
#include "chem/builtin_ids.hpp"
#include "chem/optics.hpp"
#include "lab/colour.hpp"
#include "lab/contents.hpp"
#include "lab/glassware.hpp"
#include "lab/optics_scene.hpp"

#include "sparse.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <vector>

using lab::ItemView;
using lab::OpticsBody;
using lab::OpticsScene;
using lab::SubstanceView;

namespace {

constexpr float X = 300, Y = 200, W = 90; // the beaker's rectangle: its left, its top, its width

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

const lab::glass::Vessel &beaker_glass() {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250);
	REQUIRE(g != nullptr);
	return *g;
}

const lab::glass::Vessel &tube_glass() {
	const lab::glass::Vessel *g = lab::glass::find("test_tube", 18);
	REQUIRE(g != nullptr);
	return *g;
}

// a 250 mL beaker of water
ItemView beaker(double ml) {
	const lab::glass::Vessel &g = beaker_glass();
	ItemView it;
	it.id = "beaker";
	it.kind = "vessel";
	it.glassware = "beaker";
	it.nominal_ml = 250;
	it.volume_ml = g.capacity();
	it.celsius = 20.0;
	it.liquid_ml = ml;
	it.condensed_ml = ml;
	it.contents = { substance("water", 'l', ml / 18.015, ml, ml), substance("glass", 's', 0.83, 50.0, 0.0, true) };
	it.wall_mm = 10.0 * g.wall;
	it.floor_mm = 10.0 * g.floor;
	return it;
}

// an 18 mL test tube (ISO 4142) of copper sulfate solution, `molar` mol/L
ItemView tube(double ml, double molar) {
	const lab::glass::Vessel &g = tube_glass();
	ItemView it;
	it.id = "tube";
	it.kind = "vessel";
	it.glassware = "test_tube";
	it.nominal_ml = 18;
	it.volume_ml = g.capacity();
	it.celsius = 20.0;
	it.liquid_ml = ml;
	it.condensed_ml = ml;
	it.contents = { substance("water", 'l', ml / 18.015, ml, ml), substance("copper_sulfate_aq", 'a', molar * ml / 1000.0, molar * ml / 1000.0 * 159.6, 0.0),
		substance("glass", 's', 0.4, 25.0, 0.0, true) };
	it.wall_mm = 10.0 * g.wall;
	it.floor_mm = 10.0 * g.floor;
	return it;
}

// the scale every body is drawn at: the beaker's (cm a pixel)
double cm_per_px() {
	return 2.0 * beaker_glass().widest() / W;
}

float beaker_h() {
	return static_cast<float>(beaker_glass().height / cm_per_px());
}

// the beaker on the bench, and the tube standing on its inside floor, its axis `off` pixels from the beaker's
std::vector<OpticsBody> bath(const ItemView &b, const ItemView &t, float off = 0.0f, int layer = 0) {
	const lab::glass::Vessel &tg = tube_glass();
	const float tw = static_cast<float>(2.0 * tg.widest() / cm_per_px()), th = static_cast<float>(tg.height / cm_per_px());
	const float floor_px = static_cast<float>(beaker_glass().floor / cm_per_px());
	OpticsBody outer{ &b, X, Y, W, beaker_h() };
	OpticsBody inner{ &t, X + W / 2 + off - tw / 2, Y + beaker_h() - floor_px - th, tw, th };
	inner.within = 0;
	inner.layer = layer; // (on the beaker's layer whatever it is given)
	return { outer, inner };
}

} // namespace

TEST_CASE("next body: a body standing in another is on its layer at its depth, its index in the shapes' head (Stage 83)") {
	const ItemView b = beaker(150.0), t = tube(10.0, 0.1);
	std::vector<OpticsBody> bodies = bath(b, t, 0.0f, 1);
	bodies[0].depth = 12.0f;
	OpticsScene scene;
	lab::optics_compose(scene, room(), bodies);
	REQUIRE(lab::check_O1(scene) == "");
	using namespace lab::optics_layout;
	REQUIRE(scene.table[0] == 2.0f);
	for (int k = 0; k < 2; ++k) {
		CAPTURE(k);
		CHECK(scene.table[static_cast<size_t>(HEADER_VECS + k * BODY_VECS + REFRACT) * 4 + 1] == 0.0f); // the beaker's layer
		CHECK(scene.shapes_exact[static_cast<size_t>(k * SHAPE_BLOCK * 4 + DEPTH_LIE)] == 12.0);
	}
	CHECK(scene.shapes_exact[static_cast<size_t>(0 * SHAPE_BLOCK * 4 + WITHIN_LIE)] == 0.0);
	CHECK(scene.shapes_exact[static_cast<size_t>(1 * SHAPE_BLOCK * 4 + WITHIN_LIE)] == 1.0); // (the beaker, and one more)
	// standing in nothing that is given, it stands in nothing
	bodies[1].within = 5;
	lab::optics_compose(scene, room(), bodies);
	CHECK(scene.shapes_exact[static_cast<size_t>(1 * SHAPE_BLOCK * 4 + WITHIN_LIE)] == 0.0);
}
