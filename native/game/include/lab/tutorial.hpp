#pragma once

#include "lab/lab.hpp"
#include "lab/quantity.hpp"

#include <optional>

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

// The tutorial (GAME_SPEC §13.2): the demo as steps, each with what to do, why,
// and checks read from the lab's state. A step is passed when all its checks
// hold; the tutorial is complete when every step is passed and its goal holds,
// and it fails, until a reset, when one of its failures happens. It only reads
// the lab: it never commands it. Data: data/tutorials/*.json ("chem-tutorial/1").
namespace lab {

struct TutorialCheck {
	std::string text;
	bool done = false;
	bool wait = false; // the lab is waited on for it, not a gesture
	std::string now; // the measured value it waits on: "3.214 g", "184.2 C"; empty when it has none
};

// A gesture a step asks for, named as Ui::locate names things.
struct TutorialGesture {
	bool drag = false; // a drag from `what` to `to`; otherwise a click on `what`
	std::string what, to;
	std::string type; // text typed into the focused field (then `what` is empty)
	// (Stage 691, GAME_SPEC §13.2 "The button the card names") an item carried onto another: the button its card's text
	// names for putting it there ("right-click the flask", "click the balance"), or none
	enum Button : int8_t { Unnamed, Left, Right };
	Button button = Unnamed;
};

// What the screen's part editor holds while it is open (§13.3), as a
// tutorial's checks read it ("editor").
struct TutorialEdit {
	std::string editing; // "", "monitor", "timer", "rig", "choose"
	std::string part; // the part being set, or the rig's source
	Quantity quantity; // a monitor's
	Comparison::Op op = Comparison::Below;
	std::string value; // a monitor's first value, as typed
	std::string item, control; // a rig's
};

// What the screen holds that a tutorial's checks may read besides the lab.
struct TutorialScreen {
	double speed = 1.0;
	bool broken = false; // the lab stopped on an invariant
	bool paused = false;
	std::string selected; // the item selected, "" for none
	TutorialEdit edit;
	int predicted = 0; // how many of the report's predictions are made (Stage 55)
	std::string calculated; // what the calculator has worked out, shown: "mass", "moles", "solution", "dilution", "reaction" (Stage 58)
	double lights = 1.0; // the room's lights, a share of their full light (Stage 90)
};

struct TutorialView {
	enum State : int32_t { Running = 0, Complete = 1, Failed = 2 };
	State state = Running;
	int step = 0; // the current step, from 0; equal to `steps` once every step is passed
	int steps = 0;
	std::string part; // "Stage 1: gas from malachite"
	std::string title, text, why;
	// (Stage 1254, GAME_SPEC §13.26) the step's text and why with their names kept, "{name:<species>|<words>}", for the
	// card's runs; "" where it names none (what is read, said and searched is `text` and `why`, the words alone)
	std::string text_marked, why_marked;
	// (Stage 1363, GAME_SPEC §13.2 "What is left of a step") the step's text without its parts whose checks all hold: what
	// "Not now" and the screen's other reminders say; the whole text while no part is done
	std::string left;
	std::vector<TutorialCheck> checks;
	std::string failure; // why it failed
	std::vector<std::string> results; // what was made, measured, once complete
};

// A result the student reports at the end (GAME_SPEC §13.2, Stage 54): what it is and its unit; its truth, an expression
// over the lab's quantities worked out when it is checked (lab/notebook.hpp's `evaluate`); the textbook's ideal, if
// any; how close counts (absolute, or a share of the truth when `relative`); and why the three may differ.
// (Stage 85) one of a report item's choices: its label, and its truth, an expression that is above zero where it holds
// (an ion present, a shift's direction)
struct TutorialChoice {
	std::string label, truth;
};

struct TutorialReport {
	std::string label, unit, truth;
	// (Stage 203) what a student works out from the notebook (lab/notebook.hpp's evaluate over its entries); "" none
	std::string answer;
	// (Stage 85) an answer that is no number: the choices that hold, picked from these (one only where `single`)
	std::vector<TutorialChoice> choices;
	bool single = false;
	std::optional<double> ideal;
	double tolerance = 0.0;
	bool relative = false;
	std::string why;
	bool predict = false; // (Stage 55) asked for as a prediction before the run, then shown beside the result
};

class Tutorial {
public:
	// null, with the reason in `why`, when the text is not a tutorial, or names
	// an item the bench does not have or a species the tables do not.
	static std::unique_ptr<Tutorial> open(std::string_view tutorial_json, const LabView &bench, std::string &why);
	~Tutorial();

	// Reads the lab after a frame or a gesture: passes the steps whose checks
	// hold, in order, and fails or completes. `speed` is the screen's clock;
	// `broken` is the lab having stopped on an invariant.
	void follow(const LabView &view, double speed, bool broken);
	void follow(const LabView &view, const TutorialScreen &screen);
	// From the first step again (the screen's reset).
	void restart();
	// (Stage 196, GAME_SPEC §13.9) where it stands, as JSON (its state, step, failure, each result's start, least and
	// most, when its step began: chem-screen/1's `tutorial_state`), and set to that again on the lab it was taken on
	// (false, with why, where it is not of this tutorial: another count of steps or results)
	std::string state() const;
	bool restore(std::string_view state_json, const LabView &view, std::string &why);

	const TutorialView &view() const;
	// what the student reports at the end (Stage 54)
	const std::vector<TutorialReport> &report() const;
	// The current step's gestures, in order, while a check that is not waited
	// on is still open: the screen points at the last one it can find, a test
	// plays them all.
	const std::vector<TutorialGesture> &gestures() const;
	// (Stage 560) and all of them, whatever checks are open: what the step lets a hand go on doing while it waits
	const std::vector<TutorialGesture> &step_gestures() const;
	// Running, and the current step waits on the lab alone: every check still
	// open is waited on. While a tutorial runs and is not waiting, the screen
	// holds its clock: the lab's time passes only while there is nothing to do.
	bool waiting() const;
	// (Stage 404) what the lab's runs watch for while the current step runs: its checks as quantities compared with
	// values, every one of them a run can read each step (a species' mass, a temperature, a quantity compared), those
	// it waits on above all; none where a check it waits on is of another kind (it is followed a second at a time)
	const std::vector<Watch> &watches() const;
	// Whether the current step's checks that ask for a gesture would all hold
	// in this view and screen; the first that would not, in `missing`. It
	// changes nothing: the screen asks it before a command the step's last
	// gesture makes, and refuses one that would leave the step undone (§13.2).
	bool would_pass(const LabView &view, const TutorialScreen &screen, std::string &missing) const;
	// (Stage 164, GAME_SPEC §13.1: the lab's steps on a thread of their own) What following a view would do, asked
	// without doing it, for a screen whose lab steps on another thread: `settled`, follow() would leave the tutorial's
	// step and state as they are (none of its failures holds, its step's checks do not all hold, the lab is whole);
	// `sampled`, what follow() would track of the view (each result's quantity as it reads, in the results' order);
	// `merge`, that tracked, as follow() tracks it. So a view that is settled is followed by merging its sample, and
	// one that is not, by follow().
	bool settled(const LabView &view, const TutorialScreen &screen) const;
	std::vector<std::optional<double>> sampled(const LabView &view) const;
	void merge(const std::vector<std::optional<double>> &sample);
	const std::string &title() const;

private:
	struct Impl;
	explicit Tutorial(std::unique_ptr<Impl> impl);
	std::unique_ptr<Impl> impl_;
};

} // namespace lab
