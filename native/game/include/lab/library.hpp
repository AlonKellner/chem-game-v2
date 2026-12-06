#pragma once

#include "lab/level.hpp"
#include "lab/screen_replay.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// The replay library (Stage 243, GAME_SPEC §13.14, §18 D23; docs/TDD_243_REPLAY_LIBRARY.md; the roadmap's T-COM-3): what
// a journal holds, read from its lines alone (no lab is opened): who played it, the levels in it with how each ended,
// its length, the rules it was played under, and its chapters, each at the frame it began.
namespace lab {

// a level played in a journal: from the first screen's work that names it to the last
struct ReplayLevel {
	LevelView level; // id, title, sha256 (made from its files), recorded, from: its standing is the viewer's to judge
	int64_t frame = 0; // where it began
	double seconds = 0.0; // and when, on the screen's time
	int64_t end_frame = 0; // where it was left (another level, the free lab) or the journal ends
	double end_seconds = 0.0;
	std::string state; // its tutorial's at its last screen's work: "running", "complete", "failed"; "" none
	int step = 0, steps = 0; // its tutorial's step then (from 0), of how many
	std::string rules; // the rules its bench held then, in words ("" none)
	// (Stage 249) its chapters in the summary's: [chapters_from, chapters_to), its own (the level begun) the first
	size_t chapters_from = 0, chapters_to = 0;
	std::string outcome() const; // "complete", "failed at step 3 of 7", "to step 3 of 7", "" (no tutorial)
};

// a chapter: a step of the procedure (a run of the same step one), or a level begun
struct ReplayChapter {
	int64_t frame = 0;
	double seconds = 0.0;
	std::string words;
	bool level = false; // a level begun
};

struct ReplaySummary {
	std::string player; // the header's ("" anonymous)
	std::string build;
	int64_t frames = 0; // the screen's frames recorded
	double seconds = 0.0; // and their time
	int64_t commands = 0; // the lab's commands given, refused ones too
	bool rules_set = false; // a `rules` command among them (Stage 238): rules set from the settings
	std::vector<ReplayLevel> levels; // in the order played; none: the free lab only
	std::vector<ReplayChapter> chapters;
};

// a journal (chem-journal/1) read; false, with why, where it is not one or no screen recorded it
bool summarize_journal(std::string_view journal, ReplaySummary &out, std::string &why);

// D23: a summary is its journal's, as a replay of it plays: its frames and time, and each level as the replaying
// screen shows it where the level is left (its id, its identity, its tutorial's state and step). False, with what
// differs, where any does not hold. `prepare` gives the replaying screen its catalogue, as a viewer's.
bool summary_holds(std::string_view journal, const ReplaySummary &summary, const ScreenReplay::Prepare &prepare, std::string &why);

// the rules a bench's limits hold, in words ("readings by instruments, the debug panel hidden, at most 100x"; "" none)
std::string rules_words(std::string_view bench_json);

// m:ss (h:mm:ss past an hour) of seconds
std::string length_text(double seconds);

} // namespace lab
