#pragma once

#include "lab/screen_replay.hpp"

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// What the instructor sees (Stage 211, GAME_SPEC §13.9, docs/TDD_211_ANALYTICS.md; T-EXP-6, R-EXP-5): a class's
// submissions, each verified and replayed headless (D10), and read along the way. Nothing more is collected: every
// number is the journal's, replayed (D11).
namespace lab::analytics {

// a report item as the instructor sees it: the student's answer and check, and its truth whether checked or not
struct Item {
	std::string label, unit;
	std::string answer; // as typed; a choice item's picks, "; " between
	std::optional<double> prediction, truth, distance, share; // distance: the answer less the truth; share: of the truth
	double tolerance = 0.0;
	bool relative = false;
	bool within = false; // as the student's check judged it; one not checked, as "check" would judge it at the mark
	bool checked = false, checked_within = false; // the student's own check, and what it said
	std::string holds; // a choice item's choices that hold, "; " between
	std::string why; // where it could not be judged
};

// a tutorial step: when it was entered and left, on the screen's clock (s) and the lab's (ticks)
struct Step {
	int index = 0;
	std::string title;
	double entered_s = 0.0, left_s = -1.0; // -1: not left
	int64_t entered_ticks = 0, left_ticks = -1;
	bool failed = false;
};

// something that happened, by when: "reading" (the first), "check", "warning", "danger", "rollback", "failed",
// "complete"
struct Event {
	double s = 0.0;
	int64_t ticks = 0;
	std::string kind, text;
};

struct Student {
	// the submission
	std::string file, experiment, title, build;
	bool same_build = false, verified = false;
	std::string why; // not verified: what differs
	// the outcome, at the mark
	std::vector<Item> items;
	int within = 0;
	std::string tutorial = "none"; // "running", "complete", "failed", "none"
	int step = 0, steps = 0;
	std::string failure;
	bool invariants_held = true;
	// the timeline
	double screen_s = 0.0, active_s = 0.0, lab_s = 0.0;
	std::optional<double> first_reading_s;
	int notebook = 0, by_instruments = 0, written = 0;
	int commands = 0, refused = 0, rollbacks = 0, warnings = 0, dangers = 0, checks = 0;
	std::map<std::string, int> commands_by_item;
	std::vector<Step> timeline;
	std::vector<Event> events;
};

constexpr double ACTIVE_WITHIN_S = 60.0; // the screen's time within this of an input is active

// a submission (its bytes, its file's name) verified and replayed: what it says. `prepare`: the catalogue the student's
// screen had. One that does not verify: `verified` false, `why`, and nothing else read
Student analyse(std::string_view bundle, std::string file, const ScreenReplay::Prepare &prepare);

// the class: a table a student (class.csv), an item a row (items.csv), and both with each student's timeline as one
// page (class.html: its style inline, no script). No time of the machine that made them: a function of the bundles
std::string class_csv(const std::vector<Student> &students);
std::string items_csv(const std::vector<Student> &students);
std::string class_html(const std::vector<Student> &students, std::string_view title);

std::string clock(double seconds); // m:ss, or h:mm:ss past an hour

} // namespace lab::analytics
