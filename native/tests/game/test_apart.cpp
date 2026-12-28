// The parts read apart (Stage 221; GAME_SPEC §12.3, §18: O37): on the GPU a kept beam's band parts (each its light and
// its correction's ray) are put in a list by the full pass, read a thread a part by the parts pass, and the pixel's
// history takes them in a finishing pass; the CPU's frames read them so too, pixel by pixel (OpticsFrames::apart).
// Held here: frames so read are, pixel for pixel, the frames read with the parts in place, to rounding (the order of
// a sum's terms alone differs), settled, through a re-colouring and a stretch of a play in motion, with the lean pass
// first and every invocation's globals fresh, as on the GPU; parts are read apart at all; and O37 fires on parts read apart without their corrections' rays.
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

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

// every body's colour changed as the scene's composing changes it: its rows of light, and its content's tag
lab::OpticsScene dyed(const lab::OpticsScene &scene, float by) {
	lab::OpticsScene out = scene;
	const size_t row = static_cast<size_t>(L::ROW), set_rows = static_cast<size_t>(L::ROWS_PER_SET) * row;
	const int count = static_cast<int>(out.table[0]);
	for (int b = 0; b < count; ++b) {
		const size_t set = static_cast<size_t>(out.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::SET) * 4]);
		if ((set + 1) * set_rows <= out.rows.size()) {
			for (size_t i = 0; i < row; ++i) {
				out.rows[set * set_rows + i] *= by;
			}
		}
		out.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::IDS) * 4 + 1] += 1.0f;
	}
	return out;
}

struct Pair {
	lab::OpticsFrames whole{ STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP };
	lab::OpticsFrames apart{ STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP };
	explicit Pair(bool blind = false) {
		whole.split(true);
		apart.split(true);
		apart.apart(true, blind);
		apart.fresh(true); // (Stage 242) each pixel, and each part, begun as a GPU's invocation begins
		whole.fresh(true);
	}
	void frame(const lab::OpticsScene &scene) {
		whole.frame(scene);
		apart.frame(scene);
	}
	std::string o37(const lab::OpticsScene &scene) const { return lab::check_O37(whole, apart, scene, STEP / 2, STEP / 2, 1920, 1080, STEP); }
};

// the cost play to its mark
void to_mark(lab::Ui &ui, lab::Play &play, const std::string &mark) {
	for (int i = 0; i < 6000 && play.next(ui) && play.mark() != mark; ++i) {
		ui.frame(1.0 / 120.0);
	}
}

} // namespace

TEST_CASE("apart: frames whose kept beams' parts are read apart are the frames read with them in place, to rounding (O37) (Stage 221)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	to_mark(*ui, play, "settled");
	Pair pair;
	const lab::OpticsScene scene = ui->optics();
	for (int f = 0; f < 6; ++f) {
		pair.frame(scene);
		REQUIRE(pair.o37(scene) == "");
	}
	// a change of colour alone: the kept beams are read again, their parts apart
	const lab::OpticsScene dark = dyed(scene, 3.0f);
	for (int f = 0; f < 3; ++f) {
		pair.frame(dark);
		CHECK(pair.o37(dark) == "");
	}
	MESSAGE("a change of colour alone: ", pair.apart.corrections(), " corrections, ", pair.apart.rays(), " rays");
	CHECK(pair.apart.corrections() > 0);
	// and on through the play: a vessel carried, poured, stirred
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "rest"; ++i) {
		ui->frame(1.0 / 120.0);
		if (i % 4 == 0) {
			const lab::OpticsScene now = ui->optics();
			pair.frame(now);
			REQUIRE(pair.o37(now) == "");
		}
	}
}

// (Stage 1681) the same play read at other frames: every frame of it to its rest mark, and at twice the step (a pour at twice
// the pace reached a pixel whose parts read apart and in place parted: a part, an invocation of its own, had its pixel's bubble
// place (`bubble_pixel`) reset to none with its fresh globals, and read a vessel's bubbles where its ray met them)
TEST_CASE("apart: the cost play's every frame, and at twice the step, are the frames read with the parts in place (O37) (Stage 1681)") {
	for (int stride = 1; stride <= 2; ++stride) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
		to_mark(*ui, play, "settled");
		Pair pair;
		for (int f = 0; f < 6; ++f) {
			pair.frame(ui->optics());
		}
		for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "rest"; ++i) {
			ui->frame(stride / 120.0);
			const lab::OpticsScene now = ui->optics();
			pair.frame(now);
			INFO("step ", stride, "/120 s, frame ", i);
			REQUIRE(pair.o37(now) == "");
		}
	}
}

TEST_CASE("apart: O37 fires on parts read apart without their corrections' rays (Stage 221)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	to_mark(*ui, play, "settled");
	Pair pair(true);
	const lab::OpticsScene scene = ui->optics();
	for (int f = 0; f < 6; ++f) {
		pair.frame(scene);
	}
	const lab::OpticsScene dark = dyed(scene, 3.0f);
	std::string fired;
	for (int f = 0; f < 3 && fired.empty(); ++f) {
		pair.frame(dark);
		fired = pair.o37(dark);
	}
	CHECK(fired != "");
}
