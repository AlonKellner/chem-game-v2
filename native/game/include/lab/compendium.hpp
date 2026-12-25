#pragma once
// The compendium's list (Stage 1277, GAME_SPEC §13.27 The compendium; docs/roadmap/COMPENDIUM.md row c): the substances
// the player has met and the elements looked at, kept with progress; each substance's category labels, worked out by
// stated rules from the species table's own facts (data/labels.json, LB1); the list's rows, found by a search over names,
// formulas and labels, filtered by phase or label, in order of their first names. The screen's side (the reference tab's
// page, its scrolling, the press that pins a card) is Ui's (ui_compendium.cpp).
#include <map>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace chem {
class SpeciesTable;
}

namespace lab::compendium {

// ---- labels (data/labels.json): each a rule over the table's facts, never written against a substance
struct LabelRule {
	std::string id; // its words too: "acid", "alkaline earth metal"
	std::string rule; // the rule in words, as the file states it
	std::vector<std::string> refs; // (Stage 1510) the works it is from, by id (data/references.json; the credits read them)
};
const std::vector<LabelRule> &label_rules(); // in the file's order
// the labels SPECIES has by the rules, in their order ("" none); a species the table has not: none
std::vector<std::string> labels_of(const chem::SpeciesTable &table, std::string_view species);
// LB1 (§18): each label shown of a species is the rules' own, and none of the rules' is missing: SHOWN each species with
// the labels a row shows of it; "" where it holds, else what fails (starting "LB1")
std::string check_LB1(const chem::SpeciesTable &table, std::span<const std::pair<std::string, std::vector<std::string>>> shown);

// ---- what the player has met (kept with progress, chem-progress/1's "met", "looked", "looked_new")
struct Memory {
	std::set<std::string> met; // species ids: on the bench in a vessel the player handled, or named on a card they read
	std::map<std::string, bool> looked; // element symbols looked at (q1211), each with its "new" flag until the table is seen
	// a species kept, where it is one a row may show (the table has it, not a vessel's own wall); true where it is new
	bool meet(const chem::SpeciesTable &table, std::string_view species);
	bool look(std::string_view symbol); // true where new
	void seen(); // the looked-at elements' "new" flags cleared: the table where they open was seen
	bool operator==(const Memory &) const = default;
};
// whether a species may be a row: the table has it, and it is no vessel's own wall
bool keepable(const chem::SpeciesTable &table, std::string_view species);

// ---- the list
// the filter chips: all, then a phase, then the elements
inline constexpr const char *FILTERS[] = { "all", "solids", "liquids", "gases", "dissolved", "elements" };
inline constexpr int FILTER_COUNT = 6;
struct Row {
	std::string species;
	std::string first; // its everyday name where one is in use, else its scientific one (data/names.json), else its id's words
	std::string scientific; // its scientific name under an everyday one; "" where `first` is it
	std::string formula; // as data/species.json writes it ("CuSO4.5H2O", "SO4-2")
	char phase = 's'; // s, l, g; a dissolved
	char letter = '#'; // the group it is listed under: its first name's first letter, upper case
	std::vector<std::string> labels;
};
// the rows of MET (each keepable species once) matching QUERY (every word of it one of a row's keywords, lab::search's
// rule: its names' words, its formula, its labels), FILTER (an index of FILTERS) and LABEL ("" any), in the order of their
// first names (then solid, liquid, gas, dissolved; then id)
std::vector<Row> rows(const chem::SpeciesTable &table, const std::set<std::string> &met, std::string_view query = {}, int filter = 0, std::string_view label = {});
// a row as words, for the element tree and the speech: "copper(II) sulfate pentahydrate; CuSO4.5H2O; solid; salt, hydrate"
std::string said(const Row &row);

} // namespace lab::compendium
