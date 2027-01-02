#pragma once

#include "lab/ui.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

// A play (Stage 33): what a hand does on the screen, as data, a frame at a time. The same scenes are timed on
// a host's GPU and counted in the tests (a frame's rays, GAME_SPEC §18: O13), so what is measured is what is
// held. Nothing of the game is decided here: a play gives the screen its pointer, as a host's mouse does.
//
// "chem-play/1": {"format": "chem-play/1", "steps": [step, ...]}, a step:
//   "to":     where the pointer goes, a named thing (Ui::locate: "item:acid", "square:4,8", "stir:flask") or
//             [x, y]; without it the pointer stays. (Stage 78) A thing a list holds scrolled out of sight
//             ("experiment:<id>") is scrolled to first, as a hand turns the wheel over the list (scroll_to). (Stage 537)
//             "busiest" or "busiest@u,v": the vessel on the bench there is the most to see in (lab::busiest), at that place of it
//   "frames": how many frames the step takes (1 without it); the pointer glides there evenly over them
//   "button": what the button does on the step's last frame: "click", "right" (a click of the right button),
//             "down" (pressed, and held through the steps after), "up" (let go); without it, as it was
//   "mark":   a name for the step's frames (what a host times, what a test counts)
//   "do":     (Stage 42) a lab command, given on the step's first frame (a bench set out as a test sets it)
//   "zoom":   (Stage 42) the room's view zoomed by this factor about the pointer on each of the step's frames (a
//             wheel turned: a notch a frame)
//   "pan":    (Stage 330) [dx, dy]: the room's view moved by so many pixels of the screen on each of the step's frames,
//             as two fingers drag it (Ui::pan)
//   "middle": (Stage 537) true, with "to": the room's view moved over the step's frames until that thing is in its middle
//             (as far as the room goes), the pointer on it
//   "rest":   (Stage 187) true: the step's frames begin once the view is at rest (Ui::view_moving: a zoom's last
//             notch VIEW_QUIET_MS of the clock before); the frames until then are given, unmarked, the pointer still
//             (no more than WAIT_MOST of them)
//   "shot":   (Stage 42) a name for a picture of the screen a host takes after the step's last frame
//   "type":   (Stage 58) text typed on the step's last frame, after its button, a key a character ((Stage 220) "\n"
//             Enter, "\b" Backspace, "\u001b" Escape)
//   "key":    (Stage 262, GAME_SPEC §13.18) a key pressed on the step's last frame, after its text: "tab", "backtab",
//             "up", "down", "left", "right", "enter", "space", "menu" (Shift+Enter: the menu), "escape", "backspace"
//   "until":  (Stage 262) with "key": the key pressed a press every `frames` frames until the keyboard's focus is on
//             this name (Ui::focused), in this group (a11y::Element::group: "bench", "cabinet", ...), or on a square
//             with it standing there; no more than KEYS_MOST presses (then `missed` is it)
//   "arrows_to": (Stage 262) the arrow towards this name pressed a press every `frames` frames until the focus is on it
//             (or on a square it stands on), the arrow along the farther of the two directions; no more than KEYS_MOST
//   "person": (Stage 311) the tutorial open played to its end as a person plays it (lab::play_as_person: a second
//             and a half to read and reach before each gesture, the pointer moved across the screen, the lab waited
//             on), for at most this many seconds of the screen: the same pupil `chem_tool verify` plays, on a thread
//             of its own taking turns with the frames (it acts only while a frame waits for it, before the frame), each
//             frame it asks for paid by the frames' own seconds. Its frames are marked the step's mark (or "person")
//             and ": acting" or ": waiting" (a wait on the lab: a frame it asked for of more than a sixtieth)
//   "to_wait": (Stage 537) true, with "person": its seconds spent, the person goes on until they next wait on the lab
//             (TO_WAIT_MOST times its seconds at the most): left as something runs, nothing in hand and no panel open
// The keys' steps take no "to", "button" or "type": a person at the keyboard alone (data/plays/keyboard.json).
namespace lab {

// (Stage 78) A named thing a scrolled list holds out of sight (the experiments' list: "experiment:<id>", GAME_SPEC
// §13.7): the wheel turned over the list ("experiments:scroll") a notch at a time, towards its end until the bar stops,
// then towards its start, until the thing is on the screen. true when it is (at once when it already was); false when
// the list does not hold it in sight anywhere (closed, or left by its search). Only the screen's own gestures: what a
// player's hand does to find a row. (An item scrolled out of the cabinet's sight, "item:<id>": the wheel over the
// cabinet, "cabinet:scroll", down then up, a notch at a time, no more than the items' count each way.)
bool scroll_to(Ui &ui, std::string_view what);

// (Stage 679, GAME_SPEC §13.1) The points a hand's glide from (x, y) goes by to reach WHAT where it cannot go straight to
// it: a name in a shut panel, by the panel's booknote and into the panel beside it; one the open panels cover, by an
// empty place of the top bar (they shut). Empty where it is in sight from (x, y), or nowhere. (It moves the pointer to
// look: the glide starts again from (x, y).)
std::vector<float> way_by_note(Ui &ui, std::string_view what, float x, float y, bool down);

// (Stage 679) WHAT brought into sight as a hand that jumps finds it (a host's test, `cg_ui_reveal`): scrolled to, then,
// where a shut panel holds it, the pointer left over that panel's booknote (it opens, and stays open while the pointer
// goes on into it); where the open panels cover it, the pointer left off them (they shut). true where it is on the screen then.
bool bring_into_sight(Ui &ui, std::string_view what);

// (Stage 537) The vessel on the screen a person looks at most closely, by what it holds: the one with the most vessels
// standing in it; of those, the one that holds the most; then the largest. As the name of a thing ("item:<id>" and `at`,
// "@u,v" or nothing); "" with no vessel on the screen.
std::string busiest(Ui &ui, std::string_view at = {});

// (Stage 132) A tutorial's gestures as a hand makes them at once (what the tests' pupil does, and `chem_tool study
// pace`): a click on a named thing (an item's with the right button, which chooses it; an item's valve or stirring
// with the item chosen first; a row of the experiments' list scrolled to), a drag (an item carried: a click to take it
// up, one to put it down, onto a vessel with the right button; a plunger's handle moved over a second and held half
// a second more, the clock running; anything else pressed, moved and let go), or text typed. false, with `missed` the
// name, when a thing it names is not on the screen.
bool tap(Ui &ui, const std::string &what, std::string &missed);
// (Stage 691) BUTTON: the one its card names for putting an item there; none: the right one where it pours into what is there
bool drag(Ui &ui, const std::string &what, const std::string &to, std::string &missed, TutorialGesture::Button button = TutorialGesture::Unnamed);
bool perform(Ui &ui, const TutorialGesture &gesture, std::string &missed);
// (Stage 691, GAME_SPEC §13.3) whether a thing in hand could pour or tip into another, wherever that stands: the screen's
// own rule for both buttons over a vessel (a burette or a pipette delivers by its tip; a drained funnel's residue is
// scraped out)
bool pours_into(const ItemView &carried, const ItemView &target);
// (Stage 1858, GAME_SPEC §13 The filter paper) whether a funnel's paper is drained: no more liquid in it than its papers and
// what lies on them keep wet (Stage 773); whether `a` is a paper cone over a funnel it goes in; and whether `f` is a funnel
// whose paper, drained, a hand takes out
bool paper_drained(const ItemView &f);
bool paper_over_funnel(const ItemView &a, const ItemView &b);
bool paper_to_take(const ItemView &f);
// whether a thing stands where a hand reaches it: on the bench, on, under or in another, or in an open circuit
bool in_reach(const ItemView &thing);
// whether an item carried onto `to` is poured or tipped into it (the right button: the menu), not put down beside it
bool carried_onto_vessel(Ui &ui, const std::string &id, const std::string &to);
// (Stage 234) the same read from a view: what the recorder holds a person's drop to
bool carried_onto_vessel(const LabView &view, const std::string &id, const std::string &to);

class Play {
public:
	static constexpr int WAIT_MOST = 2000; // (Stage 187) frames a step waits for the view's rest, at most
	static constexpr double TO_WAIT_MOST = 5.0; // (Stage 537) a person step's seconds, at most, where it goes on to a wait
	static constexpr int KEYS_MOST = 200; // (Stage 262) presses a step's "until" or "arrows_to" takes, at most
	static bool read(std::string_view json, Play &out, std::string &why);
	// The next frame's gestures, given to the screen before its frame(). false once the play is over.
	// (Stage 311) `seconds`: the frame's, as the screen is about to be given it (what a person step's frames pay)
	bool next(Ui &ui, double seconds = 1.0 / 60.0);
	bool whole_room() const { return whole_room_; } // (Stage 1769) the play holds the room whole as its farthest view: a journal cannot say so, so chem_tool record refuses it
	bool over() const { return at_ >= steps_.size(); }
	// the mark of the frame last given ("" for none, or when the play is over)
	const std::string &mark() const { return mark_; }
	// a thing a step named that was not on the screen ("" when every one was)
	const std::string &missed() const { return missed_; }
	// the picture to take after the frame last given ("" for none), and a command that was refused ("" for none)
	const std::string &shot() const { return shot_; }
	void held() { shot_.clear(); } // (Stage 527) a frame in which the play waits: its step's picture asked once
	const std::string &refused() const { return refused_; }
	// (Stage 311) how the last person step's run ended: "" played to its end, "stopped" at its seconds, else why it
	// failed (a gesture missed or refused, a wait too long, the lab failed)
	const std::string &person_ended() const { return person_ended_; }

private:
	enum Button : int { Keep = 0, Click = 1, Right = 2, Down = 3, Up = 4 };
	struct Step {
		std::string to; // a named thing, or "" with `placed` for a point
		bool placed = false;
		float x = 0.0f, y = 0.0f;
		int frames = 1;
		int button = Keep;
		std::string mark;
		std::string command, shot, typed;
		float zoom = 0.0f;
		float pan_x = 0.0f, pan_y = 0.0f; // (Stage 330) the view moved by these screen pixels each frame
		bool rest = false;
		bool middle = false; // (Stage 537)
		int key = -1; // (Stage 262) a Ui::Key, -1 for none; with `space` a space typed
		bool space = false;
		std::string until, arrows_to;
		double person = 0.0; // (Stage 311) seconds of the screen, 0 for none
		bool to_wait = false; // (Stage 537) and on to the person's next wait on the lab
	};
	struct PersonRun; // (Stage 311) play.cpp
	bool person_frame(Ui &ui, const Step &step, double seconds);
	std::shared_ptr<PersonRun> person_;
	std::string person_ended_;
	bool reached(Ui &ui, const Step &step) const;
	int presses_ = 0; // (Stage 262) of the step's "until" or "arrows_to"
	int waited_ = 0; // (Stage 187) frames given for the view's rest before the step's first
	std::vector<Step> steps_;
	bool whole_room_ = false; // (Stage 1769) the play's "whole_room": its views as before the level's bounds (Stage 1669)
	bool begun_ = false;
	size_t at_ = 0;
	int frame_ = 0; // of the step
	float x_ = 960.0f, y_ = 20.0f; // the pointer
	float from_x_ = 960.0f, from_y_ = 20.0f, to_x_ = 960.0f, to_y_ = 20.0f; // the step's glide
	std::vector<float> via_; // (Stage 679) the points it goes by, x and y: a shut panel's booknote and into the panel, or off the panels
	bool rested_ = false; // (Stage 1326) the glide past its first point, rested on there (a booknote: its panel opens)
	bool down_ = false;
	bool pointing_ = false; // (Stage 278) a step has used the pointer: until one does, the play sends it nothing (the keys' own)
	std::string mark_, missed_, shot_, refused_;
};

} // namespace lab
