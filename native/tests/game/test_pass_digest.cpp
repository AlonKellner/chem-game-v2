// The pass's digest (Stage 242; GAME_SPEC §12.3): what `chem_tool study pass` holds two builds of the per-pixel
// source to. It is the same digest for the same frames, in double and in single precision each its own, and another
// digest where one number of the scene is another number: a change of the source that moves a pixel's bits moves it.
#include "lab/optics_scene.hpp"
#include "lab/pass_digest.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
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

constexpr int STEP = 12;
namespace L = lab::optics_layout;

std::string digest(const lab::OpticsFrames &frames, const lab::OpticsScene &scene, std::vector<double> *colours = nullptr) {
	return lab::optics_frames_digest(frames, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, colours);
}

} // namespace

TEST_CASE("pass digest: the same frames come to the same digest, each arithmetic its own; one number of the scene changed in its last place is another digest (Stage 242)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "settled"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	const lab::OpticsScene scene = ui->optics();
	const auto made = [](bool single) {
		auto frames = std::make_unique<lab::OpticsFrames>(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP, single);
		frames->split(true);
		return frames;
	};
	auto a = made(false), b = made(false), single = made(true), other = made(false);

	// the scene with every body's light changed in its last place: each number of its set's first row that is not
	// nothing, one float up
	lab::OpticsScene nudged = scene;
	const int count = static_cast<int>(scene.table[0]);
	REQUIRE(count > 0);
	const size_t row = static_cast<size_t>(L::ROW), set_rows = static_cast<size_t>(L::ROWS_PER_SET) * row;
	int moved = 0;
	for (int body = 0; body < count; ++body) {
		const size_t set = static_cast<size_t>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
		for (size_t i = 0; i < row && (set + 1) * set_rows <= nudged.rows.size(); ++i) {
			float &v = nudged.rows[set * set_rows + i];
			if (v != 0.0f && v == scene.rows[set * set_rows + i]) { // (a set two bodies share is moved once)
				v = std::nextafter(v, 2.0f * v);
				++moved;
			}
		}
	}
	REQUIRE(moved > 0);

	for (int f = 0; f < 4; ++f) {
		a->frame(scene);
		b->frame(scene);
		single->frame(scene);
		other->frame(nudged);
	}
	std::vector<double> colours;
	const std::string da = digest(*a, scene, &colours);
	CHECK(da.size() == 32);
	CHECK(colours.size() == static_cast<size_t>(1920 / STEP) * static_cast<size_t>(1080 / STEP) * 3);
	CHECK(digest(*b, scene) == da); // the same frames, made twice
	CHECK(digest(*a, scene) == da); // read twice
	CHECK(digest(*single, scene) != da); // a float's arithmetic is other bits
	CHECK(digest(*other, nudged) != da); // it fires: a last place of one row of light

	// and through frames that move (a vessel carried: beams kept, re-read, traced), the two still agree
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "pour"; ++i) {
		ui->frame(1.0 / 120.0);
		if (i % 8 == 0) {
			const lab::OpticsScene now = ui->optics();
			a->frame(now);
			b->frame(now);
			REQUIRE(digest(*a, now) == digest(*b, now));
		}
	}
	CHECK(digest(*a, ui->optics()) != da);
}

// (Stage 242) A GPU's invocation begins with the source's per-thread globals as they are declared; the CPU's builds
// keep what the last pixel left in them. Frames whose every corner and pixel begins with them as declared
// (OpticsFrames::fresh) are, bit for bit, the frames that keep them: the source reads nothing another pixel left.
TEST_CASE("pass digest: frames whose pixels each begin with the source's globals as declared are the frames that keep them, in both arithmetics; it fires on a pixel begun with the range another left fixed (Stage 242)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	const auto made = [](bool single, bool fresh, bool stale) {
		auto frames = std::make_unique<lab::OpticsFrames>(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP, single);
		frames->split(true);
		frames->fresh(fresh, stale);
		return frames;
	};
	auto kept = made(false, false, false), fresh = made(false, true, false), kept32 = made(true, false, false), fresh32 = made(true, true, false);
	// the self-test's: each pixel begun with the range fixed on the long waves; alone, and with the globals made fresh
	auto stale = made(false, false, true), cured = made(false, true, true);
	int fed = 0;
	bool differed = false;
	// settled, carried, poured, and into the stir: beams traced, kept, re-read, corrections, the lean step and the full
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "fast"; ++i) {
		ui->frame(1.0 / 120.0);
		if (i % 16 != 0) {
			continue;
		}
		const lab::OpticsScene now = ui->optics();
		for (lab::OpticsFrames *f : { kept.get(), fresh.get(), kept32.get(), fresh32.get() }) {
			f->frame(now);
		}
		const std::string d = digest(*kept, now);
		INFO("frame " << i << " of the play, at its mark " << play.mark());
		REQUIRE(digest(*fresh, now) == d);
		REQUIRE(digest(*fresh32, now) == digest(*kept32, now));
		CHECK(fresh->rays() == kept->rays());
		CHECK(fresh->lean() == kept->lean());
		if (fed < 6) {
			stale->frame(now);
			cured->frame(now);
			differed = differed || digest(*stale, now) != d;
			REQUIRE(digest(*cured, now) == d); // what was left is gone before the pixel looks
		}
		++fed;
	}
	CHECK(fed > 45);
	CHECK(differed); // it fires: a pixel that reads what another left is another picture
}
