#pragma once
// (Stage 738, GAME_SPEC §13.3 "What the pair can do"; R-UI-7, R-UI-8) what a thing in hand can do with what it is held
// over: one rule for every player. The screen's chips beside the placed element, its drop, the keys, the element tree,
// the text player and the agents all read it; what each name does is the screen's (`Ui`), as the lab's commands.

#include "lab/lab.hpp"

#include <string>
#include <vector>

namespace lab {

struct PairAction {
	// its name: the element tree's, after "panel:" ("pour", "gentle", "tip:<species>", "mark", "stand", "attach",
	// "tube", "invert", "bridge"; a spirit burner's "heat" and "stand", Stage 783), or a drop's ("heat", "onto", "sample", "fill", "deliver", "drop", "load", "flame_test")
	std::string name;
	std::string label; // its words on the chip
	// never refused (the user's rule, warn and let the player): why it may not do what is hoped; "" none
	std::string warn;
	// held, it goes on at a rate and is counted as it goes (a pour, a tip); a click does all of it at once
	bool held = false;
	// a chip of its own beside the placed element (the pour panel's); false: what a drop there does, and nothing else
	bool chip = false;
};

// Everything `carried` can do with `placed`, the first what a plain drop on it does; none: it is put down beside it.
// `instruments`: the bench's hand is by instruments (Stage 50: a solid tipped as "solid", by mass). (Stage 1511) A vessel of
// more than one solid (walls aside) offers "tip:solid" alone, on any bench: a hand cannot pick one solid out of a mix.
std::vector<PairAction> actions(const ItemView &carried, const ItemView &placed, bool instruments = false);

} // namespace lab
