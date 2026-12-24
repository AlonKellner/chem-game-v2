#pragma once

#include "lab/a11y.hpp"
#include "lab/ui.hpp"

#include <string>
#include <string_view>
#include <vector>

// What the element tree does not tell (Stage 1054, GAME_SPEC §13.18, docs/TDD_1054_WHAT_THE_TREE_DOES_NOT_TELL.md): what a
// player who sees the screen has and one who hears it has not. Pure: the screen as painted and its tree in, the gaps out.
namespace lab::a11y {

// a piece of text on the screen, nothing painted over it
struct Painted {
	float x = 0.0f, y = 0.0f, h = 0.0f; // its baseline's start, its height
	std::string text;
};
std::vector<Painted> painted_words(const DrawList &d);

// whether an element has something to call it: a label that is not its internal name's parts
bool named(const Element &e);

struct Gap {
	enum Kind { NoName = 0, NoValue, Unsaid } kind = NoName; // no label; a slider with no value; words painted, in no element
	std::string what; // the element's internal name, or the words
	float x = 0.0f, y = 0.0f;
};
std::string_view gap_name(Gap::Kind k); // "no name", "no value", "not told"

// `also`: what is told besides the tree (a notice said as it comes)
std::vector<Gap> gaps(const std::vector<Element> &tree, const DrawList &d, std::string_view also = {});

// a gap's words with each number as one #, so that the same gap at another reading is the same
std::string family_of(std::string_view what);

} // namespace lab::a11y
