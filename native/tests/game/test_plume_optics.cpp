// An electrode's plume of bubbles in the picture (GAME_SPEC §12, Stage 159): the hydrogen a cathode makes rises in a
// column about its rod, a haze of bubbles there and not across the rest of the liquid. Read from the pass's own truth:
// a pixel through the plume, beside the rod, changes with it; one through the same liquid away from it does not.
#include "lab/optics_scene.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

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

double lightness(const lab::OpticsScene &scene, int x, int y) {
	double rgb[3];
	lab::optics_truth(scene, x, y, rgb);
	return 0.2126 * rgb[0] + 0.7152 * rgb[1] + 0.0722 * rgb[2];
}

} // namespace

TEST_CASE("plume optics: a cathode's hydrogen rises in a plume about its rod: the liquid beside the rod is changed by its bubbles, away from it not at all (Stage 159)") {
	auto ui = open("data/benches/iodide_electrolysis.json");
	std::string why;
	for (const char *c : { R"({"do": "stand", "item": "anode", "in": "beaker"})", R"({"do": "stand", "item": "cathode", "in": "beaker"})", R"({"do": "lead", "a": "psu.pos", "b": "anode"})",
				 R"({"do": "lead", "a": "psu.neg", "b": "cathode"})", R"({"do": "supply", "item": "psu", "volts": 6})" }) {
		REQUIRE_MESSAGE(ui->lab().command(c, why), c << ": " << why);
	}
	REQUIRE_MESSAGE(ui->lab().run(20 * lab::TICKS_PER_SECOND, why), why);
	ui->frame(1.0 / 60.0);
	// (the mean scene: Stage 233 draws the plume's bubbles at the frame's phase, its mean this)
	lab::OpticsScene scene = ui->optics();
	scene.phase = -1.0f;
	const int body = lab::optics_body(scene, "beaker");
	REQUIRE(body >= 0);
	const auto vec = [&](int which, int k) { return static_cast<double>(scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + body * lab::optics_layout::BODY_VECS + which) * 4 + k]); };
	const double extinction = vec(8, 0), x0 = vec(8, 1), r = vec(8, 2);
	const double rx = vec(lab::optics_layout::RECT, 0), ry = vec(lab::optics_layout::RECT, 1), rw = vec(lab::optics_layout::RECT, 2), rh = vec(lab::optics_layout::RECT, 3);
	MESSAGE("the plume: ", extinction, " a cm at x ", x0, " px, ", r, " px in radius; the beaker ", rx, " to ", rx + rw, " px");
	REQUIRE(extinction > 0.0);
	CHECK(x0 > rx + 0.5 * rw); // (about the cathode, on the right)
	CHECK(x0 < rx + rw);
	// the same scene without its plume: a pixel beside the rod (past its bar, within the column) changes, one through
	// the same liquid nearer the middle does not
	lab::OpticsScene without = scene;
	for (int k = 0; k < 4; ++k) {
		without.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + body * lab::optics_layout::BODY_VECS + 8) * 4 + static_cast<size_t>(k)] = 0.0f;
	}
	const int y = static_cast<int>(std::lround(ry + 0.85 * rh));
	const int in_plume = static_cast<int>(std::lround(x0 - 0.7 * r)), away = static_cast<int>(std::lround(x0 - 1.6 * r));
	const double with_in = lightness(scene, in_plume, y), without_in = lightness(without, in_plume, y);
	const double with_away = lightness(scene, away, y), without_away = lightness(without, away, y);
	MESSAGE("through the plume ", with_in, " (without it ", without_in, "); away from it ", with_away, " (", without_away, ")");
	// (bubbles scatter nearly all forward: their haze is their extinction times 1 - g, faint at 0.1 A; their glints, what
	// shows a real plume, are not drawn: TDD 159, Open)
	CHECK(std::abs(with_in - without_in) > 1e-5);
	CHECK(with_away == doctest::Approx(without_away).epsilon(1e-9));
}
