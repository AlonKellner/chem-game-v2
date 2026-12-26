// The wall under a kept beam (Stage 201; GAME_SPEC §12.3, §18: O35): a beam's fixed estimate reads the wall under its
// footprint at every step of every band, which is its geometry's, not its colour's; so a kept beam keeps those walls,
// and a re-colouring reads them back. Held here: what a re-colouring reads is, value for value, the estimate with every
// wall found afresh; a change of colour alone finds no wall again; a change of the bands' edges (the light's energy)
// writes them again; and O35 fires on a wall changed in a record and on stale walls taken for the steps read now.
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

constexpr int STEP = 8;
namespace L = lab::optics_layout;

// the cost play's bench at its settled mark
lab::OpticsScene settled_scene() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "settled"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	// (Stage 779; inbox q507 A) the bench's glass seen closer, the room from 1x zoomed 2x about the flask: since Stage 679
	// these counts took Supplies pinned open, the cabinet's vessels drawn by the pass, which since the mockup are tiles
	ui->whole_view();
	float fx = 0, fy = 0;
	REQUIRE(ui->locate("item:flask", fx, fy));
	ui->zoom(fx, fy, 2.0f);
	ui->frame(1.0 / 120.0);
	REQUIRE_MESSAGE(reach::cut_off(*ui, "item:flask").empty(), reach::cut_off(*ui, "item:flask")); // (Stage 1607)
	return ui->optics();
}

// every body's colour changed as the scene's composing changes it: its rows of light, and its content's tag
lab::OpticsScene dyed(const lab::OpticsScene &scene, float by) {
	lab::OpticsScene out = scene;
	const size_t row = static_cast<size_t>(L::ROW), set_rows = static_cast<size_t>(L::ROWS_PER_SET) * row;
	const int count = static_cast<int>(out.table[0]);
	for (int b = 0; b < count; ++b) {
		const size_t set = static_cast<size_t>(out.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::SET) * 4]);
		if ((set + 1) * set_rows <= out.rows.size()) {
			for (size_t i = 0; i < row; ++i) {
				out.rows[set * set_rows + i] *= by; // (its liquid's optical depth)
			}
		}
		out.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::IDS) * 4 + 1] += 1.0f;
	}
	return out;
}

// the room's light with its energy spread otherwise across the visible: each share of it at another wavelength
lab::OpticsScene relit(const lab::OpticsScene &scene) {
	lab::OpticsScene out = scene;
	for (int i = 0; i < L::LIGHT_ENTRIES; ++i) {
		float &nm = out.lights[static_cast<size_t>(i) * 4]; // (the wavelength at the share, less 380)
		nm = nm * 0.8f + 40.0f;
	}
	return out;
}

} // namespace

TEST_CASE("kept walls: a change of colour alone finds no wall again, and reads, value for value, the estimate with every wall found afresh (O35) (Stage 201)") {
	const lab::OpticsScene scene = settled_scene();
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	int64_t first = 0;
	for (int f = 0; f < 6; ++f) {
		kept.frame(scene);
		first += kept.walls();
	}
	REQUIRE(first > 1000); // (the bench's glass over the wall's drawing: its fixed estimates find walls)
	int64_t held = 0;
	REQUIRE(lab::check_O35(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &held) == "");

	const lab::OpticsScene dark = dyed(scene, 3.0f);
	kept.frame(dark);
	CHECK(kept.read() > 500);
	CHECK(kept.beams_traced() == 0.0); // (its rays go as they went)
	MESSAGE("walls found while the beams were kept: ", first, "; at a change of colour alone: ", kept.walls(), " (", kept.read(), " pixels read)");
	CHECK(kept.walls() * 50 <= first); // (a fixed estimate with more steps than its record holds finds the rest)
	CHECK(lab::check_O35(kept, dark, STEP / 2, STEP / 2, 1920, 1080, STEP, &held) == "");
	CHECK(held > 100);
	CHECK(lab::check_O12(kept, dark, STEP / 2, STEP / 2, 1920, 1080, STEP) == "");
}

TEST_CASE("kept walls: a change of the bands' edges writes them again; O35 fires on a wall changed in a record and on stale walls taken for the steps read now (Stage 201)") {
	const lab::OpticsScene scene = settled_scene();
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	for (int f = 0; f < 6; ++f) {
		kept.frame(scene);
	}
	const lab::OpticsScene dark = dyed(scene, 3.0f);
	kept.frame(dark);
	int64_t held = 0;
	REQUIRE(lab::check_O35(kept, dark, STEP / 2, STEP / 2, 1920, 1080, STEP, &held) == "");
	REQUIRE(held > 100);
	// a pixel that reads walls kept with its beam
	int px = -1, py = -1;
	for (int y = STEP / 2; y < 1080 && px < 0; y += STEP) {
		for (int x = STEP / 2; x < 1920 && px < 0; x += STEP) {
			bool holds = false;
			if (kept.walls_fresh(dark, x, y, holds) && holds) {
				px = x;
				py = y;
			}
		}
	}
	REQUIRE(px >= 0);

	SUBCASE("the room's light spread otherwise: its walls are kept for other steps, and are written again, not read") {
		const lab::OpticsScene lit = relit(dark);
		CHECK(lab::check_O35(kept, lit, STEP / 2, STEP / 2, 1920, 1080, STEP) == "");
		const lab::OpticsScene again = dyed(lit, 0.5f);
		kept.frame(again);
		CHECK(kept.walls() > 500);
		CHECK(lab::check_O35(kept, again, STEP / 2, STEP / 2, 1920, 1080, STEP, &held) == "");
		CHECK(held > 100);
	}

	SUBCASE("O35 fires on a wall changed in a pixel's record") {
		kept.corrupt_walls(dark, px, py, 0);
		CHECK(lab::check_O35(kept, dark, STEP / 2, STEP / 2, 1920, 1080, STEP) != "");
	}

	SUBCASE("O35 fires on walls kept for other steps taken for those the pixel reads now (a signature blind to the light)") {
		const lab::OpticsScene lit = relit(dark);
		for (int y = STEP / 2; y < 1080; y += STEP) {
			for (int x = STEP / 2; x < 1920; x += STEP) {
				bool holds = false;
				if (kept.walls_fresh(dark, x, y, holds) && holds) {
					kept.corrupt_walls(lit, x, y, 1); // (each pixel's: where the light's move leaves a pixel's walls as they were, nothing is wrong)
				}
			}
		}
		CHECK(lab::check_O35(kept, lit, STEP / 2, STEP / 2, 1920, 1080, STEP) != "");
	}
}
