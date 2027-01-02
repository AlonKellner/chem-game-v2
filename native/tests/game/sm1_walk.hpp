// A tutorial played at a person's pace and walked for SM1 over a window of its play, as chem_tool smooth plays and walks
// it (lab::play_as_person, the screens' clock a quarter millisecond a call; SmoothScreen, SmoothWalk, SmoothMeasure{}):
// Stage 1623's, shared by every test of an SM1 row since Stage 1636 (GAME_SPEC §18 SM1).
#pragma once

#include "lab/optics_scene.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include "pupil.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <memory>
#include <string>
#include <vector>

namespace sm1 {

struct Walked {
	lab::SmoothReport report;
	std::string verdict, failure;
	double began_lab_s = -1.0; // where the walk began
};

// The tutorial played as a person plays it; walked from the first frame of step `step` (1 its first) at or past
// `from_lab_s` of the lab's clock, the hand at rest, until step `last` stands at `to_lab_s`, or for
// `for_lab_s` of the lab's clock, then the play stopped. (Stage 1863) `hand_rests` false: from that frame whatever the hand
// does, as `chem_tool smooth ID@STEP` walks it
inline Walked walked(const std::string &bench_file, const std::string &tutorial_file, int step, double from_lab_s, int last, double to_lab_s, double for_lab_s = 1.0e9, bool hand_rests = true) {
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
		const auto open_screen = [&] {
			screen = std::make_unique<lab::SmoothScreen>(*pupil->ui, [&] {
				std::string no;
				std::unique_ptr<lab::Pupil> other = lab::Pupil::open(bench, tutorial, true, no);
				std::unique_ptr<lab::Ui> fresh = other ? std::move(other->ui) : nullptr;
				if (fresh) {
					fresh->set_clock(clock);
				}
				return fresh;
			});
		};
		const bool stands = pupil->tutorial().step + 1 == step && lab_s() >= from_lab_s;
		if (!hand_rests && !screen) {
			open_screen(); // (from the play's first frame: each frame before the walk a place to be put back at, the hand's work with it)
		}
		if (!walk && stands && !(hand_rests && pupil->ui->hand_busy())) {
			if (!screen) {
				open_screen();
			}
			walk = std::make_unique<lab::SmoothWalk>(*screen, lab::SmoothMeasure{}, excluded);
			walk->keep_scenes(true);
			out.began_lab_s = lab_s();
		}
		if (walk && !stop.load()) {
			walk->frame(seconds);
			if (pupil->tutorial().step + 1 > last || (pupil->tutorial().step + 1 == last && lab_s() >= to_lab_s) || lab_s() >= out.began_lab_s + for_lab_s) {
				stop.store(true);
			}
		} else if (!walk && screen) {
			screen->drop(screen->keep());
			screen->frame(seconds);
		} else {
			pupil->ui->frame(seconds);
		}
	};
	lab::play_as_person(*pupil, 600.0, why); // (stopped: false, by design)
	REQUIRE_MESSAGE(walk != nullptr, "step " << step << " never stood at " << from_lab_s << " s of the lab's clock; the play: " << why << ", at step " << pupil->tutorial().step + 1 << ", " << lab_s() << " s");
	walk->finish();
	out.report = walk->report();
	for (const lab::SmoothFound &f : out.report.found) {
		MESSAGE("changed at once at " << f.lab_s << " s of the lab's clock (" << f.screen_s << " s of the walk), a frame of " << f.frame_s * 1.0e9 << " ns: the tile at " << f.move.x << ","
				<< f.move.y << ", " << f.move.samples << " samples, " << f.move.eye << " on the eye, " << f.move.tiles << " tiles, body " << f.move.body << "; " << f.alike << " alike");
	}
	MESSAGE(out.report.frames << " frames walked from " << out.began_lab_s << " s; " << out.report.violations() << " violations, " << out.report.unresolved << " unresolved");
	out.verdict = lab::check_SM1(out.report);
	out.failure = screen->failure();
	return out;
}

// of what changed at once and is not declared, the rows of which `drew` says the body was its (in the scene before or
// after)
template <typename Drew> int rows_of(const Walked &w, Drew drew) {
	int n = 0;
	for (const lab::SmoothFound &f : w.report.found) {
		n += f.excluded.empty() && f.move.body >= 0 && ((f.before && drew(*f.before, f.move.body)) || (f.after && drew(*f.after, f.move.body))) ? 1 : 0;
	}
	return n;
}

} // namespace sm1
