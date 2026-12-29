#pragma once
// The periodic table (Stage 1411, GAME_SPEC §13.33; docs/roadmap/COMPENDIUM.md row d2, its answers q1211): another view of
// the element pages, every slot hidden until its element is looked at (lab/compendium.hpp's Memory, kept with progress).
// The standard eighteen columns, the lanthanides and actinides in two rows under them: all 118 slots by atomic number.
// An open slot shows its element's symbol, number and name (data/elements.json), and only where its number has its
// source (IUPAC's table, its name beside it) (lab::page::sourced, §13.28): an element the file has not, or one unsourced, stays hidden. A hidden
// slot shows nothing of its element (PT1). The screen's side (the view, its switch, the fades, the keys) is Ui's
// (ui_ptable.cpp).
#include "lab/compendium.hpp"

#include <span>
#include <string>
#include <utility>
#include <vector>

namespace chemdata {
class Sources;
}

namespace lab {
struct ElementFacts;
}

namespace lab::page {
struct Works;
}

namespace lab::ptable {

inline constexpr int SLOTS = 118;
inline constexpr int COLUMNS = 18;
inline constexpr int ROWS = 9; // the seven periods, then the lanthanides' row and the actinides'
inline constexpr double OPEN_FADE_S = 0.5; // (SM1) a slot newly open fades from its "?" to its element over this

// a slot's place: its column (1 to 18) and row (0 to 6 the periods; 7 the lanthanides, 8 the actinides); {0, 0} for a z
// past 1 to 118
struct Place {
	int column = 0, row = 0;
	bool operator==(const Place &) const = default;
};
Place place_of(int z);
// group 3's place in periods 6 and 7, where the two rows below belong: "57–71" (row 5), "89–103" (row 6); its first
// and last atomic number
struct Block {
	int row = 0, first = 0, last = 0;
	const char *name = "";
};
inline constexpr Block BLOCKS[] = { { 5, 57, 71, "lanthanides" }, { 6, 89, 103, "actinides" } };

// a slot as it stands: its element where it is open (looked at, and its number and name sourced); fresh where it is new
struct Slot {
	int z = 0;
	const ElementFacts *element = nullptr; // null where it is hidden
	bool open = false, fresh = false;
};
// whether an element's slot may open: data/elements.json has it, its atomic number with its source (the name is the
// same table's, IUPAC's)
bool openable(const ElementFacts &e, const chemdata::Sources *sources, const page::Works &works);
// the 118 slots, by atomic number, as MEMORY has them
std::vector<Slot> slots(const compendium::Memory &memory, const chemdata::Sources *sources, const page::Works &works);
// a slot in words, as the element tree tells it: its label ("copper"; a hidden one "hidden element") and its value
// ("Cu, atomic number 29, standard atomic weight 63.546; new; press for its page"; a hidden one "not found yet: ...")
std::string label_of(const Slot &s);
std::string said(const Slot &s);
// PT1 (§18): a hidden slot shows nothing of its element: SHOWN each slot's atomic number with words shown of it (drawn,
// or told by the tree); none of a hidden slot's words is its element's symbol, name or weight (any element the file has
// of that number). "" where it holds, else what fails (starting "PT1")
std::string check_PT1(std::span<const Slot> slots, std::span<const std::pair<int, std::string>> shown);

} // namespace lab::ptable
