#pragma once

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
	// as a row says it first: the everyday name, else the scientific
	const std::string &first() const { return everyday.empty() ? scientific : everyday; }
};
const std::vector<SubstanceName> &substance_names();
// SPECIES' names; null where data/names.json has none (a table loaded in play may hold others)
const SubstanceName *name_of(std::string_view species);
// both, as a card or a lesson's first telling says them: "table salt (sodium chloride)", "zinc chloride"
std::string name_words(const SubstanceName &name);
// A lesson's TEXT with each "{name:<species>}" written out: all three names where TOLD has not that substance yet
// ("table salt (sodium chloride, NaCl)"), its first name after; TOLD grows by what it tells. Any other "{" stands as it is.
// false, WHY: a name asked of a species TABLE or data/names.json has not, or one with no end.
bool names_written(std::string &text, const chem::SpeciesTable &table, std::set<const SubstanceName *> &told, std::string &why);

} // namespace lab
