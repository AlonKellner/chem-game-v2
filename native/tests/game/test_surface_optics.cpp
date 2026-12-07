// A liquid's surface as a shape, in the picture (GAME_SPEC §11, §12.3, Stage 165): a vessel's scene carries its
// liquid's edge, the truth's rays and the pass's meet it at the same places, and the rows it stands in change.
#include "lab/contents.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

namespace L = lab::optics_layout;

std::unique_ptr<lab::Ui> open(const char *bench) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + bench);
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	return ui;
}

// a body's place on the screen and what lies in it
struct Seen {
	int body = -1;
	double x = 0.0, y = 0.0, w = 0.0, h = 0.0; // its rectangle, px
	double cm = 0.0; // px a cm
	const double *lie = nullptr;
	// the screen's row of a height (cm up its frame, from its foot) on its axis
	double row(double up_cm) const { return y + h - up_cm * cm; }
};

Seen seen(const lab::OpticsScene &scene, const char *id) {
	Seen out;
	out.body = lab::optics_body(scene, id);
	REQUIRE(out.body >= 0);
	const auto vec = [&](int which, int k) { return static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + out.body * L::BODY_VECS + which) * 4 + static_cast<size_t>(k)]); };
	out.x = vec(L::RECT, 0);
	out.y = vec(L::RECT, 1);
	out.w = vec(L::RECT, 2);
	out.h = vec(L::RECT, 3);
	out.lie = &scene.shapes_exact[static_cast<size_t>(out.body) * L::SHAPE_BLOCK * 4];
	return out;
}

// the scene with a body's surface level, as it was drawn before Stage 165
lab::OpticsScene levelled(const lab::OpticsScene &scene, int body) {
	lab::OpticsScene out = scene;
	for (int k = 0; k < 12; ++k) {
		const size_t at = static_cast<size_t>(body) * L::SHAPE_BLOCK * 4 + static_cast<size_t>(L::SURFACE_LIE + k);
		out.shapes_exact[at] = 0.0;
		out.shapes[at] = 0.0f;
	}
	return out;
}

double lightness(const lab::OpticsScene &scene, double x, double y) {
	double rgb[3];
	lab::optics_truth(scene, static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y)), rgb);
	return 0.2126 * rgb[0] + 0.7152 * rgb[1] + 0.0722 * rgb[2];
}

} // namespace

TEST_CASE("surface optics: a beaker of water's scene carries its meniscus, 3.86 mm up its wall all round (Stage 165)") {
	auto ui = open("data/benches/boiling.json");
	ui->frame(1.0 / 60.0);
	const lab::OpticsScene &scene = ui->optics();
	const Seen beaker = seen(scene, "beaker");
	const double *surface = beaker.lie + L::SURFACE_LIE;
	CHECK(beaker.lie[14] == 2.0); // it holds liquid, whose surface has a shape nowhere under its level
	CHECK(surface[0] == 1.0); // an edge about the level's cut
	const lab::glass::Vessel *made = lab::glass::find("beaker", 250.0);
	REQUIRE(made != nullptr);
	const double grain = 2.0 * made->widest() / beaker.w / 64.0;
	CHECK(surface[6] * 10.0 == doctest::Approx(3.86).epsilon(0.01));
	CHECK(surface[8] == surface[6]);
	CHECK(surface[7] >= surface[6]);
	CHECK(std::fabs(surface[4] - lab::contents::cut(*made, 0.0, beaker.lie[15]).half) < 2.0 * grain);
	// and its level is lower than a level surface's by what the edge holds
	double condensed_ml = 0.0;
	for (const lab::ItemView &item : ui->lab().view().items) {
		condensed_ml = item.id == "beaker" ? item.condensed_ml : condensed_ml;
	}
	REQUIRE(condensed_ml > 0.0);
	const double plain = lab::contents::lying(*made, 0.0, condensed_ml, 0.0, 0.0, 1).liquid_level;
	CHECK(beaker.lie[15] < plain);
	CHECK(plain - beaker.lie[15] < 0.05);
}

TEST_CASE("surface optics: O9, through a meniscus the pass's rays and the truth's go the same way (Stage 165)") {
	auto ui = open("data/benches/boiling.json");
	ui->frame(1.0 / 60.0);
	const lab::OpticsScene &scene = ui->optics();
	const Seen beaker = seen(scene, "beaker");
	const double px_per_cm = 1.0 / static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + beaker.body * L::BODY_VECS + L::FORM) * 4 + 1]); // (the scene holds cm a pixel)
	REQUIRE(px_per_cm > 0.0);
	const double *surface = beaker.lie + L::SURFACE_LIE;
	const double level = beaker.lie[15], high = surface[6];
	// rows from under the level to over the edge's top, across the beaker: each ray by both tracers
	int through = 0, differ = 0;
	for (double up = level - 0.3; up <= level + high + 0.3; up += 0.037) {
		for (double across = 0.06; across < 0.95; across += 0.089) {
			const double x = beaker.x + across * beaker.w, y = beaker.y + beaker.h - up * px_per_cm;
			const lab::OpticsRay pass = lab::optics_ray(scene, x, y, 550.0), truth = lab::optics_exact_ray(scene, x, y, 550.0);
			CAPTURE(up - level);
			CAPTURE(across);
			CHECK(pass.lands == truth.lands);
			CHECK(pass.bent == truth.bent);
			if (pass.lands && truth.lands) {
				// (Stage 215) to 1e-5 of the way the ray goes: one leaving the edge almost along it lands thousands of
				// pixels off, where that is more than 1e-3 (the foot on the glass: 1.7e-3 at 2223 px)
				const double far = std::hypot(truth.x - x, truth.y - y), within = std::max(1e-3, 1e-5 * far);
				CHECK(std::fabs(pass.x - truth.x) < within);
				CHECK(std::fabs(pass.y - truth.y) < within);
				CHECK(std::fabs(pass.chord[0] - truth.chord[0]) < 1e-4);
			}
			++through;
			// (and the edge is in their way: a level surface's ray goes another)
			const lab::OpticsRay flat = lab::optics_exact_ray(levelled(scene, beaker.body), x, y, 550.0);
			differ += flat.lands != truth.lands || std::fabs(flat.y - truth.y) > 1e-3 || std::fabs(flat.chord[0] - truth.chord[0]) > 1e-3 ? 1 : 0;
		}
	}
	CHECK(through > 100);
	CHECK(differ > 20);
}

TEST_CASE("surface optics: the rows a meniscus stands in show it; the rows well over and under it are as a level surface's (Stage 165)") {
	auto ui = open("data/benches/boiling.json");
	ui->frame(1.0 / 60.0);
	const lab::OpticsScene &scene = ui->optics();
	const Seen beaker = seen(scene, "beaker");
	const lab::OpticsScene flat = levelled(scene, beaker.body);
	const double px_per_cm = 1.0 / static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + beaker.body * L::BODY_VECS + L::FORM) * 4 + 1]); // (the scene holds cm a pixel)
	const double level = beaker.lie[15], high = beaker.lie[L::SURFACE_LIE + 6];
	const double x = beaker.x + 0.5 * beaker.w;
	const auto row = [&](double up) { return beaker.y + beaker.h - up * px_per_cm; };
	// in the middle of the edge's height, on the beaker's axis: the eye looks through the edge at the near wall and
	// at the far one, where a level surface leaves air
	CHECK(std::fabs(lightness(scene, x, row(level + 0.5 * high)) - lightness(flat, x, row(level + 0.5 * high))) > 1e-4);
	// a centimetre over the edge's top and a centimetre under the level, nothing has changed
	CHECK(lightness(scene, x, row(level + high + 1.0)) == doctest::Approx(lightness(flat, x, row(level + high + 1.0))).epsilon(1e-9));
	CHECK(lightness(scene, x, row(level - 1.0)) == doctest::Approx(lightness(flat, x, row(level - 1.0))).epsilon(1e-6));
}

TEST_CASE("surface optics: the round-bottomed flask's bench: a little water and a little mercury lie as pools on its round floor, a test tube's gram of water climbs its wall as a cap, and the pass's rays through them go as the truth's (Stage 215)") {
	auto ui = open("data/benches/round_flask.json");
	ui->frame(1.0 / 60.0);
	const lab::OpticsScene &scene = ui->optics();
	for (const char *id : { "water_flask", "mercury_flask", "tube" }) {
		CAPTURE(std::string(id));
		const Seen flask = seen(scene, id);
		const double *surface = flask.lie + L::SURFACE_LIE;
		const bool pool = std::string(id) != "tube";
		CHECK(surface[0] == (pool ? 2.0 : 1.0)); // a pool: the liquid ends at its footprint
		CHECK(flask.lie[14] == (pool ? 3.0 : 2.0));
		CHECK((pool ? surface[6] < 0.0 : surface[6] > 0.0)); // its edge down to its foot, or up the wall
		CHECK(surface[4] > 0.0);
		CHECK(surface[7] <= surface[4]); // (no wider than its footprint: a tube's a cap to its axis)
		if (pool) {
			CHECK(lab::check_O9(scene, static_cast<int>(flask.x), static_cast<int>(flask.y), static_cast<int>(flask.x + flask.w), static_cast<int>(flask.y + flask.h), 2) == "");
			continue;
		}
		// the tube's: every ray lands where the truth's does, through as much liquid; a few that graze its edge are
		// counted by the two tracers through other surfaces on the way (their routes: docs/TDD_215_ONE_SURFACE.md, Open)
		int rays = 0, other_routes = 0;
		for (int y = static_cast<int>(flask.y); y < static_cast<int>(flask.y + flask.h); y += 2) {
			for (int x = static_cast<int>(flask.x); x < static_cast<int>(flask.x + flask.w); x += 2) {
				for (const double nm : { 400.0, 550.0, 700.0 }) {
					const lab::OpticsRay pass = lab::optics_ray(scene, x + 0.5, y + 0.5, nm), truth = lab::optics_exact_ray(scene, x + 0.5, y + 0.5, nm);
					++rays;
					REQUIRE(pass.lands == truth.lands);
					REQUIRE(pass.bent == truth.bent);
					other_routes += pass.route[0] != truth.route[0] ? 1 : 0;
					if (pass.lands) {
						const double far = std::hypot(truth.x - x, truth.y - y), within = std::max(1e-3, 1e-5 * far);
						CHECK(std::fabs(pass.x - truth.x) < within);
						CHECK(std::fabs(pass.y - truth.y) < within);
					}
					for (int k = 0; k < pass.bent; ++k) {
						CHECK(std::fabs(pass.chord[k] - truth.chord[k]) < 1e-6);
						CHECK(std::fabs(pass.pass[k] - truth.pass[k]) < 1e-6);
					}
				}
			}
		}
		MESSAGE("the tube: ", other_routes, " of ", rays, " rays by other routes");
		CHECK(other_routes * 50 < rays);
	}
}
