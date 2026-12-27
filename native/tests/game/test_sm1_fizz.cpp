// The fizz tutorial walked for SM1 at a person's pace (Stage 1623, GAME_SPEC §13 "A balloon's shape", §18 SM1;
// docs/TDD_1623_BALLOON_EASE.md). Main's smooth walk (run 52005635878 at a340e1cc1) found the balloon changed at once
// in step 3 ("It fizzes and fills"). Played here as chem_tool smooth plays it (lab::play_as_person, the screens' clock a
// quarter millisecond a call) and walked as it walks (SmoothScreen, SmoothWalk, SmoothMeasure{}: the walk's own limits),
// over a window of the play alone: a walk of the whole play is the runners' (some five minutes).
#include "lab/lab.hpp"
#include "lab/glassware.hpp"
#include "lab/optics_trace.hpp"
#include "lab/optics_scene.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include "pupil.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <cmath>
#include <memory>
#include <new>
#include <string>
#include <vector>

namespace {

struct Walked {
	lab::SmoothReport report;
	std::string verdict, failure;
	double began_lab_s = -1.0; // where the walk began
	int balloon = 0; // of what changed at once, what the balloon's body drew
};

// The tutorial played as a person plays it; walked from the first frame of step `step` (1 its first) at or past
// `from_lab_s` of the lab's clock, the hand at rest, until step `last` stands at `to_lab_s`, then the play stopped
Walked walked(const std::string &bench_file, const std::string &tutorial_file, int step, double from_lab_s, int last, double to_lab_s) {
	std::vector<lab::SmoothExcluded> declared;
	std::vector<std::string> excluded;
	std::string refused;
	REQUIRE_MESSAGE(lab::smooth_excluded(pupil::read("data/smooth.json"), declared, refused), refused);
	for (const lab::SmoothExcluded &e : declared) {
		excluded.push_back(e.id);
	}
	const std::string bench = pupil::read(bench_file), tutorial = pupil::read(tutorial_file);
	double clock_ms = 0.0; // (the screens' clock, the same each run: chem_tool smooth's)
	const auto clock = [&clock_ms] { return clock_ms += 0.25; };
	std::string why;
	std::unique_ptr<lab::Pupil> pupil = lab::Pupil::open(bench, tutorial, true, why);
	REQUIRE_MESSAGE(pupil != nullptr, why);
	pupil->ui->set_clock(clock);
	std::unique_ptr<lab::SmoothScreen> screen;
	std::unique_ptr<lab::SmoothWalk> walk;
	std::atomic<bool> stop{ false };
	pupil->stop = &stop;
	Walked out;
	const auto lab_s = [&] { return static_cast<double>(pupil->ui->lab().ticks()) / lab::TICKS_PER_SECOND; };
	pupil->on_frame = [&](double seconds) {
		if (!walk && pupil->tutorial().step + 1 == step && lab_s() >= from_lab_s && !pupil->ui->hand_busy()) {
			screen = std::make_unique<lab::SmoothScreen>(*pupil->ui, [&] {
				std::string no;
				std::unique_ptr<lab::Pupil> other = lab::Pupil::open(bench, tutorial, true, no);
				std::unique_ptr<lab::Ui> fresh = other ? std::move(other->ui) : nullptr;
				if (fresh) {
					fresh->set_clock(clock);
				}
				return fresh;
			});
			walk = std::make_unique<lab::SmoothWalk>(*screen, lab::SmoothMeasure{}, excluded);
			walk->keep_scenes(true);
			out.began_lab_s = lab_s();
		}
		if (walk && !stop.load()) {
			walk->frame(seconds);
			if (pupil->tutorial().step + 1 > last || (pupil->tutorial().step + 1 == last && lab_s() >= to_lab_s)) {
				stop.store(true);
			}
		} else {
			pupil->ui->frame(seconds);
		}
	};
	lab::play_as_person(*pupil, 600.0, why); // (stopped: false, by design)
	REQUIRE_MESSAGE(walk != nullptr, "step " << step << " never stood at " << from_lab_s << " s of the lab's clock");
	walk->finish();
	out.report = walk->report();
	for (const lab::SmoothFound &f : out.report.found) {
		MESSAGE("changed at once at " << f.lab_s << " s of the lab's clock (" << f.screen_s << " s of the walk), a frame of " << f.frame_s * 1.0e9 << " ns: the tile at " << f.move.x << ","
				<< f.move.y << ", " << f.move.samples << " samples, " << f.move.eye << " on the eye, " << f.move.tiles << " tiles, body " << f.move.body << "; " << f.alike << " alike");
	}
	MESSAGE(out.report.frames << " frames walked from " << out.began_lab_s << " s; " << out.report.violations() << " violations, " << out.report.unresolved << " unresolved");
	for (const lab::SmoothFound &f : out.report.found) {
		const auto balloon_in = [&](const std::shared_ptr<const lab::OpticsScene> &scene) { return scene && f.move.body >= 0 && lab::optics_body(*scene, "balloon") == f.move.body; };
		out.balloon += f.excluded.empty() && (balloon_in(f.before) || balloon_in(f.after)) ? 1 : 0;
	}
	out.verdict = lab::check_SM1(out.report);
	out.failure = screen->failure();
	return out;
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
	CHECK_MESSAGE(w.balloon == 0, w.verdict);
}

TEST_CASE("fizz: as the balloon fills at a person's pace, the truth traces the shape the screen draws at every frame, not one made before where it lay (Stage 1623)") {
	// found reading main's walk (run 52005635878, step 3 at 67 to 71 s, the balloon by 14 to 17 over 29 to 30 tiles): the
	// truth (optics_reference) took a vessel's traced shape from trace::revolved_of, kept by the vessel's place in memory
	// alone; a balloon's rubber is made afresh as it fills and let go (balloon::vessel keeps 256: the walk's replays make
	// many more), and one made where another had lain was traced as that one. Played frame by frame as chem_tool smooth
	// plays it, each frame's rubber put where the last lay (as the allocator may put it) and taken as the truth takes it:
	// its own shape at every frame. (The walk's rows at the hold's releases stand without it: the TDD.)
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
