#pragma once

#include <map>
#include <string>
#include <string_view>

// Each experiment's time at a person's pace (Stage 229, GAME_SPEC §13.7; the roadmap's T-TEACH-7, R-TEACH-9): what
// verify's person run passed of the screen's own seconds (its gestures, its waits at the speeds its tutorial sets),
// and its cards read at a slow reader's pace. Kept in data/times.json (chem-times/1), shown in the experiments' list
// and on the trust page.
namespace lab {

// a slow reader's pace, words a minute (a design value: a student reading instructions and doing what they say)
constexpr double READING_WORDS_PER_MINUTE = 120.0;

// the seconds a tutorial's cards take to read: each step's title, text and why, each report item's label
double reading_seconds(std::string_view tutorial_json);

struct ExperimentTime {
	double screen_s = 0.0, reading_s = 0.0;
	// the whole, in minutes, at least one
	int minutes() const;
	bool operator==(const ExperimentTime &) const = default;
};

// chem-times/1: {"format", "note", "experiments": {id: {"screen_s", "reading_s", "minutes"}}}; false, with why, for
// another text
bool read_times(std::string_view text, std::map<std::string, ExperimentTime> &out, std::string &why);
std::string times_json(const std::map<std::string, ExperimentTime> &times);

// a time against the one kept, each of its seconds (Stage 936): 0 the same to a tenth of a second; 3 moved by at most a
// tenth of what is kept (kept again by --times); 1 beyond
int time_compare(const ExperimentTime &kept, const ExperimentTime &now);

} // namespace lab
