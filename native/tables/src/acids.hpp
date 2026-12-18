#pragma once

#include "detail.hpp"

#include "chemdata/tables.hpp"

#include <string>

// An acid by its constant (GAME_SPEC §8 "An acid by its constant"; Stage 563, docs/TDD_563_FAMILIES.md): what an acid leaves
// as it gives a proton to the water names it, with the constant and the heat of that: {"id": "nickel_hydroxo_ion",
// "formula": "NiOH+1", "from_acid": {"acid": "nickel_ion", "log_k": -9.897, "kj": 51.81}}. Its thermochemistry, its
// masters and its volume follow from the acid's, the proton's and the waters', and the proton's giving is made with it.
namespace chemdata::detail {

// "from_acid" of a dissolved species' row
void read_from_acid(const json &s, SpeciesRow &row, const std::string &file);
// the thermochemistry, masters and volume of each that has one; before the salts' and the bases' reading
void add_bases(const Files &files, TableSet &set);
// the reactions of those that no reaction lists
void add_acidities(const Files &files, TableSet &set);

} // namespace chemdata::detail
