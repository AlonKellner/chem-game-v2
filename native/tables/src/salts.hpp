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
// whether a reaction of the set is this one, written either way round
bool is_listed(const TableSet &set, const std::vector<chem::Term> &terms);
// each ion's dissolved species, or -1
std::vector<int> dissolved_ions(const TableSet &set);
std::optional<Constitution> constitution_of(const TableSet &set, const SpeciesRow &row, const std::vector<int> &dissolved);

// "dissolves" of a solid's row
void read_dissolves(const json &s, SpeciesRow &row, const std::string &file);
void read_tested(const json &s, SpeciesRow &row, const std::string &file); // (Stage 880)
void find_tested(TableSet &set, const std::string &file);
// the thermochemistry of each solid that has one
void add_salts(const Files &files, TableSet &set);
// (Stage 563) the same of each known by how much of it water holds (its "molality"): what makes its solution saturated there
// by the table's own activities. The table is as made of the rows so far (a solid has no part in a solution's activities);
// false where there is none, and the rows are then as they were. Else the table is to be made again of them
bool saturate_salts(const Files &files, TableSet &set);
// (Stage 563) how the crystals of what dissolves well come, grow and go where nothing lists it (estimators.json, "soluble_salt");
// `in`, the crystal, is the caller's to give
chem::Kinetics soluble_crystals(const Files &files);
// the reactions of those that no reaction lists
void add_precipitations(const Files &files, TableSet &set);

} // namespace chemdata::detail
