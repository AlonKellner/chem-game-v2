// The lean pass (Stage 201; GAME_SPEC §12.3, §18: O36): the beams' pixels are stepped first by the per-pixel source
// with its tracer stubbed (on the GPU, a pass compiled without it), and a step that meets a stub is made again in full.
// Held here: frames so stepped are, pixel for pixel and value for value, the frames stepped in full alone, through a
// re-colouring, a change of the room's light and a stretch of a play in motion; a re-colouring is the lean pass's; and
// O36 fires on a lean pass whose stub for the wall under a beam does not say the step missed.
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

// (Stage 265) the floor: the slab as wide as the bench (opaque, its pixels' beams not kept: a colour of its own is
// traced again, as the room's walls are)
bool floor_body(const lab::OpticsScene &scene, int b) {
	const float *at = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
	return at[L::FORM * 4] == 3.0f && at[L::RECT * 4 + 2] > 1000.0f;
}

// every body's colour changed as the scene's composing changes it: its rows of light, and its content's tag (but the
// floor's)
lab::OpticsScene dyed(const lab::OpticsScene &scene, float by) {
	lab::OpticsScene out = scene;
	const size_t row = static_cast<size_t>(L::ROW), set_rows = static_cast<size_t>(L::ROWS_PER_SET) * row;
	const int count = static_cast<int>(out.table[0]);
	for (int b = 0; b < count; ++b) {
		if (floor_body(scene, b)) {
			continue;
		}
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

// the room's light with its energy spread otherwise across the visible
lab::OpticsScene relit(const lab::OpticsScene &scene) {
	lab::OpticsScene out = scene;
	for (int i = 0; i < L::LIGHT_ENTRIES; ++i) {
		float &nm = out.lights[static_cast<size_t>(i) * 4];
		nm = nm * 0.8f + 40.0f;
	}
	return out;
}

struct Pair {
	lab::OpticsFrames whole{ STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP };
	lab::OpticsFrames split{ STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP };
	explicit Pair(bool blind = false) { split.split(true, blind); }
	void frame(const lab::OpticsScene &scene) {
		whole.frame(scene);
		split.frame(scene);
	}
	std::string o36(const lab::OpticsScene &scene) const { return lab::check_O36(whole, split, scene, STEP / 2, STEP / 2, 1920, 1080, STEP); }
};

} // namespace

TEST_CASE("lean: frames stepped first by the lean pass are the frames stepped in full, value for value (O36), and a re-colouring is the lean pass's (Stage 201)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "settled"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	Pair pair;
	const lab::OpticsScene scene = ui->optics();
	for (int f = 0; f < 6; ++f) {
		pair.frame(scene);
		REQUIRE(pair.o36(scene) == "");
	}

	// a change of colour alone: each pixel's beams are kept, and its re-colouring is the lean pass's
	const lab::OpticsScene dark = dyed(scene, 3.0f);
	pair.frame(dark);
	CHECK(pair.o36(dark) == "");
	MESSAGE("a change of colour alone: ", pair.split.lean(), " of ", pair.split.read(), " pixels read stepped by the lean pass");
	CHECK(pair.split.read() > 100); // (Stage 679: the bench seen with Supplies shut, the cabinet's glass not on the screen: 135)
	CHECK(pair.split.lean() * 3 >= pair.split.read()); // (the rest took their corrections this frame: rays, the full pass's)

	// the room's light spread otherwise, and the colours again: the walls kept with the beams are found again, in full
	const lab::OpticsScene lit = dyed(relit(dark), 0.5f);
	pair.frame(lit);
	CHECK(pair.o36(lit) == "");
	CHECK(pair.split.lean() * 2 < pair.split.read());

	// and on through the play: a vessel carried, poured, stirred (its rays move, its pixels trace)
	int64_t lean = 0, read_ = 0;
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "rest"; ++i) {
		ui->frame(1.0 / 120.0);
		if (i % 4 == 0) {
			const lab::OpticsScene now = ui->optics();
			pair.frame(now);
			lean += pair.split.lean();
			read_ += pair.split.read();
			REQUIRE(pair.o36(now) == "");
		}
	}
	MESSAGE("through the play: ", lean, " of ", read_, " pixels read stepped by the lean pass");
	CHECK(read_ > lean);
	CHECK(lean > 0);
}

TEST_CASE("lean: O36 fires on a lean pass whose stub for the wall under a beam does not say the step missed (Stage 201)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "settled"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	Pair pair(true);
	const lab::OpticsScene scene = ui->optics();
	for (int f = 0; f < 6; ++f) {
		pair.frame(scene);
	}
	const lab::OpticsScene dark = dyed(scene, 3.0f);
	pair.frame(dark);
	REQUIRE(pair.o36(dark) == ""); // (its walls kept: no stub for the wall is met)
	// the walls kept for other steps: a re-colouring finds them again, where the blind stub gives none
	const lab::OpticsScene lit = dyed(relit(dark), 0.5f);
	pair.frame(lit);
	CHECK(pair.o36(lit) != "");
}

TEST_CASE("lean: with the kept beams' parts read apart, frames stepped first by the lean pass are the frames stepped in full, value for value (O36), and a pixel that takes corrections is the lean pass's (Stage 407)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "settled"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	// as the GPU's: the parts put apart, by the lean pass too, each invocation begun fresh; beside them, the lean pass
	// as it was (a pixel taking corrections left to the full pass)
	Pair pair;
	pair.whole.apart(true);
	pair.split.apart(true);
	pair.whole.fresh(true);
	pair.split.fresh(true);
	lab::OpticsFrames before{ STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP };
	before.split(true);
	const lab::OpticsScene scene = ui->optics();
	for (int f = 0; f < 6; ++f) {
		pair.frame(scene);
		before.frame(scene);
		REQUIRE(pair.o36(scene) == "");
	}
	const lab::OpticsScene dark = dyed(scene, 3.0f);
	pair.frame(dark);
	before.frame(dark);
	CHECK(pair.o36(dark) == "");
	MESSAGE("a change of colour alone: ", pair.split.lean(), " of ", pair.split.read(), " pixels read stepped by the lean pass (", before.lean(), " with its corrections the full pass's)");
	CHECK(pair.split.lean() > before.lean());
	CHECK(pair.split.lean() * 5 >= pair.split.read() * 3); // (347 of 545; the rest read the wall under a beam whose walls are not kept)
	int64_t lean = 0, lean_before = 0;
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "rest"; ++i) {
		ui->frame(1.0 / 120.0);
		if (i % 4 == 0) {
			const lab::OpticsScene now = ui->optics();
			pair.frame(now);
			before.frame(now);
			lean += pair.split.lean();
			lean_before += before.lean();
			REQUIRE(pair.o36(now) == "");
		}
	}
	MESSAGE("through the play: ", lean, " pixels stepped by the lean pass (", lean_before, " with their corrections the full pass's)");
	CHECK(lean > lean_before);
}

namespace {

// the lines of the GPU source's heads (what comes before a pass's own defines) that test a define of the OPTICS_ kind:
// such a test is compiled before the pass says what it is, so it is false in every pass
std::string head_tests(const std::string &host) {
	std::string found;
	for (const char *name : { "WRAPPER_HEAD = R\"(", "TRACE_HEAD = R\"(" }) {
		const size_t at = host.find(name);
		REQUIRE_MESSAGE(at != std::string::npos, name);
		const size_t end = host.find(")\";", at);
		std::istringstream lines(host.substr(at, end - at));
		for (std::string line; std::getline(lines, line);) {
			const size_t first = line.find_first_not_of(" \t");
			if (first != std::string::npos && line.compare(first, 3, "#if") == 0 && line.find("OPTICS_") != std::string::npos) {
				found += line + "\n";
			}
		}
	}
	return found;
}

} // namespace

TEST_CASE("lean: the GPU source's heads test no pass's define, for they are compiled before it (Stage 201)") {
	// (the lean pass's guard on its record's writes once stood in the head: never compiled in, a step that missed wrote
	// its record from the stubs', and whole vessels showed black on the GPU while the CPU's mirror held)
	const std::string host = read("native/hosts/godot/optics_compute.cpp");
	CHECK_MESSAGE(head_tests(host) == "", head_tests(host));
	// and the check fires on a head that does
	std::string wrong = host;
	const size_t at = wrong.find("TRACE_HEAD = R\"(");
	REQUIRE(at != std::string::npos);
	wrong.insert(wrong.find('\n', at) + 1, "#ifdef OPTICS_LEAN_PASS\n#endif\n");
	CHECK(head_tests(wrong) != "");
}
