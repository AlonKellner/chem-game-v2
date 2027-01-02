#pragma once

#include "lab/ui.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// The game played by text (Stage 686, GAME_SPEC §13.21, docs/TDD_686_PLAYED_BY_TEXT.md): one screen, a line in for what a
// hand does, text out for what the screen then shows. The names are the screen's own element tree's (lab/a11y.hpp), and
// each action is the pointer's and the keys' own, at a person's pace, so the journal it leaves replays as any play does
// (D9). It says and takes nothing a player could not see: no name out of the tree, no state of the lab, no gesture of the
// tutorial's file.
namespace lab {

struct TextLimits {
	int actions = 0; // the lines that act (not look, read, help or report) it takes at most; 0: no limit
	double wait_s = 600.0; // the longest single wait, seconds of the screen
};

// What a player told of the game while playing (`report KIND: ...`): where it stood
struct TextReport {
	std::string kind; // "stuck" (could not do it), "confused" (did not understand it), "bug" or "note"
	std::string text;
	std::string step; // the tutorial's card's heading, "" with none
	int64_t frame = 0; // the journal's frames by then: ScreenReplay::seek's
	int action = 0; // how many lines had acted
};

class TextPlayer {
public:
	// over a screen set out already (its experiment chosen); it records from here, and `host` names what plays
	explicit TextPlayer(std::unique_ptr<Ui> ui, TextLimits limits = {}, std::string_view host = "text");
	virtual ~TextPlayer() = default;
	// one line, and what the player reads after it
	virtual std::string act(std::string_view line);
	// the commands, as `help` says them
	static std::string help();
	// what is on the screen, a line an element, by the screen's regions
	virtual std::string look();
	// what is written on the screen, in reading order by region (what a panel, a readout or a notice says)
	std::string read();
	bool over() const { return over_; } // `quit`, or the limit reached
	int actions() const { return actions_; }
	int64_t frames() const { return frames_; }
	const std::vector<TextReport> &reports() const { return reports_; }
	Ui &ui() { return *ui_; }
	// the journal so far, ended as a host ends it (call it once, at the end)
	std::string journal();

protected: // (Stage 1039: what the player by hand is made of too, lab/hand_player.hpp)
	std::unique_ptr<Ui> ui_;
	std::vector<a11y::Element> seen_; // the tree as the player last had it
	float x_ = 960.0f, y_ = 1000.0f; // the pointer

	void frame(double seconds);
	void frames(int n);
	// an element's line, and what it is called where it is gone
	virtual std::string told(const a11y::Element &e) const;
	virtual std::string called(const a11y::Element &e) const;
	// (Stage 1879) what an element's own words leave out and the picture shows: what a vessel stands on the mouth of, that
	// it is empty, and which of the mouse's buttons does which word of a card
	std::string with_picture(const a11y::Element &e, std::string line) const;
	virtual std::string changed();
	void read_colour(); // (the colour of what the readout is of, named before the screen is told)
	std::string finish(const std::string &first); // an action done: counted, what it changed, and the play's end at its limit
	// the bench's squares as the view has them: the middle of square 0,0 and a square's side; false with none in sight
	bool squares(const a11y::Element &grid, float &x0, float &y0, float &pitch) const;

private:
	TextLimits limits_;
	std::vector<TextReport> reports_;
	std::string message_; // the notice last said
	std::string said_; // what the screen has said aloud since the last line
	int actions_ = 0;
	int64_t frames_ = 0;
	bool over_ = false;

	void move(float x, float y, bool down);
	bool point(std::string_view name, float &x, float &y, std::string &why);
	bool reach(std::string_view name, bool down); // (Stage 679) by a booknote, where a hand cannot go straight to it
	bool click(std::string_view name, bool right, std::string &why, double held_s = 0.0); // (Stage 1201: held so long)
	bool drag(std::string_view from, std::string_view to, std::string &why);
	std::string wait(double seconds);
	std::string heading() const;
};

} // namespace lab
