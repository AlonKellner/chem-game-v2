// Two walks of a ray, one method (Stage 114): the per-pixel source compiled with OPTICS_GROUPS walks a ray in phases (a
// group's tracer written out once), without it nested as before Stage 83 (what the GPU runs where no body stands in
// another: TDD 114). On scenes without groups the two give every ray alike: where it lands, the bodies it met, what
// each passed, its chords and its routes.
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include "sparse.hpp"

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

// every `step`th pixel of a rectangle, at three wavelengths: the two walks alike, ray for ray; how many rays met a body
int64_t alike(const lab::OpticsScene &scene, int x0, int y0, int x1, int y1, int step) {
	int64_t bent = 0;
	for (int y = y0; y < y1; y += step) {
		for (int x = x0; x < x1; x += step) {
			for (const double nm : { 420.0, 550.0, 680.0 }) {
				const double px = x + 0.37, py = y + 0.61;
				const lab::OpticsRay a = lab::optics_ray(scene, px, py, nm), b = lab::optics_ray_plain(scene, px, py, nm);
				CAPTURE(px);
				CAPTURE(py);
				CAPTURE(nm);
				REQUIRE(a.lands == b.lands);
				REQUIRE(a.bent == b.bent);
				CHECK(a.x == b.x);
				CHECK(a.y == b.y);
				CHECK(a.route[0] == b.route[0]);
				CHECK(a.route[1] == b.route[1]);
				CHECK(a.solid == b.solid);
				for (int k = 0; k < a.bent; ++k) {
					CHECK(a.body[k] == b.body[k]);
					CHECK(a.pass[k] == b.pass[k]);
					CHECK(a.chord[k] == b.chord[k]);
				}
				bent += a.bent > 0 ? 1 : 0;
			}
		}
	}
	return bent;
}

// a play's scene at the frames of its marks given (each mark's `at`th frame)
void at_marks(const std::string &play_file, const std::string &bench, std::initializer_list<std::pair<const char *, int>> marks, int step) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read(bench), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read(play_file), play, why), why);
	std::string mark;
	int in_mark = 0, compared = 0;
	for (int i = 0; i < 6000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		in_mark = play.mark() == mark ? in_mark + 1 : 0;
		mark = play.mark();
		for (const auto &[name, frame] : marks) {
			if (mark == name && in_mark == frame) {
				INFO(play_file << " at " << mark);
				const lab::OpticsScene &scene = ui->optics();
				REQUIRE_FALSE(scene.groups);
				const int64_t bent = alike(scene, 240, 64, 1390, 1080, step);
				MESSAGE(play_file << " at " << mark << ": " << bent << " rays met a body; " << scene.table[0] << " bodies, missed '" << play.missed() << "', refused '" << play.refused() << "'");
				CHECK(bent > 50 / sparse());
				++compared;
			}
		}
	}
	CHECK(compared == static_cast<int>(marks.size()));
}

} // namespace

// ctest: parts 2
TEST_CASE("walks: on the cost play's bench, settled, pouring and stirred, the nested walk gives every ray the phased walk gives (Stage 114)") {
	// (Stage 172: the bottle turned for its pour and not yet running: its stream is one of its complex, a scene of
	// groups, which the plain build does not walk. Stage 174: the hand at its pouring place in half a second, its
	// liquid running a moment after: 45 frames of the play's 120 a second in, on its way there and turned)
	at_marks("data/plays/cost.json", "data/benches/lab.json", { { "settled", 30 }, { "pour", 45 }, { "stir", 40 } }, 7 * sparse());
}

TEST_CASE("walks: on Le Chatelier's bench with its seven tubes filled, the nested walk gives every ray the phased walk gives (Stage 114)") {
	at_marks("data/plays/tubes_free.json", "data/benches/lechatelier.json", { { "settled", 60 } }, 7 * sparse());
}
