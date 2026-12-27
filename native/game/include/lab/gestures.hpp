#pragma once

#include "lab/hand_player.hpp"

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

// Every gesture of the screen, listed and played (Stage 1438, GAME_SPEC §13.21, docs/TDD_1438_EVERY_GESTURE.md; the user,
// 2026-12-25: "make sure that every single hand gesture feature is tested by a playtester"). data/gestures.json holds a row
// a gesture; data/gestures/<id>.txt its script, lines of the player by hand (lab/hand_player.hpp) with what they must tell.
namespace lab::gestures {

struct Row {
	std::string id, does, at; // what it does in a player's words; the experiment or puzzle it is tried in
	int since = 0; // the stage that made it, or changed it last
	std::vector<std::string> marks; // what its script's hand must have done (HandPlayer::marks)
};

struct List {
	std::vector<Row> rows;
	std::map<std::string, std::string> no_gesture; // a command of the lab's or a family of the screen's no hand reaches: why
	std::map<std::string, std::string> no_script; // a gesture with no row yet, by the id its row will have: what it is, and why
	std::map<std::string, std::string> not_played; // one a hand reaches and the player by hand cannot, or no script yet: why
};

// the list from its file's text; none, with why, where it is not one
std::optional<List> read(std::string_view text, std::string &why);

// Whether the list is whole: every one of `commands` ("do pour") and `families` ("valve") is in a row's marks, by any way,
// or excused once with a reason, and nothing excused is also in a row or known to neither. What is wrong, a line each.
std::vector<std::string> unlisted(const List &list, const std::vector<std::string> &commands, const std::set<std::string> &families);

// a row's experiment or puzzle set out as a host sets it out, its files read by `file` from data/, its tutorial not strict
// (any gesture is taken, not its next alone); none, with why
std::unique_ptr<Ui> open(const std::string &id, const std::function<std::optional<std::string>(const std::string &path)> &file, std::string &why);

struct Played {
	bool ok = false;
	std::string why; // the line it stopped at, and what was told
	std::string told; // all of it, the lines too
	std::set<std::string> marks;
	std::set<std::string> families; // of every element on the screen after each line
};

// A script played on a screen set out: the lines of HandPlayer::act, where a place may be written as what stands there,
// <item:flask> or <item:flask+10,-4> (its element's middle, and pixels from it: found as the line is played, so a layout
// moved breaks no script); and
//   given {"do": ...}   the lab made ready by a command, before the hand begins: no gesture, and no mark
//   says WORDS          the last line's answer has them; `not WORDS`: it has not
//   seek WORDS          Tab pressed until what is told has them
//   # ...               a comment
Played play(HandPlayer &player, std::string_view script, const std::vector<std::string> &marks);

} // namespace lab::gestures
