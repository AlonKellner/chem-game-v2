// The fizz tutorial walked for SM1 at a person's pace (Stage 1623, GAME_SPEC §13 "A balloon's shape", §18 SM1;
// docs/TDD_1623_BALLOON_EASE.md). Main's smooth walk (run 52005635878 at a340e1cc1) found the balloon changed at once
// in step 3 ("It fizzes and fills"). Played here as chem_tool smooth plays it (lab::play_as_person, the screens' clock a
// quarter millisecond a call) and walked as it walks (SmoothScreen, SmoothWalk, SmoothMeasure{}: the walk's own limits),
// over a window of the play alone: a walk of the whole play is the runners' (some five minutes).
#include "lab/lab.hpp"
#include "lab/contents.hpp"
#include "lab/glassware.hpp"
#include "lab/optics_trace.hpp"
#include "lab/optics_scene.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
#include "lab/walls.hpp"

#include "pupil.hpp"
#include "sm1_walk.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <cmath>
#include <memory>
#include <new>
#include <string>
#include <vector>

using sm1::walked;
using sm1::Walked;

namespace {

// of what changed at once, the rows the balloon's body drew
int balloon_rows(const Walked &w) {
	return sm1::rows_of(w, [](const lab::OpticsScene &scene, int body) { return lab::optics_body(scene, "balloon") == body; });
}

} // namespace


TEST_CASE("fizz: the balloon put on the flask at a person's pace, its neck rolled onto the mouth: nothing of it changes at once (Stage 1623)") {
	// main's walk (run 52005635878): step 3's first frame, the balloon by 75.3 over 2 tiles. Let go on the flask, its
	// neck went from its own 5 mm radius to the mouth's at once: its rubber's slack shape on the mouth, in the box it had
	// as a ball. Walked from step 2, the hand at rest, to half a second of step 3's clock
	const Walked w = walked("data/benches/fizz.json", "data/tutorials/fizz.json", 2, 0.0, 3, 0.5);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(balloon_rows(w) == 0, w.verdict);
}

TEST_CASE("fizz: as the balloon fills at a person's pace, what is worked out of its shape is its own at every frame, not that of one made before where it lay (Stage 1623)") {
	// found reading main's walk (run 52005635878, step 3 at 67 to 71 s, the balloon by 14 to 17 over 29 to 30 tiles, the
	// shape moving by a twentieth of a pixel at some 185 mL): what is worked out of a vessel's shape and kept by its place
	// in memory alone (the truth's traced shape, trace::revolved_of; its wall's rings, walls::rings_kept; what lies in it,
	// contents::) was that of another: a balloon's rubber is made afresh as it fills and let go (balloon::vessel keeps
	// 256: the walk's replays make many more), and one made where another had lain was taken for that one, its halo and
	// its lower part another shape's. Played frame by frame as chem_tool smooth plays it, each frame's rubber put where the
	// last lay (as the allocator may put it): its own at every frame.
	std::string why;
	std::unique_ptr<lab::Pupil> pupil = lab::Pupil::open(pupil::read("data/benches/fizz.json"), pupil::read("data/tutorials/fizz.json"), true, why);
	REQUIRE_MESSAGE(pupil != nullptr, why);
	double clock_ms = 0.0;
	pupil->ui->set_clock([&clock_ms] { return clock_ms += 0.25; });
	std::atomic<bool> stop{ false };
	pupil->stop = &stop;
	int frames = 0, shaped = 0, other = 0;
	alignas(lab::glass::Vessel) unsigned char place[sizeof(lab::glass::Vessel)];
	pupil->on_frame = [&](double seconds) {
		pupil->ui->frame(seconds);
		++frames;
		const lab::OpticsScene &scene = pupil->ui->optics();
		const int body = lab::optics_body(scene, "balloon");
		const lab::glass::Vessel *v = body >= 0 && static_cast<size_t>(body) < scene.vessels.size() ? scene.vessels[static_cast<size_t>(body)] : nullptr;
		if (v != nullptr && v->kind == "balloon") {
			++shaped;
			const lab::glass::Vessel *there = new (place) lab::glass::Vessel(*v);
			const lab::trace::Shape &kept = lab::trace::revolved_of(*there), own = lab::trace::revolved(*v);
			bool same = kept.patches.size() == own.patches.size();
			for (size_t k = 0; same && k < own.patches.size(); ++k) {
				const lab::trace::Patch &a = kept.patches[k], &b = own.patches[k];
				same = a.rho_lo == b.rho_lo && a.rho_hi == b.rho_hi && a.lo.y == b.lo.y && a.hi.y == b.hi.y && a.c == b.c && a.major == b.major && a.minor == b.minor && a.cy == b.cy;
			}
			const std::vector<lab::walls::Ring> &rings = lab::walls::rings_kept(*there), own_rings = lab::walls::rings_of(*v);
			same = same && rings.size() == own_rings.size();
			for (size_t k = 0; same && k < rings.size(); ++k) {
				same = rings[k].from == own_rings[k].from && rings[k].to == own_rings[k].to && rings[k].glass_cm3 == own_rings[k].glass_cm3 && rings[k].radius == own_rings[k].radius;
			}
			other += same ? 0 : 1;
			there->~Vessel();
		}
		if (static_cast<double>(pupil->ui->lab().ticks()) / lab::TICKS_PER_SECOND > 90.0) {
			stop.store(true);
		}
	};
	lab::play_as_person(*pupil, 600.0, why);
	MESSAGE(frames << " frames, the balloon shaped in " << shaped << "; traced as another shape in " << other);
	CHECK(shaped > 100);
	CHECK(other == 0);
}

TEST_CASE("a vessel made where another lay is its own to every answer kept of a vessel's shape (Stage 1623)") {
	// (GAME_SPEC §13, SM1) what is worked out of a vessel's shape and kept is kept by its place in memory and its serial:
	// a vessel made or copied is numbered anew, so one made where another lay is never taken for it. Each answer asked of a
	// beaker put in a place, then of a flask put there after it: the flask's own (as asked of the table's, which is kept)
	const lab::glass::Vessel *beaker = lab::glass::find("beaker", 250.0), *flask = lab::glass::find("conical_flask", 250.0);
	REQUIRE(beaker != nullptr);
	REQUIRE(flask != nullptr);
	alignas(lab::glass::Vessel) unsigned char place[sizeof(lab::glass::Vessel)];
	const auto ask = [](const lab::glass::Vessel &v) {
		const double level = 0.5 * v.height;
		return std::vector<double>{ lab::contents::below(v, 0.0, level), lab::contents::below(v, 0.3, level), lab::contents::full_tilt(v, 1),
			static_cast<double>(lab::walls::rings_kept(v).size()), lab::walls::rings_kept(v).front().radius, static_cast<double>(lab::trace::revolved_of(v).patches.size()),
			lab::trace::revolved_of(v).patches.front().rho_hi };
	};
	const lab::glass::Vessel *there = new (place) lab::glass::Vessel(*beaker);
	const std::vector<double> as_beaker = ask(*there);
	there->~Vessel();
	there = new (place) lab::glass::Vessel(*flask);
	const std::vector<double> as_flask = ask(*there), flask_own = ask(*flask);
	there->~Vessel();
	CHECK(as_beaker != as_flask);
	CHECK(as_flask == flask_own);
}
