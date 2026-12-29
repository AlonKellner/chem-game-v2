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

namespace lab {
struct SubstanceView;
namespace mixtures {
struct Mixture;
}
} // namespace lab

namespace lab::compendium {

// ---- labels (data/labels.json): each a rule over the table's facts, never written against a substance
struct LabelRule {
	std::string id; // its words too: "acid", "alkaline earth metal"
	std::string rule; // the rule in words, as the file states it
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
	std::set<std::string> met_mixtures; // (Stage 1704, COMPENDIUM_VIEWS.md stage D) ids of data/mixtures.json's rows: a vessel the player handled held one (no card names a mixture yet: that route comes with the names)
	std::map<std::string, bool> looked; // element symbols looked at (q1211), each with its "new" flag until its slot is seen
	// a species kept, where it is one a row may show (the table has it, not a vessel's own wall); true where it is new
	bool meet(const chem::SpeciesTable &table, std::string_view species);
	// (Stage 1704) a mixture kept, where it is a row of data/mixtures.json (there is no other route in, CV2); true where it is new
	bool meet_mixture(std::string_view id);
	bool look(std::string_view symbol); // true where new
	// (Stage 1411, §13.33) a looked-at element's "new" flag cleared: its slot in the periodic table was seen (rested on);
	// true where it was new
	bool seen(std::string_view symbol);
	bool operator==(const Memory &) const = default;
};
// (Stage 1704) the rows of data/mixtures.json that CONTENTS (a vessel's, as the readout tells them: no wall, no trace) are, by each kind's
// recognizer; a vessel of arbitrary blend is none
std::vector<const mixtures::Mixture *> mixtures_in(const std::vector<SubstanceView> &contents, const chem::SpeciesTable &table);
// (Stage 1704) the rows MET, in the file's order: the mixtures' list; an id the file lacks (a save of another build) is not a row
std::vector<const mixtures::Mixture *> mixtures_met(const Memory &memory);
// (Stage 1730) the mixtures met that SPECIES' substance is a component of (any of its states: ice is water), in the file's order
std::vector<const mixtures::Mixture *> mixtures_with(const chem::SpeciesTable &table, const Memory &memory, std::string_view species);
// CV3 (§18, Stage 1704): LISTED the ids a mixtures' list shows: each is a row of data/mixtures.json, is in MEMORY's met mixtures and is listed once (a mixture is
// listed only after it is met); "" where it holds, else what fails (starting "CV3"). The page's clauses (its composition, its components' pages) come with the page
std::string check_CV3(const Memory &memory, std::span<const std::string> listed);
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
	char phase = 's'; // s, l, g; a dissolved: the phase of its species (the mark, the words)
	char state = 's'; // (Stage 1581) of a compounds' row: its substance's state at 25 C (the facet): s, l, g, a only in solution, n none told
	char letter = '#'; // the group it is listed under: its first name's first letter, upper case
	std::vector<std::string> labels;
};
// the rows of MET (each keepable species once) matching QUERY (every word of it one of a row's keywords, lab::search's
// rule: its names' words, its formula, its labels), FILTER (an index of FILTERS) and LABEL ("" any), in the order of their
// first names (then solid, liquid, gas, dissolved; then id)
std::vector<Row> rows(const chem::SpeciesTable &table, const std::set<std::string> &met, std::string_view query = {}, int filter = 0, std::string_view label = {});
// a row as words, for the element tree and the speech: "copper(II) sulfate pentahydrate; CuSO4.5H2O; solid; salt, hydrate"
std::string said(const Row &row);

// ---- the substance and its kind (Stage 1563, docs/roadmap/COMPENDIUM_VIEWS.md stage A, CV1, CV5): what the compendium's
// views are made of, worked out from the species table alone (atoms, charge, thermo) and data/names.json; no list of
// substances, no case of one
// (CV1) what a species is, from its atoms and charge alone: an element's simple substance (neutral, one element: iron,
// O2, mercury, dissolved oxygen), a compound (neutral, two or more elements: water, NaCl, CuSO4.5H2O), an ion (charged);
// None: neutral with no atoms (no species of the table is one)
enum class Kind { Element, Compound, Ion, None };
const char *kind_word(Kind kind); // "element", "compound", "ion", "none"
Kind kind_of(const chem::SpeciesTable &table, std::string_view species); // None for a species the table has not
// LB1 over the compounds' list (Stage 1581, review): ROWS as `compound_rows` made them, each shows the labels of any of its substance's species
// (`substance_labels`) and none is missing; "" where it holds, else what fails (starting "LB1")
std::string check_LB1_rows(const chem::SpeciesTable &table, std::span<const Row> rows);
// (Stage 1563) a species' standard Gibbs energy at KELVIN, J/mol: hf - T s0 from the table's own values. Two species of one formula unit compare by it; across formulas it is not a formation energy (elements'
// own S0 are not taken off). false where the species has no thermo
bool standard_gibbs(const chem::SpeciesTable &table, std::string_view species, double kelvin, double &joules_per_mol);
inline constexpr double ROOM_KELVIN = 298.15; // "25 C" of the state facet

// one page: the species of one scientific name (data/names.json) and one formula, every state of it together (water, ice,
// steam; copper(II) sulfate's solid and dissolved), as the compounds' view lists it
struct Substance {
	std::string key; // the page's: the scientific name's slug (and the formula's, where two substances share a name)
	std::string scientific; // its scientific name ("" none: the species id's words)
	std::string formula; // as data/species.json writes it
	Kind kind = Kind::None;
	std::string element; // an element's simple substance: its element's symbol ("O" for O2 and ozone); else ""
	std::vector<std::string> species; // its keepable species, by phase (solid, liquid, gas, dissolved) then id
	// its state at 25 C: of its species that are not dissolved the one of lowest standard Gibbs energy per formula unit
	// (the declared phase's where none has thermo), s, l or g; `a` where all it has is dissolved (then `state_species` its first);
	// (Stage 1581, review) `n` where the table cannot tell the stable phase at 25 C and 1 bar: an element whose lowest row is
	// not its standard state (hf 0: bromine's vapour); then `state_species` is the lowest dry row, and none is told
	char state = 's';
	std::string state_species;
};
// every keepable species in exactly one substance, in the order of their keys; a function of the table alone
const std::vector<Substance> &substances(const chem::SpeciesTable &table);
// (Stage 1581, review) the labels of any of a substance's species, in the rules' order (COMPENDIUM_VIEWS.md §2: ammonia gas is a base
// for its solution's sake); a page and a compounds' row hold these
std::vector<std::string> substance_labels(const chem::SpeciesTable &table, const Substance &s);
// (Stage 1581, mend) whether the table holds S only dissolved: its state is `a`, it is no ion (an ion is met only dissolved, which is no
// fact about this lab's table), and no dry (solid, liquid or gas) species of the table has its formula or its formula and water of
// crystallisation ("PbCl2" beside dissolved dichloridolead(II); "FeSO4.7H2O" beside iron(II) sulfate's solution), under whatever name
bool kept_only_dissolved(const chem::SpeciesTable &table, const Substance &s);
// the substance SPECIES is a state of; null where it has none (not keepable)
const Substance *substance_of(const chem::SpeciesTable &table, std::string_view species);
// an element's simple substances (O2 and O3 of oxygen; mercury and its vapour one): the substances of kind Element whose
// element is SYMBOL, in the order of their keys
std::vector<const Substance *> simple_substances(const chem::SpeciesTable &table, std::string_view symbol);

// ---- (Stage 1581, docs/roadmap/COMPENDIUM_VIEWS.md stage B, GAME_SPEC §13.27) the compounds' list: one row per substance
// the player has met (water, ice and steam one), an element's simple substances never (iron is on the table only), ions only
// where asked; the facet is the substance's state at 25 C
inline constexpr const char *STATE_FILTERS[] = { "all", "solids", "liquids", "gases", "in solution" };
inline constexpr int STATE_FILTER_COUNT = 5;
// the rows of MET (a substance once, by the species of it that matches: its state's if met, else its first met) matching
// QUERY (as `rows`), STATE (an index of STATE_FILTERS, by the substance's state at 25 C: the row's `state`) and LABEL ("" any);
// kind Compound, and Ion where IONS; in the order of their first names (then state, then id)
std::vector<Row> compound_rows(const chem::SpeciesTable &table, const std::set<std::string> &met, std::string_view query = {}, int state = 0, std::string_view label = {}, bool ions = false);
// CV1 (§18), the compounds' list's clause (Stage 1581): ROWS (as `compound_rows` made them, IONS as asked) are each of a substance
// of kind Compound (Ion only where IONS), no element's simple substance among them, each substance once, each row's `state` its
// substance's state at 25 C and its species one of the substance's; "" where it holds, else what fails (starting "CV1")
std::string check_CV1_rows(const chem::SpeciesTable &table, std::span<const Row> rows, bool ions);
// an element's simple substances MET, each once (the species of its page that is met): the "as a substance" section of its page
std::vector<std::string> simple_met(const chem::SpeciesTable &table, const std::set<std::string> &met, std::string_view symbol);

// CV1 (§18): KINDS each species of the table with the kind a row or a page gives it, SUBSTANCES the pages: every species
// of the table is there once, with the kind its atoms and charge give it; each substance's species are of its kind, an
// element's simple substance neutral and of its element alone, a compound none of an element's; "" where it holds, else what
// fails (starting "CV1")
std::vector<std::pair<std::string, Kind>> kinds_of(const chem::SpeciesTable &table);
std::string check_CV1(const chem::SpeciesTable &table, std::span<const std::pair<std::string, Kind>> kinds, std::span<const Substance> pages);
// CV5 (§18): PAGES hold each keepable species once; no two share a scientific name and a formula; a page's species share
// both; its state at 25 C is one of its own species', the dissolved one only where all it has is dissolved, and no
// non-dissolved species of it has a lower standard Gibbs energy; "" where it holds, else what fails (starting "CV5")
std::string check_CV5(const chem::SpeciesTable &table, std::span<const Substance> pages);

} // namespace lab::compendium
