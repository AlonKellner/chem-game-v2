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
	// one line, and what the player reads after it
	std::string act(std::string_view line);
	// the commands, as `help` says them
	static std::string help();
	// what is on the screen, a line an element, by the screen's regions
	std::string look();
	// what is written on the screen, in reading order by region (what a panel, a readout or a notice says)
	std::string read();
	bool over() const { return over_; } // `quit`, or the limit reached
	int actions() const { return actions_; }
	int64_t frames() const { return frames_; }
	const std::vector<TextReport> &reports() const { return reports_; }
	Ui &ui() { return *ui_; }
	// the journal so far, ended as a host ends it (call it once, at the end)
	std::string journal();

private:
	std::unique_ptr<Ui> ui_;
	TextLimits limits_;
	std::vector<TextReport> reports_;
	std::vector<a11y::Element> seen_; // the tree as the player last had it
	std::string message_; // the notice last said
	std::string said_; // what the screen has said aloud since the last line
	float x_ = 960.0f, y_ = 1000.0f; // the pointer
	int actions_ = 0;
	int64_t frames_ = 0;
	bool over_ = false;

	void frame(double seconds);
	void frames(int n);
	void move(float x, float y, bool down);
	bool point(std::string_view name, float &x, float &y, std::string &why);
	bool reach(std::string_view name, bool down); // (Stage 679) by a booknote, where a hand cannot go straight to it
	bool click(std::string_view name, bool right, std::string &why);
	bool drag(std::string_view from, std::string_view to, std::string &why);
	std::string wait(double seconds);
	std::string changed();
	std::string heading() const;
};

} // namespace lab
