#pragma once

#include "lab/screen_replay.hpp"

#include <chrono>
#include <memory>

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
	int64_t frame = 0; // (Stage 218) the frames before it was entered: a replay sought there shows the moment before (D13)
};

// something that happened, by when: "reading" (the first), "check", "warning", "danger", "rollback", "failed",
// "complete"
struct Event {
	double s = 0.0;
	int64_t ticks = 0;
	std::string kind, text;
	int64_t frame = 0; // (Stage 218) the frames before it was seen: a replay sought there shows the moment before (D13)
};

struct Student {
	// the submission
	std::string file, experiment, title, build;
	bool same_build = false, verified = false;
	std::string why; // not verified: what differs
	// (Stage 218) whether its journal can be watched (verified or not), and where its replay stopped agreeing with its
	// record (-1: it did not; a file in it differs, or it was not replayed)
	bool watchable = false;
	int64_t differs_frame = -1;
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

// (Stage 218) A submission read a little at a time (what a screen does each frame): `work` replays records until the
// deadline or its end (true while there is more). Where the cuts fall changes nothing: it is `analyse`'s, byte for byte
class Reading {
public:
	Reading(std::string bundle, std::string file, ScreenReplay::Prepare prepare);
	~Reading();
	Reading(Reading &&) noexcept;
	Reading &operator=(Reading &&) noexcept;
	bool work(std::chrono::steady_clock::time_point deadline);
	bool done() const;
	const Student &student() const; // what is read so far; the whole once done
	const std::string &journal() const; // the bundle's journal, once opened ("" where it has none)

private:
	struct Impl;
	std::unique_ptr<Impl> impl_;
};

// (Stage 218) A class read a little at a time: submissions added by name, read in the order added
class Class {
public:
	explicit Class(ScreenReplay::Prepare prepare = {});
	void add(std::string name, std::string bundle);
	bool work(double seconds); // reads on for at most this long of the machine's time; true while any is still to read
	size_t size() const { return readings_.size(); }
	size_t read() const; // how many are done
	bool is_read(size_t i) const { return readings_[i].done(); }
	const Student &student(size_t i) const { return readings_[i].student(); }
	std::vector<Student> students() const; // those read, in the order added
	const std::string &journal(size_t i) const { return readings_[i].journal(); }

private:
	ScreenReplay::Prepare prepare_;
	std::vector<Reading> readings_;
	size_t next_ = 0;
};

// the class: a table a student (class.csv), an item a row (items.csv), and both with each student's timeline as one
// page (class.html: its style inline, no script). No time of the machine that made them: a function of the bundles
std::string class_csv(const std::vector<Student> &students);
std::string items_csv(const std::vector<Student> &students);
std::string class_html(const std::vector<Student> &students, std::string_view title);

std::string clock(double seconds); // m:ss, or h:mm:ss past an hour

} // namespace lab::analytics
