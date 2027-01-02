#pragma once
// The periodic table (Stage 1411, GAME_SPEC §13.33; docs/roadmap/COMPENDIUM.md row d2, its answers q1211): another view of
// the element pages, every slot hidden until its element is looked at (lab/compendium.hpp's Memory, kept with progress).
// The standard eighteen columns, the lanthanides and actinides in two rows under them: all 118 slots by atomic number.
// An open slot shows its element's symbol, number and name (data/elements.json), and only where its number has its
// source (IUPAC's table, its name beside it) (lab::page::sourced, §13.28): an element the file has not, or one unsourced, stays hidden. A hidden
// slot shows nothing of its element (PT1). The screen's side (the view, its switch, the fades, the keys) is Ui's
// (ui_ptable.cpp).
#include "lab/compendium.hpp"

#include <cstdint>
#include <map>
#include <set>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace chem {
class SpeciesTable;
}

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
// ---- (Stage 1944, §13.33 "The families' colours", "Its structure") what the table's shape tells
enum class Family { None, Alkali, AlkalineEarth, Transition, Boron, Pnictogen, Chalcogen, Halogen, Noble, Inner }; // (None: hydrogen; Boron: groups 13 and 14, with no approved name; Inner: the two rows below)
inline constexpr int FAMILIES = 10;
Family family_of(Place p); // by its place alone, so a hidden slot's tells nothing its "?" does not
// the tints, in one place: RGBA, by Family (None: the card's white). Their rule is §13.33's own, held by test_periodic_structure_1944.cpp
inline constexpr uint32_t TINTS[FAMILIES] = { 0xffffffffu, 0xfecac1ffu, 0xfff4aeffu, 0xc4e7f7ffu, 0xb8c3dcffu, 0xe3ffdbffu, 0xfee584ffu, 0xc9fafaffu, 0xd3cdf6ffu, 0xffbb9cffu };
constexpr uint32_t tint_of(Family f) { return TINTS[static_cast<int>(f)]; }
// a group's name (IUPAC's Red Book 2005, IR-3.5): approved ("halogens"), else after its first element where that one is found
// ("carbon group"), else "group 13"
std::string group_name(int column, std::span<const Slot> slots);
// what a column's or a period's number tells while it is pointed at: a title, and lines made of what is found alone. `charges`:
// the charge of an element's ion in water by its symbol, each the game has ("Na" {1}, "Fe" {2, 3})
struct Told {
	std::string title;
	std::vector<std::string> lines;
};
using Charges = std::map<std::string, std::vector<int>, std::less<>>;
Told column_told(int column, std::span<const Slot> slots, const Charges &charges);
Told period_told(int period, std::span<const Slot> slots); // 1 to 7
// the trend: how full a found element's tile stands by its atomic weight, on a scale that never moves (never the heaviest found)
inline constexpr double WEIGHT_FULL = 300.0;
double weight_share(const ElementFacts &e);

// ---- (Stage 1964, §13.33 "A hidden tile's hints"; the user, 2027-01-02: "yes to the hidden element hints") what its place lets one
// expect, each with its reason, from elements found alone
enum class Kind { Unknown, Metal, Between, Nonmetal }; // (Between: a metalloid)
struct KindFacts { // an element's row of data/element_kinds.json (PubChem's periodic table)
	Kind kind = Kind::Unknown;
	std::vector<int> states; // its oxidation states
};
const KindFacts *kind_of(std::string_view symbol); // null for one the file has not
// the numbers of the elements some substance of TABLE is made of (no vessel's own wall): those an experiment can lead to
std::set<int> reachable(const chem::SpeciesTable &table);
// a hidden slot's hints, a line a thing and a thing with nothing to say left out: its column, weight, ion, metal or not, and last
// whether no experiment leads to it. Two found that agree: "likely"; one alone: "perhaps"; two that differ: "could be". No title for an open slot
Told hint(int z, std::span<const Slot> slots, const Charges &charges, const std::set<int> &reached);
// an open slot whose weight is out of order with the found one beside it: a line for each such ("Lighter than cobalt before it: ..."); else no title
Told order_told(int z, std::span<const Slot> slots);

// PT1 (§18): a hidden slot shows nothing of its element: SHOWN each slot's atomic number with words shown of it (drawn,
// or told by the tree); none of a hidden slot's words is its element's symbol, name or weight (any element the file has
// of that number). "" where it holds, else what fails (starting "PT1")
std::string check_PT1(std::span<const Slot> slots, std::span<const std::pair<int, std::string>> shown);

} // namespace lab::ptable
