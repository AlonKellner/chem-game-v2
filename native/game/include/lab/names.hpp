#pragma once

#include <functional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

// A substance's names for a reader (Stage 1163, docs/TDD_1163_SUBSTANCE_NAMES.md): its everyday one, where one is in use,
// and its scientific one (data/names.json). Its formula is its species' own (chem::written). A row is a substance, its
// species in each phase.
namespace chem {
class SpeciesTable;
}

namespace lab {

struct SubstanceName {
	std::string everyday; // "table salt"; empty: none in use
	std::string scientific; // "sodium chloride"
	std::vector<std::string> species; // the ids it names
	std::string plain{}; // (Stage 1814) what it is in plain words, its page's first lines; empty: none written
	// as a row says it first: the everyday name, else the scientific
	const std::string &first() const { return everyday.empty() ? scientific : everyday; }
};
const std::vector<SubstanceName> &substance_names();
// SPECIES' names, a frozen or melted form's ("solid_ethanol", "molten_lead") its substance's; null where data/names.json has none (a table loaded in play may hold others)
const SubstanceName *name_of(std::string_view species);
// both, as a card or a lesson's first telling says them: "table salt (sodium chloride)", "zinc chloride"
std::string name_words(const SubstanceName &name);
// A lesson's TEXT with each "{name:<species>}" written out: all three names where TOLD has not that substance yet
// ("table salt (sodium chloride, NaCl)"), its first name after; TOLD grows by what it tells. Any other "{" stands as it is.
// false, WHY: a name asked of a species TABLE or data/names.json has not, or one with no end.
// (Stage 1254, GAME_SPEC §13.26) "{name:<species>|<words>}" is written as its words alone, word for word, and tells
// nothing to TOLD. MARKED, where given: the text with each name kept as "{name:<species>|<its words>}" for a card's runs
// (lab/text_spans.hpp's markup), its words what TEXT says of it less the formula, which the runs set after it.
// "{element:<symbol>}" (or "{element:<symbol>|<words>}") is the element's name (data/elements.json), kept the same way
bool names_written(std::string &text, const chem::SpeciesTable &table, std::set<const SubstanceName *> &told, std::string &why, std::string *marked = nullptr);

struct ItemView;
struct SubstanceView;

// A content's rows in a readout, none over READOUT_CHARS: its names, its formula and phase, its grams, and its grains where
// it has them ("table salt (sodium chloride), NaCl(s)  3.0000 g"); a long one's names first, the rest under them.
inline constexpr size_t READOUT_CHARS = 52;
std::vector<std::string> content_rows(const SubstanceView &s);

// The label a vessel nobody labelled is given: what it holds where that is one substance, dry, pure or dissolved in water
// ("table salt (sodium chloride, NaCl)", "... in water"); "" for a mixture, for one empty of all but gas, and for one with
// a written label. Only where a vessel's contents are told anyway: by instruments they are for the student to find out.
std::string made_label(const ItemView &item);

// (Stage 1917, GAME_SPEC §13.1 Supplies) What the tiles of Supplies say, one for each of SUPPLIES: its label's first words
// ("sodium chloride, 0.1 M": "sodium chloride"), by their everyday name where data/names.json has one ("table salt"); with no
// label, what it holds where TOLD says that may be told; else its id in words ("measuring cylinder 10 mL"). Where two would
// say the same, each adds the strength its label tells ("caustic soda, 2 M").
std::vector<std::string> tile_names(const std::vector<ItemView> &supplies, const std::function<bool(const ItemView &)> &told);

} // namespace lab
