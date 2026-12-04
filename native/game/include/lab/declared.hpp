#pragma once

// (Stage 177, GAME_SPEC §13 Save and load, §18 D6; docs/TDD_177_DECLARED_STATE.md) The lab's state as it is declared:
// every field of every record of it (an item, a part, a cell, the bench...), what members of its struct it holds,
// and whether the digest reads it. What D6 holds the structs, the save and the digest to; `chem_tool state` prints it.
#include <string>
#include <vector>

namespace lab {

struct DeclaredField {
	std::string record; // "item", "part", "cell", "bench"...
	std::string key; // its key in a save ("" for members that are derived: not saved)
	std::vector<std::string> members; // its struct's members, by name ("spirit.fuel": a member's member)
	std::string digest; // "digested", "not digested" or "derived"
	std::string why; // a derived one's: what makes it again
	int stage = 0; // the stage that added it (0: the save's first form)
};

std::vector<DeclaredField> declared_state();

} // namespace lab
