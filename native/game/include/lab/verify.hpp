#pragma once

// (Stage 199, GAME_SPEC §13.7, Verified by playing; docs/TDD_199_VERIFY.md; the redesign's T-ED-2, R-ED-5) An
// experiment verified by playing it: its files of their formats and opened, then its tutorial played to its end
// through the screen by nothing but its own gestures, in three ways (strict, at a person's pace, free), every
// invariant checked; a run fails on a gesture whose thing is not on the screen or that is refused, a step that never
// passes, a clock that stands while no gesture is due, a failed invariant or tutorial, totals not conserved, and a
// report whose truth cannot be worked out at the end. The pupil that plays it is the tests' (Stage 41), moved here.
#include "lab/play.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"

#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lab {

// A pupil (GAME_SPEC §13.2): a screen with a tutorial, played with the pointer and nothing but the tutorial's own
// gestures, at once or as a person plays. A gesture is false, with why (the step it was on named), where the thing
// it names is not on the screen.
struct Pupil {
	std::unique_ptr<Ui> ui;
	// (Stage 222) set: every wait ends at its next frame, false ("stopped"); a play beside a screen, let go of
	const std::atomic<bool> *stop = nullptr;
	// (Stage 229) the screen's seconds its frames passed: what a person waits through
	double screen_s = 0.0;
	// (Stage 311) set: each frame the pupil asks for is given to this, not run on its screen (a play's person step: the
	// host's own frames pay it, lab/play.hpp)
	std::function<void(double seconds)> on_frame;
	void frame(double seconds);
	// (Stage 299) follow_through ends once this step has passed (-1: the whole run)
	int last_step = -1;
	// (Stage 299) told at each frame of a wait, before it (the step not yet passed, its gestures made): true ends the
	// run there (`ended`: a part's end)
	std::function<bool()> at_wait;
	// (Stage 399) told after each frame of follow_through's waits (VerifyOptions::on_wait's frames)
	std::function<void()> after_frame;
	bool ended = false;
	// (Stage 299) the current step's gestures made already (a point taken in its wait): follow_through waits alone
	bool mid = false;
	// (Stage 299) where the play stands, between steps or in a step's wait (`mid`) ("chem-verify-point/1": the screen's
	// resume point, what its frames owe, the screen's seconds, its lab's digest), and the play set there (refused, with
	// why: nothing is set); a strict run goes on from one digest for digest
	std::string point(bool in_wait = false) const;
	bool from_point(std::string_view text, std::string &why);

	// the bench and the tutorial as text; null, with why, where either is refused
	static std::unique_ptr<Pupil> open(std::string_view bench, std::string_view tutorial, bool strict, std::string &why);
	// (Stage 695, GAME_SPEC §12.8) a bench with no tutorial, left to itself as a person watches it: one step, the clock
	// sped to 60x, then SECONDS of the lab's waited (the smooth walk's for an experiment with no tutorial)
	static std::string watching_tutorial(const std::string &title, double seconds);

	const TutorialView &tutorial() const { return ui->tutorial()->view(); }
	// " (step N: its title)", for a reason
	std::string where() const;
	bool at(const std::string &what, float &x, float &y, std::string &why);
	bool click(const std::string &what, std::string &why);
	bool drag(const std::string &what, const std::string &to, std::string &why, TutorialGesture::Button button = TutorialGesture::Unnamed);
	void type(const std::string &text);
	bool carried_onto_vessel(const std::string &id, const std::string &to) { return lab::carried_onto_vessel(*ui, id, to); }
	// a paused clock (a timer fired) played on, as the card says
	bool resume(std::string &why);
	// a gesture at once
	bool play(const TutorialGesture &g, std::string &why);
	void end_tip(); // (Stage 1522) frames until no tip is under way: what is read next is read of all of it
	// a gesture as a person makes it: a second and a half to read and reach, the pointer moved across the screen frame
	// by frame, the clock running
	bool person(const TutorialGesture &g, std::string &why);
	// (Stage 288, GAME_SPEC §13.18, its fourth part) a gesture by its keyboard twin, as a person makes it with no pointer:
	// a second and a half to read, then a key a fifth of a second; a click the focus moved to the thing by keys, then
	// Enter; a drag the focus to what is taken, Enter, the focus to where it goes, Enter (Shift+Enter: the menu, onto a
	// vessel it pours into); a slider at a value, or a plunger at a volume, its arrows to it; typed text typed
	bool keys(const TutorialGesture &g, std::string &why);
	// a key pressed and a fifth of a second passed
	void press(Ui::Key key, uint32_t codepoint = 0);
	// the focus moved to `what` by keys alone (Tab and Shift+Tab, the arrows within a grid, Tab into a square's controls),
	// at most a press for each of the screen's stops; false, with why, where it never gets there
	bool reach(const std::string &what, std::string &why, const std::string &or_means = std::string());
	// whether the focus is on `what` (a bench's square: on what stands there)
	bool focused_on(const std::string &what) const;
	bool find_in_cabinet(const std::string &what, std::string &why);
	bool square_of(const std::string &what, std::string &square, std::string &why);
	bool square_side(const std::string &square, float &side) const; // (Stage 290) a square's side on the screen now
	std::optional<ItemView> item(const std::string &id) const;
	// a supply none of whose copies is out
	bool supplied(const std::string &id) const;
	// the step's checks not yet holding, with what they wait on
	std::string open_checks() const;
	// frames of `each` s until `done`, at most `seconds` of the lab's time; false, with why, where it waits longer,
	// where a strict screen's clock waits for a gesture its step's gestures did not make, or where the lab failed
	bool watch(const std::function<bool()> &done, double seconds, double each, std::string &why);
	int64_t wait_until(double seconds) const; // (Stage 508) the tick a wait of at most `seconds` is given up at
	void frames(int n);
	// where a person lets go: on an item, its middle; in the outbox, on whatever was handed in last
	bool target(const std::string &what, float &x, float &y, std::string &why);
	void move(float x0, float y0, float x1, float y1, bool down);
	bool drawn(const std::string &text);
};

// The whole run, each step's gestures played at once and then the lab waited on (at most `wait_s` of the lab's time a
// step, a third of a second's frame at a time); strict or free, as the screen is. false, with why, at the first
// gesture missed or refused, the first wait too long or clock standing, a failed lab or tutorial. `played`: the
// gestures played. (Stage 204) `passed`: told each step's index and title as it passes.
// (Stage 399) ON_WAIT: VerifyOptions::on_wait's, told as a strict run's waits go (Wait: 0 Start, 1 Resumed, 2 Frame)
bool follow_through(Pupil &p, double wait_s, std::string &why, int *played = nullptr, const std::function<void(int step, const std::string &title)> &passed = {},
		const std::function<void(const Lab &lab, int step, const std::string &title, int what)> &on_wait = {});
// The whole run as a person plays it: a second and a half before each gesture, the pointer moved across the screen,
// then the card read every half second while the lab is waited on (at most `wait_s` a step); false, with why, as
// follow_through, and where the clock stands while the step waits.
bool play_as_person(Pupil &p, double wait_s, std::string &why, int *played = nullptr, const std::function<void(int step, const std::string &title)> &passed = {});
// (Stage 288) the same by keys alone: each gesture its keyboard twin (Pupil::keys), a paused clock played on by keys;
// (Stage 566) and in a long wait the clock sped up by keys (past a minute of the lab's 10x, past five 60x), as it was again after it
bool play_by_keys(Pupil &p, double wait_s, std::string &why, int *played = nullptr, const std::function<void(int step, const std::string &title)> &passed = {});

enum class VerifyMode { Strict, Person, Free, Keys }; // (Stage 288: Keys)
const char *verify_mode_name(VerifyMode mode);

struct VerifyOptions {
	std::vector<VerifyMode> modes{ VerifyMode::Strict, VerifyMode::Person, VerifyMode::Free };
	// (Stage 203) the unknowns' sweep: each range at its low end, middle and high end, each one_of entry, the others at
	// their middle or first entry, each played strict
	bool unknowns = false;
	// (Stage 204) the strict run's golden record: after each step its digest and what instruments read, at the end the
	// report's truths and answers
	bool record = false;
	double wait_s = 21600.0; // the longest a step is waited on, of the lab's time (six hours: alum's cooling takes over five)
	// (Stage 237) set: the run going stops at its next frame ("stopped"), and none starts after it (the author's "test",
	// its file changed)
	const std::atomic<bool> *stop = nullptr;
	// (Stage 237) told each run as it starts ("strict", "person", "free", the sweep's point) and each step a run passes
	// ("strict: step 3 of 9"), on the thread verify runs on
	std::function<void(const std::string &)> progress;
	// (Stage 240) the strict run's lab as it ended kept (VerifyRun::end): the author's report reads its truths there
	bool keep_end = false;
	// (Stage 299) a strict run in parts: told each step's point as it passes (the experiment, the step's index, the
	// golden lines so far, the point); begun from a point (`from`: its lines go on from the point's), and ended once
	// `last_step` has passed (a part: no report line, no end's checks)
	std::function<void(const std::string &id, int step, int lines, const std::string &point)> on_point;
	std::string from;
	int last_step = -1;
	// (Stage 299) where a strict run stands: a step's index, the lab's ticks, and whether in its wait (before a frame)
	// or as it passed; the first time a run stands there names it
	struct At {
		int step = -1;
		int64_t ticks = -1;
		bool mid = false;
		bool operator==(const At &) const = default;
	};
	// told each place a strict run stands at (each wait's frame and each step's passing), for the CPU it took to get
	// there (where a record's points go); the points taken at `take_at` (on_point told each, its lines the steps passed);
	// a part ended at `end_at` (step -1: none)
	std::function<void(const std::string &id, const At &at)> on_at;
	std::vector<At> take_at;
	// (Stage 462) an experiment's own places to take its points at (where it is named: its take_at, not take_at's)
	std::map<std::string, std::vector<At>> take_at_of;
	At end_at;
	// (Stage 399) a strict run's waits, told where chem_tool pace samples its own play (the same play, digest for
	// digest): right after a step's gestures (Start; Resumed where a part begins in the step's wait, its gestures made),
	// and after each frame of the step's wait (Frame). The lab as it stands, the step's index and title; what is told
	// changes nothing of the run (a sample runs on a copy)
	enum class Wait { Start, Resumed, Frame };
	std::function<void(const Lab &lab, int step, const std::string &title, Wait what)> on_wait;
};

struct VerifyRun {
	VerifyMode mode = VerifyMode::Strict;
	bool ok = false;
	std::string why; // where it failed ("" where it passed)
	int gestures = 0;
	double seconds = 0.0; // of the lab's time it took
	// (Stage 229, GAME_SPEC §13.7) the screen's seconds it passed, and its cards' reading (lab/times.hpp): a person run's
	// are the experiment's time
	double screen_s = 0.0, reading_s = 0.0;
	std::vector<std::string> warnings; // (Stage 203) a tolerance tighter than the readings support
	std::string point; // (Stage 203) the sweep's: its unknown and where in its range ("" the bench as it is)
	// (Stage 204) its golden record (the strict run's, asked for): a line a step ({"i", "do", "step", "digest"}) and its
	// readings (lab/record.hpp's lines), the last line the report's
	std::vector<std::string> digests, readings;
	// (Stage 299) a part of a strict run (VerifyOptions::from, last_step): its lines the golden record's from first_line
	bool part = false;
	int first_line = 0;
	// (Stage 299) the lab's digest where a part ended at its end point (VerifyOptions::end_at): the next point's
	std::string end_digest;
	// (Stage 240) the strict run's lab as it ended, asked for (VerifyOptions::keep_end) and played through
	std::shared_ptr<const Lab> end;
};

struct Verified {
	std::string id;
	bool ok = false;
	std::vector<std::string> problems; // the static checks' (its files, the catalogue's; Stage 203, the lints' errors)
	std::vector<std::string> warnings; // (Stage 203) the lints' and the runs' warnings: none fails it
	std::vector<VerifyRun> runs; // one a mode asked for, where it has a tutorial and its files opened
};

// The experiments of a catalogue ("chem-experiments/1", its files by their paths read by `read`, as Ui::experiments
// takes them): the catalogue opened whole (its own checks), then each experiment named in `ids` (all of them where
// none is named) verified. false, with why, where the catalogue is not one or names no such experiment.
bool verify(std::string_view catalogue_json, const std::function<std::optional<std::string>(const std::string &path)> &read, const std::vector<std::string> &ids,
		const VerifyOptions &options, std::vector<Verified> &out, std::string &why);
// (Stage 204) a run's golden record against the one kept (its digests' and its readings' texts, a line each): 0 the
// same digest for digest; 3 a digest moved with every reading within its resolution of the record's (the outcome as
// it was); 1 a reading beyond it, or records not to be compared (a step more or less). (Stage 912) The readings are
// compared where the digests are the same too: a record whose two files are two builds' is not the same. `report`: what moved, to read.
// (Stage 299) a part's lines against the record's own lines, from its first.
int golden_compare(const VerifyRun &run, std::string_view digests, std::string_view readings, std::string &report);
// the record's texts as files hold them
std::string golden_text(const std::vector<std::string> &lines);

// what verify found, as JSON ({"ok": ..., "experiments": [{"id", "ok", "problems", "warnings", "runs": [{"mode", "ok",
// "why", "gestures", "seconds", "point"?}]}]})
std::string verified_json(const std::vector<Verified> &verified);

} // namespace lab
