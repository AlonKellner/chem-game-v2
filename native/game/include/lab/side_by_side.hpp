#pragma once

#include "lab/compare.hpp"
#include "lab/screen_replay.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

// Side-by-side replays (Stage 250, GAME_SPEC §13.17, §18 D26; docs/TDD_250_SIDE_BY_SIDE.md; the roadmap's T-COM-4): two
// runs a comparison read (§13.16), each its replay's screen, on one transport. In step with their steps (the same step
// of each begun together, the stretch between two such the longer one's: the shorter waits at its end), or with
// their labs' clocks (each where its clock reaches the transport's).
namespace lab {

// (Stage 255) each screen's pass: half its pixels each way (Ui::set_pass_scale), as it is shown (Ui::side_place)
inline constexpr float SIDE_PASS_SCALE = 0.5f;

class SideBySide {
public:
	enum class Sync { Step, Clock };

	// the two runs read (each `RunReading` done) and their journals again, for their replays; null, with why, where a
	// replay does not open where its level begins
	static std::unique_ptr<SideBySide> open(std::string_view journal_a, const RunReading &a, std::string_view journal_b, const RunReading &b, ScreenReplay::Prepare prepare, std::string &why);

	Sync sync() const { return sync_; }
	// the other way of keeping in step: the transport put where the first run stands now, the second brought to it
	void set_sync(Sync sync);
	// the transport's length and where it is: by step, seconds of the screens' time (each stretch between steps begun
	// together the longer run's); by clock, seconds of the labs' clocks (the longer's)
	double length() const;
	double at() const { return at_; }
	// both runs to `t` of the transport, all the way
	bool seek(double t);
	// playing: on by `seconds` times the speed (by clock, at the pace of the longer run's recording: as long to watch
	// as it was to play), each run at most a frame's worth of its frames behind (a slow machine plays slower)
	void watch(double seconds);
	bool playing() const { return playing_; }
	void set_playing(bool on);
	double speed() const { return speed_; }
	void set_speed(double speed) { speed_ = speed; }

	// by step: the transport's times where the two begin the same step together, and each run's frame at `t`
	std::vector<double> together() const;
	int64_t frame_at(int run, double t) const;
	// by clock: the lab's clock each run is brought to at `t` (its ticks)
	int64_t ticks_at(int run, double t) const;

	ScreenReplay &replay(int run) { return *runs_[run].replay; }
	const ScreenReplay &replay(int run) const { return *runs_[run].replay; }
	// the step it is in now (its words; "" before its first), and which (from 0; -1 none)
	int step_now(int run) const;
	std::string step_words(int run) const;
	const RunReading &reading(int run) const { return *runs_[run].read; }
	// where either stopped agreeing with its record ("" neither)
	std::string difference() const;

private:
	struct Run {
		const RunReading *read = nullptr;
		std::unique_ptr<ScreenReplay> replay;
		int64_t from = 0, end = 0; // its level's frames
		std::vector<int64_t> frames; // by step: where each stretch begins, its level's start first, its end last
		std::vector<double> seconds; // and when, on its screen's clock
		int64_t first_ticks = 0, last_ticks = 0; // its lab's clock as its level begins and where it was left
	};
	SideBySide() = default;
	bool go(int run, double t, int64_t most_frames);
	Run runs_[2];
	std::vector<double> starts_; // by step: where each stretch begins on the transport, the length last
	Sync sync_ = Sync::Step;
	double at_ = 0.0, speed_ = 1.0;
	bool playing_ = false;
};

// D26: two runs side by side are where their transport says: by step each at the frame its stretch maps the transport's
// time to; by clock each at the first frame from its level's start where its clock reaches the transport's, or where
// the level was left; and each screen's lab the one a replay of its journal sought there holds (their digests). False,
// with what differs, where either does not.
bool side_holds(std::string_view journal_a, std::string_view journal_b, SideBySide &side, const ScreenReplay::Prepare &prepare, std::string &why);

} // namespace lab
