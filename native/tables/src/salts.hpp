#pragma once

#include "detail.hpp"

#include "chemdata/estimate.hpp"
#include "chemdata/tables.hpp"

#include <optional>
#include <string>
#include <vector>

// A salt by its solubility (GAME_SPEC §8 "A salt by its solubility"; Stage 539, docs/TDD_539_SALTS_ON_DEMAND.md): a solid whose row
// gives a measured solubility product in place of a thermochemistry has its enthalpy and entropy worked out from its ions'
// as the table has them, so the table gives that constant back; and its coming out of a solution and going back into it
// is made with it, where no reaction listed is that.
namespace chemdata::detail {

// a formula's text before its waters, and how many they are: "CuSO4.5H2O"; nought waters where a '.' joins anything else
std::string dry_text(const std::string &formula, int &waters);
// each ion's dissolved species, or -1
std::vector<int> dissolved_ions(const TableSet &set);
std::optional<Constitution> constitution_of(const TableSet &set, const SpeciesRow &row, const std::vector<int> &dissolved);

// "dissolves" of a solid's row
void read_dissolves(const json &s, SpeciesRow &row, const std::string &file);
// the thermochemistry of each solid that has one
void add_salts(const Files &files, TableSet &set);
// the reactions of those that no reaction lists
void add_precipitations(const Files &files, TableSet &set);

} // namespace chemdata::detail
