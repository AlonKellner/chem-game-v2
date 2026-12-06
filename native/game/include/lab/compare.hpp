#pragma once

#include "lab/lab.hpp"
#include "lab/library.hpp"
#include "lab/procedure.hpp"
#include "lab/screen_replay.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Comparisons (Stage 249, GAME_SPEC §13.16, §18 D25; docs/TDD_249_COMPARISONS.md; the roadmap's T-COM-5): a level played
// in a journal read by playing it once, as its replay plays it, a budget at a time: its steps, its notebook where it was
// left, and its lab copied as each step begins and as its clock runs. Two such runs compared: their steps aligned and
// where they part, their notebooks' plots overlaid, their readings at one moment.
namespace lab {

class RunReading {
public:
	// a moment kept: the frames played to it, the lab's clock then, the lab (shared, never changed); `step`: k where it
	// is as step k begins (before its command), the steps' count at the level's end, -1 a moment of its clock
	struct Moment {
		int64_t frame = 0;
		int64_t ticks = 0;
		int step = -1;
		std::shared_ptr<const Lab> lab;
	};
	// a moment of the clock kept every `delta` ticks it moves, from a second; past this many, every other one let go and
	// `delta` doubled
	static constexpr size_t CLOCK_MOMENTS = 128;

	// `level`: the summary's (-1: the journal whole, its free lab); null, with why, where the journal is not one a
	// screen recorded or has no such level. `prepare` gives the replaying screen its catalogue, as a viewer's.
	static std::unique_ptr<RunReading> open(std::string_view journal, int level, ScreenReplay::Prepare prepare, std::string &why);

	// played on for at most `seconds` of this machine's time (a frame at least): true once read to the level's end, or
	// stopped where the replay differs from its record (`failed()`)
	bool work(double seconds);
	bool done() const { return done_; }
	const std::string &failed() const { return failed_; }
	double progress() const; // of the level's frames, 0 to 1

	const ReplaySummary &summary() const { return summary_; }
	int level_index() const { return level_; }
	const ReplayLevel &level() const { return shown_; } // (-1: the whole journal, titled "the free lab")
	// the level's steps: its chapters, the level begun not counted
	const std::vector<ReplayChapter> &steps() const { return steps_; }
	std::vector<std::string> words() const;
	// in the order played
	const std::vector<Moment> &moments() const { return moments_; }
	// the notebook where the level was left (once done)
	const std::vector<NoteEntry> &notebook() const { return notebook_; }
	// the lab as it was the last time its clock stood at `ticks` or before (a rollback undoes what it went back over):
	// the last moment so, else the first (null before any)
	const Moment *at_ticks(int64_t ticks) const;
	// as step k begins (k == the steps' count: where the level was left)
	const Moment *at_step(size_t k) const;
	int64_t end_ticks() const; // its clock where it was left

private:
	RunReading() = default;
	void keep(int step);
	void thin();
	std::unique_ptr<ScreenReplay> replay_;
	ReplaySummary summary_;
	int level_ = -1;
	ReplayLevel shown_;
	std::vector<ReplayChapter> steps_;
	std::vector<Moment> moments_;
	std::vector<NoteEntry> notebook_;
	size_t next_step_ = 0;
	int64_t delta_ = 0, last_kept_ = 0;
	bool done_ = false, begun_ = false;
	std::string failed_;
};

// D25: a reading's moments are its journal's: each the lab a replay played straight from the journal's start to its
// frame holds (their digests), in the order played, each step's at the frame its chapter begins. False, with what
// differs, where any does not hold.
bool moments_hold(std::string_view journal, const RunReading &reading, const std::vector<RunReading::Moment> &moments, const ScreenReplay::Prepare &prepare, std::string &why);

// the labels either notebook holds, each with its quantity, in the order first written (`a`'s, then `b`'s others)
std::vector<std::pair<std::string, Quantity>> compared_labels(const std::vector<NoteEntry> &a, const std::vector<NoteEntry> &b);

} // namespace lab
