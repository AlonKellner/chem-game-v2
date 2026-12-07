#pragma once

#include "lab/lab.hpp"
#include "lab/tutorial.hpp"

#include <nlohmann/json.hpp>

#include <functional>
#include <string>
#include <string_view>
#include <vector>

// The tutorial recorder (Stage 234, GAME_SPEC §13.11; §18 D18): a person's input on the screen, named, as the gestures
// a tutorial's `play` holds; what the steps' checks are proposed from, and their drafted text.
namespace lab {

class TutorialRecorder {
public:
	// the name at a place of the screen, `from` where a drag began (Ui::name_at)
	using Namer = std::function<std::string(float x, float y, std::string_view from)>;
	// whether an item carried there is put down with the right button as a play puts it (carried_onto_vessel: a
	// vessel poured from by the menu); a press with the other button does something a play does not (nothing, or a
	// pour held by hand) and is not recorded
	using Dropper = std::function<bool(const std::string &id, const std::string &to)>;
	explicit TutorialRecorder(Namer namer, Dropper dropper = {}) : namer_(std::move(namer)), dropper_(std::move(dropper)) {}

	// a pointer's event, before the screen takes it (screen pixels; `right` the right button)
	void pointer(float x, float y, bool down, bool right);
	// after the screen took an event: whether it holds an item in hand (picked up by a click, Stage 27)
	void held(bool carrying);
	// text typed, or a key as a typing writes it ("\n" Enter, "\b" Backspace, "\x1b" Escape)
	void typed(std::string_view text);

	// the gestures recorded, and those since the last take
	const std::vector<TutorialGesture> &gestures() const { return gestures_; }
	std::vector<TutorialGesture> take();

	// a name the recorder leaves out: its own bar's ("recorder:...")
	static bool own(std::string_view name) { return name.substr(0, 9) == "recorder:"; }

private:
	void add(TutorialGesture g);
	Namer namer_;
	Dropper dropper_;
	std::vector<TutorialGesture> gestures_;
	size_t taken_ = 0;
	bool down_ = false, right_ = false, moved_ = false, consumed_ = false, typing_ = false;
	float px_ = 0.0f, py_ = 0.0f;
	std::string pressed_; // the name pressed
	std::string clicked_; // an item clicked with the left button: picked up, or a click (told by held)
	std::string hand_; // the item in hand, picked up: the next press is where it goes
	std::string line_; // (Stage 278) a handle's line begun by a click: the next press is where it ends, a drag's
};

// A step's checks proposed from what changed over it (§3.3): conditions (a tutorial's `when`) in order: an item's
// place, what it is under, on or stands in; a species' grams past nine tenths of its change; a temperature likewise;
// a valve; stirring, a cap, a flame; a reading recorded; a number noted; the clock's speed. Each is false in `before`
// and true in `after` (holds), the rest left out.
struct StepEnd {
	const LabView &view;
	double speed = 1.0;
};
std::vector<nlohmann::json> propose(const StepEnd &before, const StepEnd &after);
// whether a condition (a tutorial's `when`, of the lab's keys and the speed) holds there; false with why where it is
// not read
bool holds_when(const nlohmann::json &when, const StepEnd &at, std::string &why);

// a check in words, as a tutorial's check's `text` says it: "the burner is under the beaker"
std::string described(const nlohmann::json &when);

// A step's title and text drafted from its gestures (§3.3), its items by their labels: "Pick up the flask and put it
// on the bench."
struct Drafted {
	std::string title, text;
};
Drafted draft(const std::vector<TutorialGesture> &gestures, const LabView &view);

} // namespace lab
