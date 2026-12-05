#pragma once

#include "lab/procedure.hpp"
#include "lab/screen_replay.hpp"

#include <atomic>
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
	// (Stage 229) whose: the student's id and their group's, as the bench they played names them ("" for none)
	std::string student, group;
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
	int merged = 0; // (Stage 229) entries merged in from members' notebooks (not in the three above)
	int commands = 0, refused = 0, rollbacks = 0, warnings = 0, dangers = 0, checks = 0;
	std::map<std::string, int> commands_by_item;
	std::vector<Step> timeline;
	std::vector<Event> events;
	// (Stage 222) refusals by their reason's id, and its words as the replaying lab first said them
	std::map<std::string, int> refused_by_reason;
	std::map<std::string, std::string> reason_words;
	// (Stage 222) the instruments: the notebook's entries by the kind of what read them; the loggers set; the plot
	std::map<std::string, int> readings_by_instrument;
	int loggers = 0;
	std::string plot; // "y against x" ("": none drawn)
	bool fitted = false;
	// (Stage 222) the procedure as steps (procedure_steps), and its deviation from the class's reference (a Class sets it)
	std::vector<std::string> procedure;
	struct Deviation {
		std::string reference; // "the tutorial", or the submission's file
		int distance = 0;
		double share = 0.0; // of the longer
		std::vector<std::string> missed, added; // the reference's steps not taken; steps taken the reference has not
	};
	std::optional<Deviation> deviation;
};

// (Stage 222) A procedure as steps: each command run a word, its verb and the items it names ("take jar", "pour jar
// flask"; where, how much and how fast left out), a run of the same word one. From the screen's procedure (the lab
// shown's, Stage 205: what its lab report's procedure is written from); refused commands left out
std::vector<std::string> procedure_steps(const std::vector<ProcedureEntry> &procedure);
// (Stage 222) The edit distance between two procedures, with the alignment it implies (D15)
Student::Deviation deviation(const std::vector<std::string> &student, const std::vector<std::string> &reference, std::string reference_name);
// (Stage 222) The tutorial's own procedure: its bench opened, the tutorial played strict by its own gestures to its end
// (lab::follow_through), its steps; none, with why, where it is not played to its end (`stop` set: "stopped")
std::optional<std::vector<std::string>> tutorial_procedure(std::string_view bench, std::string_view tutorial, std::string &why, const std::atomic<bool> *stop = nullptr);

// (Stage 222) The class's mistakes, by experiment, over the students verified (D15: each count the students' summed)
struct Mistake {
	std::string what, words; // what it was (a reason's id, a notice's text, an item's answer); a reason's words
	int count = 0, students = 0;
	bool power_of_ten = false; // a wrong answer off by a power of ten
};
struct StepFigures {
	int index = 0;
	std::string title;
	int entered = 0, failed = 0;
	double mean_s = 0.0, longest_s = 0.0; // the time spent in it, on the screen's clock
};
struct ExperimentMistakes {
	std::string experiment, title;
	int students = 0, invariant_stops = 0, rollbacks = 0;
	std::vector<Mistake> refusals, notices, answers; // each most first
	std::vector<StepFigures> steps;
};
std::vector<ExperimentMistakes> mistakes(const std::vector<Student> &students);
std::string mistakes_csv(const std::vector<Student> &students); // a row a mistake: experiment, kind, what, count, students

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
	// (Stage 222) its experiment's bench and tutorial in the catalogue its replay had (none: none such, or not verified)
	const std::optional<std::pair<std::string, std::string>> &experiment_files() const;

private:
	struct Impl;
	std::unique_ptr<Impl> impl_;
};

// (Stage 218) A class read a little at a time: submissions added by name, read in the order added
class Class {
public:
	explicit Class(ScreenReplay::Prepare prepare = {});
	~Class(); // (a tutorial still playing: stopped at its next frame)
	Class(const Class &) = delete;
	Class &operator=(const Class &) = delete;
	void add(std::string name, std::string bundle);
	// (Stage 222) a submission read as its experiment's reference ("reference.zip"), not among the students; one marked
	// (set_reference) comes before it
	void add_reference(std::string name, std::string bundle);
	// reads on for at most this long of the machine's time (the references first); true while any is still to read
	bool work(double seconds);
	size_t size() const { return readings_.size(); }
	size_t read() const; // how many are done
	bool is_read(size_t i) const { return readings_[i].done(); }
	const Student &student(size_t i) const { return readings_[i].student(); }
	std::vector<Student> students() const; // those read, in the order added
	const std::string &journal(size_t i) const { return readings_[i].journal(); }

	// (Stage 222) Each experiment's reference (D15): a student marked, else a reference added, else its tutorial played by
	// its own gestures (beside: a thread of its own, started once its first student is read; the frame never waits).
	bool set_reference(size_t i); // student i (verified) its experiment's reference; false where it is not verified
	bool is_reference(size_t i) const;
	std::string reference_name(const std::string &experiment) const; // "" where it has none (yet)
	std::optional<Student::Deviation> deviation(size_t i) const; // student i's from its experiment's reference, where it has one
	bool references_pending() const; // a tutorial still playing
	void wait(); // until every tutorial started has played (a tool's, not a screen's)
	std::string reference_why(const std::string &experiment) const; // why its tutorial gave no reference ("" where it did, or none was played)

private:
	struct Played;
	ScreenReplay::Prepare prepare_;
	std::vector<Reading> readings_, references_;
	size_t next_ = 0, next_reference_ = 0;
	std::map<std::string, size_t> marked_;
	std::map<std::string, std::unique_ptr<Played>> played_;
	const std::vector<std::string> *reference_of(const std::string &experiment, std::string &name) const;
	void start_tutorial(const Reading &r);
};

// the class: a table a student (class.csv), an item a row (items.csv), and both with each student's timeline as one
// page (class.html: its style inline, no script). No time of the machine that made them: a function of the bundles
std::string class_csv(const std::vector<Student> &students);
std::string items_csv(const std::vector<Student> &students);
std::string class_html(const std::vector<Student> &students, std::string_view title);

std::string clock(double seconds); // m:ss, or h:mm:ss past an hour

} // namespace lab::analytics
