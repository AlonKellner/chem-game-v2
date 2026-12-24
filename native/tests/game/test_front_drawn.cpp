// A front between two layers drawn (GAME_SPEC §6, §12.1, Stage 955): the front Stage 909 holds on a column's link is
// drawn as its profile, each layer's colour running on into the other's by the error function about their boundary, its
// scale 2 sqrt(D age) as the gradient across a split vessel's (Stage 112); a boundary of liquids that do not mix stays
// a step. The pass's own the truth's (O2), the scene's rows in their ranges (O1).
#include "chem/optics.hpp"
#include "lab/colour.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

namespace L = lab::optics_layout;

// a beaker of green nickel sulfate solution set out over blue copper sulfate solution (the layers bench's, Stage 47),
// alone on a bench drawn at twice the default's scale (Stage 134's grid, as the divider's profile test), its front
// some pixels wide in an hour
const char *const GREEN_OVER_BLUE = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [13, 7], "layers": [
		{"water": {"g": 80.0}, "nickel_sulfate_aq": {"mol": 0.064}},
		{"water": {"g": 80.0}, "copper_sulfate_aq": {"mol": 0.112}}]}]})";

// and dodecane set out over the blue: liquids that do not mix
const char *const OIL_OVER_BLUE = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [13, 7], "layers": [
		{"dodecane": {"g": 30.0}},
		{"water": {"g": 80.0}, "copper_sulfate_aq": {"mol": 0.112}}]}]})";

lab::ItemView item(lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return lab::ItemView{};
}

void wait(lab::Ui &ui, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(R"({"do": "wait", "seconds": )" + std::to_string(seconds) + "}", why), why);
}

// a body's band table (its own set's BANDS_ROW)
float *band_table(lab::OpticsScene &scene, int body) {
	const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
	return &scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::BANDS_ROW) * L::ROW)];
}

lab::CieLab seen(const lab::OpticsScene &scene, int x, int y) {
	double rgb[3];
	lab::optics_truth(scene, x, y, rgb);
	return lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
			0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
}

double delta(const lab::CieLab &a, const lab::CieLab &b) {
	return std::sqrt((a.l - b.l) * (a.l - b.l) + (a.a - b.a) * (a.a - b.a) + (a.b - b.b) * (a.b - b.b));
}

} // namespace

TEST_CASE("front: a fresh front between two layers that mix has a half-width, growing as the square root of its age; set out it is none (Stage 955)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(GREEN_OVER_BLUE, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::ItemView v = item(ui->lab(), "beaker");
	REQUIRE(v.layers.size() == 2);
	CHECK(v.layers[0].front_mm == 0.0); // (set out: its link made now)
	CHECK(v.layers[1].front_mm == 0.0); // (the lowest: nothing under it)
	wait(*ui, 600.0);
	v = item(ui->lab(), "beaker");
	REQUIRE(v.layers.size() == 2);
	const double ten = v.layers[0].front_mm;
	wait(*ui, 1800.0);
	v = item(ui->lab(), "beaker");
	REQUIRE(v.layers.size() == 2);
	const double forty = v.layers[0].front_mm;
	MESSAGE("the front's half-width: " << ten << " mm at ten minutes, " << forty << " mm at forty (as sqrt(t): twice)");
	CHECK(ten > 0.1);
	CHECK(v.layers[1].front_mm == 0.0);
	CHECK(forty / ten == doctest::Approx(2.0).epsilon(0.03)); // (its D drifting as the two exchange: within 3 %)
}

TEST_CASE("front: on the screen a front between two layers runs from one's colour into the other's by its error function, no row's step past a quarter of the two's difference; drawn as a step, it steps; the pass's own the truth's (Stage 955)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(GREEN_OVER_BLUE, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	wait(*ui, 7200.0); // two hours
	ui->frame(0.0);
	const lab::ItemView v = item(ui->lab(), "beaker");
	REQUIRE(v.layers.size() == 2);
	lab::OpticsScene scene = ui->optics();
	REQUIRE(lab::check_O1(scene) == "");
	const int body = lab::optics_body(scene, "beaker");
	REQUIRE(body >= 0);
	// (its colour read with its rays straight through its liquid, as Stage 455's test reads it: its index steps at the
	// boundary still, and bends them, O39)
	{
		const size_t flag = static_cast<size_t>(body * L::SHAPE_BLOCK * 4 + L::SURFACE_LIE + 3);
		scene.lies[flag] = scene.shapes_exact[flag] = 0.0;
		scene.shapes[flag] = 0.0f;
	}
	const float *t = band_table(scene, body);
	REQUIRE(t[0] == 2.0f);
	const float *under = t + 1, *over = t + 1 + L::BAND_STRIDE;
	const double l = -over[4]; // (its scale, cm)
	REQUIRE(l > 0.0);
	CHECK(under[5] == over[4]); // (the front under the top band the one over the bottom's)
	const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
	const double cm = scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + 1) * 4 + 1]; // (a pixel)
	const double boundary = over[1];
	MESSAGE("two hours on: the front's half-width " << v.layers[0].front_mm << " mm, drawn at a scale of " << l << " cm (" << l / cm << " px), its boundary at " << boundary << " cm");
	REQUIRE(l / cm >= 4.0); // (the claim's own conditions: the profile some pixels wide)
	// down its column at its left (clear of the print on its right), each row's colour from the step's far side to its
	// near: each layer's own at its middle, and every row from 3 l under the boundary to 3 l over it
	const int x = static_cast<int>(rect[0] + rect[2] / 2.0f - rect[2] * 0.15f);
	const auto row_of = [&](double level) { return static_cast<int>(std::floor(rect[1] + rect[3] - level / cm)); };
	lab::OpticsScene stepped = scene;
	{
		float *s = band_table(stepped, body);
		s[1 + 5] = s[1 + L::BAND_STRIDE + 4] = 0.0f;
	}
	REQUIRE(lab::check_O1(stepped) == "");
	const auto steepest = [&](const lab::OpticsScene &of) {
		double most = 0.0;
		for (int y = row_of(boundary + 3.0 * l); y < row_of(boundary - 3.0 * l); ++y) {
			most = std::max(most, delta(seen(of, x, y), seen(of, x, y + 1)));
		}
		return most;
	};
	const double apart = delta(seen(scene, x, row_of(under[3])), seen(scene, x, row_of(over[3])));
	const double drawn = steepest(scene), step = steepest(stepped);
	MESSAGE("the two layers' colours Delta E " << apart << " apart; the steepest row to row " << drawn << " drawn as the front, " << step << " as a step");
	CHECK(drawn <= 0.25 * apart);
	CHECK(step >= 0.6 * apart); // (the check fires on a step)
	// each layer's own colour at its middle, as before
	CHECK(delta(seen(scene, x, row_of(under[3])), seen(stepped, x, row_of(under[3]))) < 0.02 * apart);
	CHECK(delta(seen(scene, x, row_of(over[3])), seen(stepped, x, row_of(over[3]))) < 0.02 * apart);
	for (const int y : { row_of(boundary) - 1, row_of(boundary), row_of(boundary) + 1 }) {
		CHECK(lab::check_O2(scene, x, y) == "");
	}
}

TEST_CASE("front: a boundary of liquids that do not mix has no front, and is drawn a step (Stage 955)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(OIL_OVER_BLUE, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	wait(*ui, 600.0);
	ui->frame(0.0);
	const lab::ItemView v = item(ui->lab(), "beaker");
	REQUIRE(v.layers.size() == 2);
	CHECK(v.layers[0].apart);
	CHECK(v.layers[0].front_mm == 0.0);
	lab::OpticsScene scene = ui->optics();
	REQUIRE(lab::check_O1(scene) == "");
	const float *t = band_table(scene, lab::optics_body(scene, "beaker"));
	REQUIRE(t[0] >= 2.0f);
	for (int k = 0; k < static_cast<int>(t[0]); ++k) {
		CHECK(t[1 + L::BAND_STRIDE * k + 4] >= 0.0f);
		CHECK(t[1 + L::BAND_STRIDE * k + 5] >= 0.0f);
	}
}
