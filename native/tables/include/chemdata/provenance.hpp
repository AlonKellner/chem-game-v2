#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

// Where each value of the data comes from (GAME_SPEC §4.1 "Where a value comes from"; Stage 510,
// docs/TDD_510_PROVENANCE.md): data/sources.json read in play. A value is named by its path (its file, then its keys; an
// array of objects keyed by each one's id, symbol, name or half, any other by '#'; a CSV table whole), and has one entry:
// its class, what is said of it, the terms its source is used under, the pack that holds it. The rules of a path and of
// a pattern are tools/check_sources.py's, and ctest `data_sources_twin` holds the two readers to the same entry for
// every value.
namespace chemdata {

// What kind of claim a value is. Best first, as the resolution chain takes them (docs/roadmap/GENERAL_LAWS.md §3.1);
// a design is the game's choice and no claim about the world.
enum class ValueClass { Measured, Calibrated, Estimated, Design };
constexpr ValueClass VALUE_CLASSES[] = { ValueClass::Measured, ValueClass::Calibrated, ValueClass::Estimated, ValueClass::Design };
const char *name_of(ValueClass c); // "measured"

// the terms a source is used under, as the file declares them
struct Licence {
	std::string id, status, terms; // status: open, unsaid (read, and nothing said of these), unread, restricted
};

struct SourceEntry {
	std::vector<std::string> data; // its patterns, as written
	ValueClass kind = ValueClass::Design;
	std::string said; // where it comes from, or why
	std::string method, error; // an estimate's: one of the file's methods, and what error is expected of it
	std::string licence, kept; // one of the file's licences ("" for a design: the game's own); why a restricted one is kept
	std::vector<std::string> doc, tests;
	std::string pack; // who supplies it
	// (Stage 1295) the works it cites, by their ids in data/references.json; `cites` whether it says ("refs": [] names
	// none; an entry not yet migrated, on data/references_todo.json, has no "refs" and cites false)
	std::vector<std::string> refs;
	bool cites = false;
	// each pattern's segments, a '{a,b}' spread into its names
	std::vector<std::vector<std::vector<std::string>>> patterns;
};

class Sources {
public:
	const std::vector<SourceEntry> &entries() const { return entries_; }
	// the entry of a value, by its path; null where none says
	const SourceEntry *of(std::string_view path) const;
	// the entries that name something at or under a path ("optics/media.json/media/water"), in the file's order
	std::vector<const SourceEntry *> under(std::string_view path) const;
	// by its id; null where the file declares none such
	const Licence *licence(std::string_view id) const;
	// (Stage 674) what the game itself is given under, code and data, in a sentence or two; "" where the file does not say
	const std::string &given() const { return given_; }
	// a method's words, or ""
	std::string_view method(std::string_view id) const;

private:
	friend std::shared_ptr<const Sources> read_sources(std::string_view text, std::string_view pack, std::string &why);
	std::vector<SourceEntry> entries_;
	std::vector<Licence> licences_;
	std::string given_;
	std::map<std::string, std::string, std::less<>> methods_;
	std::map<std::string, std::vector<std::pair<size_t, size_t>>, std::less<>> by_first_; // a path's first segment: (entry, pattern)
};

// the pack the game's own data is of, until it is cut into packs (T-PACK-10)
inline constexpr std::string_view OFFICIAL = "official";

// data/sources.json's text as a pack's; null with the reason where it is not chem-sources/1
std::shared_ptr<const Sources> read_sources(std::string_view text, std::string_view pack, std::string &why);

// every value of a file of the data by its path, sorted, each once (a JSON file's numbers and decimal strings; a CSV
// table as one); false with the reason where the text is not JSON
bool values_of(std::string_view name, std::string_view text, std::vector<std::string> &out, std::string &why);

} // namespace chemdata
