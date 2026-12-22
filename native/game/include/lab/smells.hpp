#pragma once

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace chem {
class SpeciesTable;
}

// The table of smells (docs/roadmap/SMELL.md step 4; Stage 684, docs/TDD_684_SMELL_TABLE.md): what each compound smells of,
// how it looks as bands, and the least of it in air a nose finds. Read in play from data/smell/table.json, a file beside
// the game under a licence of its own (CC BY-NC 4.0; data/smell/LICENSE.md): **not compiled in**, and the game is whole
// without it. With no table nothing smells, as in a neutral room. Nothing here is state: no digest and no save knows of it.
namespace lab {

inline constexpr size_t SMELL_NUMBERS = 16; // a look's (tools/smell/smell/procedural.py): two colours, eight knobs, two softnesses

struct Smell {
	std::string id; // the compound's name: "hydrogen sulfide"
	std::string smiles;
	std::vector<std::string> species; // the game's species it is, by id: "hydrogen_sulfide_gas"
	std::vector<std::string> words; // how it smells, most said first; none where no source says
	std::vector<std::string> like; // the rows its words, or its look, are borrowed from
	std::vector<std::string> of; // the sources its words are from ("pubchem", "gs_lf", "dravnieks", "keller"); none said for a row settled by hand
	bool settled = false; // by a person; else by the procedure alone
	std::array<double, SMELL_NUMBERS> look{}; // each 0 to 1
	double threshold = 0.0; // a fraction of the air by volume (not ppm): the least a nose finds
	std::string threshold_source; // "abraham_2012", "hsdb", "nagata_2003", "structure"...
	double pleasantness = 0.0; // -1 foul to 1 pleasant
	bool irritant = false;
	bool guessed() const { return threshold_source == "structure"; } // its threshold is an estimate from its structure
	// its words as a sentence's part: "sharp, sour"; "like butane" where it is only known by a relative; "no words for it"
	std::string said() const;
};

class Smells {
public:
	// A table's text read, or null and why. Strict: a row without a look or a threshold, a number out of its range or a name
	// that is no row's refuses the whole file, so a table is right or absent.
	static std::shared_ptr<const Smells> read(std::string_view text, std::string &why);

	const std::vector<Smell> &rows() const { return rows_; }
	const Smell *of_species(std::string_view species) const; // null: odourless, or no row (`odourless` tells which)
	const Smell *named(std::string_view id) const;
	bool odourless(std::string_view species) const; // said to have no smell, by a source
	// the gases and vapours of a species table with neither a row nor a place among the odourless: they show no smell, and
	// whoever adds such a species is told (ctest smell_rows holds the game's own to none)
	std::vector<std::string> without(const chem::SpeciesTable &species) const;
	size_t odourless_count() const { return odourless_ids_; }
	const std::string &licence() const { return licence_; }

private:
	std::vector<Smell> rows_;
	std::vector<std::pair<std::string, size_t>> by_species_, by_id_; // sorted by name
	std::vector<std::string> odourless_; // species, sorted
	size_t odourless_ids_ = 0;
	std::string licence_;
};

} // namespace lab
