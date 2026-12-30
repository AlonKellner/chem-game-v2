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
#include "lab/ui.hpp"

#include "part.hpp"
#include "sparse.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
#include <string>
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
	CHECK(scene.shapes_exact[static_cast<size_t>(0 * SHAPE_BLOCK * 4 + WITHIN_LIE)] == -1.0); // (one stands in it)
	CHECK(scene.shapes_exact[static_cast<size_t>(1 * SHAPE_BLOCK * 4 + WITHIN_LIE)] == 1.0 + 0.0 + 1024.0); // (Stage 114: of the beaker's complex, one deep)
	// standing in nothing that is given, it stands in nothing
	bodies[1].within = 5;
	lab::optics_compose(scene, room(), bodies);
	CHECK(scene.shapes_exact[static_cast<size_t>(0 * SHAPE_BLOCK * 4 + WITHIN_LIE)] == 0.0);
	CHECK(scene.shapes_exact[static_cast<size_t>(1 * SHAPE_BLOCK * 4 + WITHIN_LIE)] == 0.0);
}

TEST_CASE("next body: a complex's bodies are together in the scene, its outermost first, in whatever order they are given (Stage 652)") {
	// a beaker standing in a bath that the bench lists after it, with other things given between and about them (their prints)
	const ItemView b = beaker(150.0), t = tube(10.0, 0.1), apart = tube(5.0, 0.2);
	const std::vector<OpticsBody> pair = bath(b, t, -0.22f * W);
	OpticsBody bar;
	bar.shape = OpticsBody::Bar;
	bar.surface = "glass";
	bar.x0 = X + 10;
	bar.x1 = X + 30;
	bar.y0 = bar.y1 = Y + 20;
	bar.size = 2;
	OpticsBody alone{ &apart, X + 3 * W, Y, pair[1].w, pair[1].h };
	std::vector<int> order{ 0, 1, 2, 3 }; // (0 the beaker, 1 the tube in it, 2 the bar, 3 a tube apart)
	const double x = pair[1].x + 0.6 * pair[1].w, y = pair[1].y + 0.93 * pair[1].h; // (in the tube's liquid, in the beaker's)
	do {
		CAPTURE(order[0]);
		CAPTURE(order[1]);
		CAPTURE(order[2]);
		CAPTURE(order[3]);
		std::vector<OpticsBody> given;
		int at[4] = {};
		for (int k = 0; k < 4; ++k) {
			at[order[static_cast<size_t>(k)]] = k;
			given.push_back(order[static_cast<size_t>(k)] < 2 ? pair[static_cast<size_t>(order[static_cast<size_t>(k)])] : order[static_cast<size_t>(k)] == 2 ? bar : alone);
		}
		given[static_cast<size_t>(at[1])].within = at[0];
		OpticsScene scene;
		lab::optics_compose(scene, room(), given);
		using namespace lab::optics_layout;
		const int outer = scene.body_slot[static_cast<size_t>(at[0])], inner = scene.body_slot[static_cast<size_t>(at[1])];
		CHECK(inner == outer + 1); // (the pass finds a complex as its first and the bodies after it)
		CHECK(lab::check_O53(scene) == "");
		CHECK(scene.shapes_exact[static_cast<size_t>(outer * SHAPE_BLOCK * 4 + WITHIN_LIE)] == -1.0);
		CHECK(scene.shapes_exact[static_cast<size_t>(inner * SHAPE_BLOCK * 4 + WITHIN_LIE)] == 1.0 + outer + 1024.0);
		// what a ray meets there: the beaker, then the tube in it
		for (const bool truth : { true, false }) {
			CAPTURE(truth);
			const lab::OpticsRay low = truth ? lab::optics_exact_ray(scene, x, y, 550.0) : lab::optics_ray(scene, x, y, 550.0);
			CHECK(low.bent >= 2);
			CHECK(low.body[0] == outer);
			CHECK(low.body[1] == inner);
		}
	} while (std::next_permutation(order.begin(), order.end()));
}

namespace {

// Fresnel's transmittance at normal incidence, from n1 to n2
double through(double n1, double n2) {
	const double r = (n1 - n2) / (n1 + n2);
	return 1.0 - r * r;
}

// a row of a set of the scene's spectra, at a wavelength
double row_of(const OpticsScene &scene, int body, int row, int nm) {
	using namespace lab::optics_layout;
	const size_t set = static_cast<size_t>(scene.table[static_cast<size_t>(HEADER_VECS + body * BODY_VECS + SET) * 4]);
	return scene.rows[(set * ROWS_PER_SET + static_cast<size_t>(row)) * ROW + static_cast<size_t>(nm - 380)];
}

// the screen's row of a height over the beaker's base (cm)
double row_at_cm(double y_cm) {
	return Y + beaker_h() - y_cm / cm_per_px();
}

} // namespace

TEST_CASE("O29: straight through a test tube standing at a beaker's axis, each surface passes by the media on its two sides and each liquid takes its own chord (Stage 83)") {
	const ItemView b = beaker(150.0), t = tube(10.0, 0.1);
	OpticsScene scene;
	lab::optics_compose(scene, room(), bath(b, t));
	REQUIRE(lab::check_O1(scene) == "");
	using namespace lab::optics_layout;
	const lab::glass::Vessel &bg = beaker_glass(), &tg = tube_glass();
	const double y_b = 2.5, y_t = y_b - bg.floor; // (cm up the beaker, and up the tube standing on its inside floor)
	REQUIRE(y_t > 0.5 * tg.diameter); // (above the tube's round floor: its wall upright)
	REQUIRE(y_b < lab::contents::lying(bg, 0.0, 150.0, 0.0, 0.0, 1).liquid_level);
	const double x = X + W / 2, y = row_at_cm(y_b);
	for (const int nm : { 420, 550, 680 }) {
		CAPTURE(nm);
		const double n_glass = row_of(scene, 0, WALL_INDEX_ROW, nm), n_water = row_of(scene, 0, LIQUID_INDEX_ROW, nm);
		const double n_tube = row_of(scene, 1, WALL_INDEX_ROW, nm), n_solution = row_of(scene, 1, LIQUID_INDEX_ROW, nm);
		const double alpha_b = row_of(scene, 0, WALL_ROW, nm), alpha_t = row_of(scene, 1, WALL_ROW, nm);
		// the beaker's four surfaces: air and glass, glass and water, and back; the tube's: water and glass, glass and
		// its solution, and back; each glass's two walls
		const double beaker_pass = through(1.0, n_glass) * through(n_glass, n_water) * through(n_water, n_glass) * through(n_glass, 1.0) * std::exp(-alpha_b * 2.0 * (bg.radius_outside(y_b) - bg.radius_inside(y_b)));
		const double tube_pass = through(n_water, n_tube) * through(n_tube, n_solution) * through(n_solution, n_tube) * through(n_tube, n_water) * std::exp(-alpha_t * 2.0 * (tg.radius_outside(y_t) - tg.radius_inside(y_t)));
		const double beaker_chord = 2.0 * (bg.radius_inside(y_b) - tg.radius_outside(y_t)), tube_chord = 2.0 * tg.radius_inside(y_t);
		for (const bool truth : { true, false }) {
			CAPTURE(truth);
			const lab::OpticsRay r = truth ? lab::optics_exact_ray(scene, x, y, nm) : lab::optics_ray(scene, x, y, nm);
			REQUIRE(r.bent == 2);
			CHECK(r.body[0] == 0);
			CHECK(r.body[1] == 1);
			CHECK(r.pass[0] == doctest::Approx(beaker_pass).epsilon(1e-6));
			CHECK(r.pass[1] == doctest::Approx(tube_pass).epsilon(1e-6));
			CHECK(r.chord[0] == doctest::Approx(beaker_chord).epsilon(1e-7));
			CHECK(r.chord[1] == doctest::Approx(tube_chord).epsilon(1e-7));
			CHECK(r.lands);
			// straight through (a body's rectangle is the scene's in single precision: the tube's axis stands within a
			// float's rounding of the beaker's, and its scale with it)
			CHECK(std::fabs(r.x - x) < 1e-4);
		}
		// it fires on the tube traced with air around it: standing in nothing, on the layer nearer the eye (Stage 71)
		std::vector<OpticsBody> apart = bath(b, t);
		apart[1].within = -1;
		apart[1].layer = 1;
		OpticsScene before;
		lab::optics_compose(before, room(), apart);
		const lab::OpticsRay a = lab::optics_exact_ray(before, x, y, nm);
		REQUIRE(a.bent == 2);
		CHECK(std::fabs(a.pass[0] - tube_pass) > 1e-3); // (its glass from air turns away more than from water)
		CHECK(std::fabs(a.chord[1] - beaker_chord) > 1e-3); // (the beaker's water counted where the tube stands)
	}
}


namespace {

// the rows the bath reaches: the tube's top (above the beaker's rim) to the beaker's foot
int bath_top() {
	const float th = static_cast<float>(tube_glass().height / cm_per_px()), floor_px = static_cast<float>(beaker_glass().floor / cm_per_px());
	return static_cast<int>(Y + beaker_h() - floor_px - th) - 2;
}

int bath_foot() {
	return static_cast<int>(Y + beaker_h()) + 2;
}

// two test tubes crossing at different depths on the bench: one standing (copper sulfate), one lying across it behind
// it (`depth` pixels further from the eye), turned a quarter about its middle
std::vector<OpticsBody> crossing(const ItemView &up, const ItemView &lying, float depth) {
	const lab::glass::Vessel &tg = tube_glass();
	const float tw = static_cast<float>(2.0 * tg.widest() / cm_per_px()), th = static_cast<float>(tg.height / cm_per_px());
	const float cx = 600.0f, cy = 300.0f;
	OpticsBody a{ &up, cx - tw / 2, cy - th / 2, tw, th };
	OpticsBody b{ &lying, cx - tw / 2, cy - th / 2, tw, th };
	b.angle = static_cast<float>(0.5 * 3.14159265358979);
	b.pivot_x = cx;
	b.pivot_y = cy;
	b.depth = depth;
	return { a, b };
}

double eye(const double a[3], const double b[3]) {
	const auto seen = [](const double c[3]) {
		return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2],
				0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	return lab::eye_difference(seen(a), seen(b));
}

} // namespace

TEST_CASE("O9: through a test tube standing in a beaker of water, seen through the beaker, in its water, over it and above the rim, the pass's rays are the truth's (Stage 83)") {
	const ItemView b = beaker(150.0), t = tube(10.0, 0.1);
	OpticsScene scene;
	lab::optics_compose(scene, room(), bath(b, t));
	REQUIRE(lab::check_O1(scene) == "");
	CHECK(lab::check_O9(scene, static_cast<int>(X) - 2, bath_top(), static_cast<int>(X + W) + 2, bath_foot(), 2 * sparse()) == "");
	// and with the tube off the beaker's axis, as the lab stands a first one (Stage 71: a little left of its middle)
	OpticsScene off;
	lab::optics_compose(off, room(), bath(b, t, -0.22f * W));
	CHECK(lab::check_O9(off, static_cast<int>(X) - 2, bath_top(), static_cast<int>(X + W) + 2, bath_foot(), 3 * sparse()) == "");
}

TEST_CASE("O15: through a test tube standing in a beaker of water, the pass's rays in single precision are its rays in double (Stage 83)") {
	const ItemView b = beaker(150.0), t = tube(10.0, 0.1);
	OpticsScene scene;
	lab::optics_compose(scene, room(), bath(b, t, -0.22f * W));
	CHECK(lab::check_O15(scene) == "");
}

TEST_CASE("O9: two test tubes crossing at different depths, the pass's rays are the truth's, behind and in front (Stage 83)") {
	const ItemView up = tube(10.0, 0.1), lying = tube(0.0, 0.0);
	for (const float depth : { 30.0f, -30.0f }) {
		CAPTURE(depth);
		OpticsScene scene;
		lab::optics_compose(scene, room(), crossing(up, lying, depth));
		REQUIRE(lab::check_O1(scene) == "");
		const lab::glass::Vessel &tg = tube_glass();
		const int half = static_cast<int>(0.5 * tg.height / cm_per_px()) + 2;
		// across where they cross, and along each
		CHECK(lab::check_O9(scene, 600 - half, 300 - 14, 600 + half, 300 + 14, 2 * sparse()) == "");
		CHECK(lab::check_O9(scene, 600 - 14, 300 - half, 600 + 14, 300 + half, 2 * sparse()) == "");
		CHECK(lab::check_O15(scene) == "");
		// the one behind is seen through the one in front where they cross: a ray straight in at the crossing meets both
		const lab::OpticsRay r = lab::optics_ray(scene, 600.5, 300.5, 550.0);
		CHECK(r.bent == 2);
		CHECK(r.body[0] == (depth > 0.0f ? 0 : 1));
	}
}

// ctest: parts 2
TEST_CASE("O16: a test tube standing in a beaker of water settles in single precision on what it settles on in double, and on what its rays bring (Stage 83)") {
	const ItemView b = beaker(150.0), t = tube(10.0, 0.1);
	OpticsScene scene;
	lab::optics_compose(scene, room(), bath(b, t, -0.22f * W));
	const int x0 = static_cast<int>(X) - 2, y0 = bath_top(), x1 = static_cast<int>(X + W) + 2, y1 = bath_foot(), step = 2 * sparse();
	const int w = (x1 - x0) / step, h = (y1 - y0) / step;
	lab::OpticsFrames exact(x0, y0, w, h, 16.0, step), single(x0, y0, w, h, 16.0, step, true);
	int frames = 0;
	for (; frames < 600 && (frames < 8 || exact.asked() > 0.0 || single.asked() > 0.0); ++frames) {
		exact.frame(scene);
		single.frame(scene);
	}
	double stats[4] = {};
	CHECK(lab::check_O16(exact, single, scene, x0, y0, x0 + w * step, y0 + h * step, step, stats) == "");
	MESSAGE(stats[0] << " pixels of bodies, " << stats[1] << " visibly apart in single precision after " << frames << " frames, the worst " << stats[2]);
	// what is shown is the truth's: its own rays, 8 by 8 over each pixel (some pixels, by part)
	double worst = 0.0, sum = 0.0;
	int compared = 0, visible = 0;
	size_t counted = 0;
	for (int row = 0; row < h; row += 3) {
		for (int col = 0; col < w; col += 3) {
			const int x = x0 + col * step, y = y0 + row * step;
			if (lab::optics_cover(scene, x, y) <= 0.0 || !part().mine(counted++)) {
				continue;
			}
			double shown[3], truth[3];
			exact.colour(scene, x, y, shown);
			lab::optics_area_truth(scene, x, y, 8, truth);
			const double e = eye(shown, truth);
			visible += e > lab::EYE_VISIBLE ? 1 : 0;
			worst = std::max(worst, e);
			sum += e;
			++compared;
		}
	}
	CHECK(compared > 50 / sparse() / part().count);
	CHECK(visible * 50 <= compared); // (a rim's chaotic rays: one in fifty at most)
	CHECK(sum / compared < 1.5);
	MESSAGE(compared << " pixels of a tube in a beaker against 64 rays each: " << visible << " visibly off, the worst " << worst << ", the mean " << sum / compared);
}

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

} // namespace

// (Stage 1674) 420 to 890 s a part on one thread beside others, once past its 900 s: its frames on two
// ctest: threads 2
// ctest: parts 3
TEST_CASE("next body: the freezing point's ice bath with both its tubes stood in it, on the screen, shows what the truth's rays bring through the bath and the tubes in it (Stage 83)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/freezing_point.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (const char *tube : { "water", "solution" }) {
		REQUIRE_MESSAGE(ui->lab().command(std::string(R"({"do": "stand", "item": ")") + tube + R"(", "in": "bath"})", why), why);
	}
	ui->frame(1.0 / 60.0);
	const OpticsScene &scene = ui->optics();
	const int bath = lab::optics_body(scene, "bath"), water = lab::optics_body(scene, "water"), solution = lab::optics_body(scene, "solution");
	REQUIRE(bath >= 0);
	using namespace lab::optics_layout;
	CHECK(scene.shapes_exact[static_cast<size_t>(water * SHAPE_BLOCK * 4 + WITHIN_LIE)] == 1.0 + bath + 1024.0); // (Stage 114: of bath's complex, standing one deep)
	CHECK(scene.shapes_exact[static_cast<size_t>(solution * SHAPE_BLOCK * 4 + WITHIN_LIE)] == 1.0 + bath + 1024.0);
	// the bath's rectangle, and the tubes' above it
	const float *rect = &scene.table[static_cast<size_t>(HEADER_VECS + bath * BODY_VECS + RECT) * 4];
	const float *tube = &scene.table[static_cast<size_t>(HEADER_VECS + water * BODY_VECS + RECT) * 4];
	const int x0 = static_cast<int>(rect[0]) - 2, x1 = static_cast<int>(rect[0] + rect[2]) + 2, y0 = static_cast<int>(tube[1]) - 2, y1 = static_cast<int>(rect[1] + rect[3]) + 2;
	// a ray straight in through a tube where it stands in the bath's ice water meets the bath, then the tube (in both
	// tracers); lower down, the crushed ice is the bath's sediment, which ends a ray before it reaches the tube
	const double tx = tube[0] + 0.5 * tube[2], ty = rect[1] + 0.12 * rect[3];
	for (const bool truth : { true, false }) {
		const lab::OpticsRay r = truth ? lab::optics_exact_ray(scene, tx, ty, 550.0) : lab::optics_ray(scene, tx, ty, 550.0);
		CAPTURE(truth);
		REQUIRE(r.bent >= 2);
		CHECK(r.body[0] == bath);
		CHECK(r.body[1] == water);
	}
	// (O9 over the bath: its own case below, once, on four threads; Stage 1100)
	const int step = sparse(), w = (x1 - x0) / step, h = (y1 - y0) / step; // (every pixel: the bath at the bench's half scale, Stage 134)
	lab::OpticsFrames exact(x0, y0, w, h, 16.0, step);
	for (int f = 0; f < 600 && (f < 8 || exact.asked() > 0.0); ++f) {
		exact.frame(scene);
	}
	double worst = 0.0, sum = 0.0;
	int compared = 0, visible = 0;
	size_t counted = 0;
	for (int row = 0; row < h; row += 3) {
		for (int col = 0; col < w; col += 3) {
			const int x = x0 + col * step, y = y0 + row * step;
			if (lab::optics_cover(scene, x, y) <= 0.0 || !part().mine(counted++)) {
				continue;
			}
			double shown[3], truth[3];
			exact.colour(scene, x, y, shown);
			lab::optics_area_truth(scene, x, y, 8, truth);
			const double e = eye(shown, truth);
			visible += e > lab::EYE_VISIBLE ? 1 : 0;
			worst = std::max(worst, e);
			sum += e;
			++compared;
		}
	}
	CHECK(compared > 50 / sparse() / part().count);
	CHECK(visible * 50 <= compared);
	CHECK(sum / compared < 1.5);
	MESSAGE(compared << " pixels of an ice bath with two tubes in it against 64 rays each: " << visible << " visibly off, the worst " << worst << ", the mean " << sum / compared);
}

// (Stage 1100) O9 over the ice bath with both its tubes: every ray of the case above, once, its rows on four threads (a
// part of the case above was 550 s alone, past 900 s beside others: each part had judged every ray again)
// ctest: threads 4
TEST_CASE("O9: the freezing point's ice bath with both its tubes stood in it: the pass's rays are the truth's (Stage 83)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/freezing_point.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (const char *tube : { "water", "solution" }) {
		REQUIRE_MESSAGE(ui->lab().command(std::string(R"({"do": "stand", "item": ")") + tube + R"(", "in": "bath"})", why), why);
	}
	ui->frame(1.0 / 60.0);
	const OpticsScene &scene = ui->optics();
	const int bath = lab::optics_body(scene, "bath"), water = lab::optics_body(scene, "water");
	REQUIRE(bath >= 0);
	using namespace lab::optics_layout;
	const float *rect = &scene.table[static_cast<size_t>(HEADER_VECS + bath * BODY_VECS + RECT) * 4];
	const float *tube = &scene.table[static_cast<size_t>(HEADER_VECS + water * BODY_VECS + RECT) * 4];
	const int x0 = static_cast<int>(rect[0]) - 2, x1 = static_cast<int>(rect[0] + rect[2]) + 2, y0 = static_cast<int>(tube[1]) - 2, y1 = static_cast<int>(rect[1] + rect[3]) + 2;
	int64_t excused = 0;
	CHECK(lab::check_O9(scene, x0, y0, x1, y1, 4 * sparse(), nullptr, &excused) == "");
	MESSAGE("O9 over the ice bath: " << excused << " rays magnified past any tracer, excused only as far as the truth's own moves (Stage 530, 1100)");
}

// (Stage 1100, the user's q1062) Stage 530's rule for a ray's passing and chords: the one ray of the ice bath found thrown
// 1.4e-3 past its chord's thousandth, (917, 699) at 550 nm, is the truth's ray still where the truth's own moves its chord
// 0.23 cm for a millionth of a pixel aside; one off by more than that fires, and so does a ray not magnified at 1e-3
TEST_CASE("O9: a ray's passing and chords magnified past any tracer are excused only as far as the truth's own move, a millionth of a pixel aside (Stage 1100)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/freezing_point.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (const char *tube : { "water", "solution" }) {
		REQUIRE_MESSAGE(ui->lab().command(std::string(R"({"do": "stand", "item": ")") + tube + R"(", "in": "bath"})", why), why);
	}
	ui->frame(1.0 / 60.0);
	const OpticsScene &scene = ui->optics();
	// (Stage 779: the bench seen closer by default, the ray found at (917, 699) at Stage 1100's view is elsewhere) the first
	// pixel of the bath, row by row, with a ray excused: found by the row, then by halving it
	int px = -1, py = -1;
	{
		const int body = lab::optics_body(scene, "bath");
		REQUIRE(body >= 0);
		using namespace lab::optics_layout;
		const float *r = &scene.table[static_cast<size_t>(HEADER_VECS + body * BODY_VECS + RECT) * 4];
		const int bx0 = static_cast<int>(r[0]), bx1 = static_cast<int>(r[0] + r[2]), by0 = static_cast<int>(r[1]), by1 = static_cast<int>(r[1] + r[3]);
		for (int y = by0; y < by1 && py < 0; ++y) {
			int64_t n = 0;
			lab::check_O9(scene, bx0, y, bx1, y + 1, 1, nullptr, &n);
			if (n < 1) {
				continue;
			}
			int a = bx0, b = bx1; // [a, b) holds one
			while (b - a > 1) {
				const int m = (a + b) / 2;
				int64_t k = 0;
				lab::check_O9(scene, a, y, m, y + 1, 1, nullptr, &k);
				(k >= 1 ? b : a) = m;
			}
			px = a;
			py = y;
		}
	}
	REQUIRE_MESSAGE(px >= 0, "no ray of the ice bath excused");
	int64_t excused = 0;
	const std::string said = lab::check_O9(scene, px, py, px + 1, py + 1, 1, nullptr, &excused);
	MESSAGE("the pixel at (" << px << ", " << py << "): \"" << said << "\", " << excused << " of its rays excused");
	CHECK((said == "" || said.find("O9: of ") == 0));
	CHECK(excused >= 1);
	// its chord a centimetre longer than the truth's: past what the truth's own ray moves
	const auto far_off = [](const OpticsScene &of, double x, double y, double nm) {
		lab::OpticsRay r = lab::optics_ray(of, x, y, nm);
		for (int k = 0; k < r.bent && k < 3; ++k) {
			r.chord[k] += 1.0;
		}
		return r;
	};
	CHECK(lab::check_O9(scene, px, py, px + 1, py + 1, 1, far_off).find("O9: the ray at") == 0);
	// every chord longer by two thousandths of itself (of a centimetre, where it is shorter): an ordinary ray, not
	// magnified, fires at the thousandth as before
	const auto longer = [](const OpticsScene &of, double x, double y, double nm) {
		lab::OpticsRay r = lab::optics_ray(of, x, y, nm);
		for (int k = 0; k < r.bent && k < 3; ++k) {
			r.chord[k] += 0.002 * std::max(std::fabs(r.chord[k]), 1.0);
		}
		return r;
	};
	const int bath = lab::optics_body(scene, "bath");
	REQUIRE(bath >= 0);
	using namespace lab::optics_layout;
	const float *rect = &scene.table[static_cast<size_t>(HEADER_VECS + bath * BODY_VECS + RECT) * 4];
	const int cx = static_cast<int>(rect[0] + 0.5f * rect[2]), cy = static_cast<int>(rect[1] + 0.7f * rect[3]);
	const std::string longer_said = lab::check_O9(scene, cx - 8, cy - 8, cx + 8, cy + 8, 4, longer);
	CHECK_MESSAGE(longer_said.find("O9: the ray at") == 0, longer_said);
}

TEST_CASE("O9: a ray guided round the ice bath's glass and its crushed ice, its landing magnified a million times, is the truth's to a millionth of a pixel of the screen, and one a hundred-thousandth off is not (Stage 530)") {
	// Since Stage 490 crushed ice is seen through: rays that ended in it go on, round the bath's wall and out. Their landing
	// moves a million pixels and more a pixel of the screen, and between a pixel's two sides it goes other ways: O9 read no
	// slope there, and held them to the wall's twenty-thousandth.
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/freezing_point.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (const char *tube : { "water", "solution" }) {
		REQUIRE_MESSAGE(ui->lab().command(std::string(R"({"do": "stand", "item": ")") + tube + R"(", "in": "bath"})", why), why);
	}
	ui->frame(1.0 / 60.0);
	const OpticsScene &scene = ui->optics();
	const int bath = lab::optics_body(scene, "bath");
	REQUIRE(bath >= 0);
	using namespace lab::optics_layout;
	const float *rect = &scene.table[static_cast<size_t>(HEADER_VECS + bath * BODY_VECS + RECT) * 4];
	const int x0 = static_cast<int>(rect[0]) - 2, x1 = static_cast<int>(rect[0] + rect[2]) + 2, top = static_cast<int>(rect[1]), bottom = static_cast<int>(rect[1] + rect[3]);
	const auto off = [](const OpticsScene &of, double x, double y, double nm) { return lab::optics_ray(of, x + 1.0e-5, y + 1.0e-5, nm); };
	int magnified = 0, held = 0, compared = 0, fired = 0;
	for (int y = top; y < bottom; ++y) {
		for (int x = x0; x < x1; ++x) {
			// (a pixel whose middle's red ray lands half a pixel and more further on for a millionth of a pixel)
			const lab::OpticsRay here = lab::optics_exact_ray(scene, x + 0.5, y + 0.5, 700.0), by = lab::optics_exact_ray(scene, x + 0.5, y + 0.5 + 1.0e-6, 700.0);
			if (!here.lands || !by.lands || here.route[0] != by.route[0] || here.route[1] != by.route[1] || std::max(std::fabs(here.x - by.x), std::fabs(here.y - by.y)) < 0.5) {
				continue;
			}
			++magnified;
			// (one pixel's six rays: the share of them let go another way is the whole picture's, so a pixel with one says so)
			const std::string said = lab::check_O9(scene, x, y, x + 1, y + 1, 1);
			held += said == "" || said.find("O9: of ") == 0 ? 1 : 0;
			// and the same ray started off its place: where it still goes the truth's way (another way's landing is not compared:
			// O9 counts those, one in a hundred over a picture), O9 fires
			const lab::OpticsRay wrong = off(scene, x + 0.5, y + 0.5, 700.0);
			if (wrong.lands && wrong.bent == here.bent && wrong.route[0] == here.route[0] && wrong.route[1] == here.route[1]) {
				++compared;
				fired += lab::check_O9(scene, x, y, x + 1, y + 1, 1, off).find("O9: the ray at") == 0 ? 1 : 0;
			}
		}
	}
	MESSAGE(magnified << " pixels of the bath whose ray is magnified 500,000 times and more: " << held << " held; of " << compared << " that go the same way a hundred-thousandth of a pixel off, O9 fires on " << fired);
	CHECK(magnified >= 10);
	CHECK(held == magnified);
	CHECK(compared >= 3);
	CHECK(fired == compared);
}

// ctest: parts 4
TEST_CASE("O53: on every bench, and with each vessel stood in each other that takes it, a vessel before the eye is met by the rays aimed at it; and O53 fires on one its complex has lost (Stage 652)") {
	const nlohmann::json catalogue = nlohmann::json::parse(read("data/experiments.json"));
	std::set<std::string> benches;
	for (const nlohmann::json &e : catalogue["experiments"]) {
		if (e.contains("bench")) {
			benches.insert(e.at("bench").get<std::string>());
		}
	}
	size_t counted = 0;
	int vessels = 0, pairs = 0, fired = 0;
	for (const std::string &bench : benches) {
		if (!part().mine(counted++)) {
			continue;
		}
		CAPTURE(bench);
		std::string why;
		const std::string text = read("data/" + bench);
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(text, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->frame(1.0 / 60.0);
		int asked = 0;
		CHECK(lab::check_O53(ui->optics(), &asked) == "");
		vessels += asked;
		std::vector<std::string> ids;
		for (const ItemView &it : ui->lab().view().items) {
			if (it.kind == "vessel" && it.place == "bench") {
				ids.push_back(it.id);
			}
		}
		for (size_t a = 0; a < ids.size(); ++a) {
			for (size_t b = 0; b < ids.size(); ++b) {
				if (a == b || !ui->lab().command(R"({"do": "stand", "item": ")" + ids[a] + R"(", "in": ")" + ids[b] + "\"}", why)) {
					continue;
				}
				CAPTURE(ids[a]);
				CAPTURE(ids[b]);
				ui->frame(1.0 / 60.0);
				const OpticsScene &scene = ui->optics();
				CHECK(lab::check_O53(scene) == "");
				++pairs;
				using namespace lab::optics_layout;
				const int outer = lab::optics_body(scene, ids[b]);
				if (outer >= 0 && scene.shapes_exact[static_cast<size_t>(outer * SHAPE_BLOCK * 4 + WITHIN_LIE)] < -0.5 && fired == 0) {
					OpticsScene lost = scene; // (its complex says nothing follows it)
					const size_t at = static_cast<size_t>(outer * SHAPE_BLOCK * 4 + WITHIN_LIE);
					lost.shapes_exact[at] = 0.0;
					lost.shapes[at] = 0.0f;
					fired += lab::check_O53(lost).find("O53") == 0 ? 1 : 0;
				}
				ui = lab::Ui::open(text, why); // (the bench as it was)
				REQUIRE_MESSAGE(ui != nullptr, why);
				ui->frame(1.0 / 60.0);
			}
		}
	}
	MESSAGE(vessels << " vessels on their benches, " << pairs << " stood in another");
	CHECK(vessels > 0);
	CHECK(pairs > 0);
	CHECK(fired > 0);
}

TEST_CASE("tear: a body's turns are counted in a row over the screen's frames one after another: one turned after a still scene, or after a frame whose scene stood unmade, counts from one again, as one that stood, and a scene composed again within its frame is no new one (Stage 1759)") {
	// (GAME_SPEC §12.3 "What moves is shown where it is": turned) the count a turned carry says caps how long a pixel's state
	// has slipped from its part (carry_slipped): a pause in the hand ends it, else the first frame after the pause would mark
	// every pixel the waits of the pause put far behind
	const ItemView b = beaker(150.0);
	OpticsScene scene;
	const auto turned = [&](float angle, bool again = false) {
		scene.frame += again ? 0 : 1; // (the screen's frame, as Ui::frame counts it)
		std::vector<OpticsBody> bodies{ OpticsBody{ &b, X, Y, W, beaker_h() } };
		bodies[0].angle = angle;
		bodies[0].pivot_x = X + W / 2;
		bodies[0].pivot_y = Y + beaker_h();
		lab::optics_compose(scene, room(), bodies);
	};
	const auto turning = [&]() {
		using namespace lab::optics_layout;
		int n = 0;
		for (int c = 0; c < std::min(static_cast<int>(scene.table[static_cast<size_t>(CARRY_BASE) * 4]), CARRY_MOST); ++c) {
			const float *v = &scene.table[static_cast<size_t>(CARRY_BASE + 1 + c) * 4];
			if (std::abs(v[3] - CARRY_TURNED) < 1.0) {
				n = static_cast<int>(std::lround((v[0] - std::floor(v[0])) * TURNING_PARTS));
			}
		}
		return n;
	};
	turned(0.0f);
	turned(0.0f);
	for (int k = 1; k <= 5; ++k) { // (the self-test: turned in a row, the count goes up)
		turned(0.01f * static_cast<float>(k));
		CHECK(turning() == k);
	}
	turned(0.01f * 5.0f); // a pause: the scene still (the same angle, to the bit), its carries the last one's
	turned(0.01f * 5.0f);
	turned(0.06f);
	CHECK(turning() == 1);
	turned(0.07f);
	CHECK(turning() == 2);
	turned(0.07f, true); // composed again within its frame (a host asking twice): the same scene
	CHECK(turning() == 2);
	turned(0.08f);
	CHECK(turning() == 3);
	++scene.frame; // a frame whose scene stood unmade, as the screen's while the view moves
	turned(0.09f);
	CHECK(turning() == 1);
}

TEST_CASE("tear: a scene's frame is the screen's picture: a replay running two frames to a picture counts one a picture, so a body turned through it turns in a row, and a picture asked twice in its frame counts none (Stage 1759)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/freezing_point.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	const uint64_t first = ui->optics().frame;
	for (uint64_t k = 1; k <= 3; ++k) {
		ui->frame(1.0 / 120.0); // (two frames run to a picture: a replay at 2x, a 120 Hz recording on a 60 Hz screen)
		ui->frame(1.0 / 120.0);
		CHECK(ui->optics().frame == first + k);
		CHECK(ui->optics().frame == first + k); // (asked again within its frame: no new picture)
	}
}
