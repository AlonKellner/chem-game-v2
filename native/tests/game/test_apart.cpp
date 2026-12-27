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

TEST_CASE("apart: DIAG variants") {
	const char *names[] = { "default", "no lean pass", "no fresh", "no lean, no fresh" };
	for (int v = 0; v < 4; ++v) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
		to_mark(*ui, play, "settled");
		lab::OpticsFrames whole{ STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP };
		lab::OpticsFrames apart{ STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP };
		const bool lean = v == 0 || v == 2, fresh = v == 0 || v == 1;
		whole.split(lean);
		apart.split(lean);
		apart.apart(true, false);
		apart.fresh(fresh);
		whole.fresh(fresh);
		std::vector<lab::OpticsPixelWork> sw, sa;
		int first = -1;
		for (int f = 0; f < 6; ++f) {
			const lab::OpticsScene sc = ui->optics();
			whole.frame(sc);
			apart.frame(sc);
		}
		for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "rest" && first < 0; ++i) {
			ui->frame(1.0 / 120.0);
			if (i % 4 == 0) {
				const lab::OpticsScene now = ui->optics();
				sw.clear();
				sa.clear();
				whole.study(&sw);
				apart.study(&sa);
				whole.frame(now);
				apart.frame(now);
				const std::string r = lab::check_O37(whole, apart, now, STEP / 2, STEP / 2, 1920, 1080, STEP);
				if (!r.empty() && first < 0) {
					first = i;
					MESSAGE("DIAG ", names[v], ": first fail at ", i, ": ", r);
					for (int w = 0; w < 2; ++w) {
						for (const auto &p : (w == 0 ? sw : sa)) {
							if (p.x >= 892 && p.x <= 908 && p.y >= 972 && p.y <= 988) {
								MESSAGE("DIAG ", w == 0 ? "whole" : "apart", " pixel ", p.x, ",", p.y, " rays ", p.rays, " walls ", p.walls, " corr ", p.corrections, " traced ", p.traced, " keep ", p.keep, " lean_tried ", p.lean_tried);
							}
						}
					}
				}
			}
		}
		MESSAGE("DIAG ", names[v], " first=", first);
	}
}
