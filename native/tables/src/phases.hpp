#pragma once

#include "detail.hpp"

#include "chem/formula.hpp"
#include "chemdata/tables.hpp"

#include <optional>
#include <string>

// A substance's other phases, and the changes between them (GAME_SPEC §8 "A substance's phases"; Stage 532,
// docs/TDD_532_PHASE_SIBLINGS.md): made as a set is read, after what its files list, so nothing listed moves its place.
// What they go by is estimators.json's ("phases" and Joback and Reid's groups): a set without that file has what it
// lists and no more.
namespace chemdata::detail {

// a phase's letter and name (tables.cpp)
const PhaseName &phase_of(chem::Phase phase);

// "melts" and "boils" of a species' row
void read_passes(const json &s, SpeciesRow &row, const std::string &file);
// where a liquid and its other phase stand level at one atmosphere, by the two rows (each phase's heat capacity held),
// and what a mole takes going over there; none where the set has no such phase of it, or they never do
struct Over {
	double kelvin = 0.0, joule = 0.0;
	int to = -1;
};
std::optional<Over> passes_at(const TableSet &set, int liquid, chem::Phase phase);
// each liquid's solid and vapour that the rows lack: from its "melts" and "boils", else estimated from its structure,
// else none
void add_phases(const Files &files, TableSet &set, Names &names);
// the changes between two phases of one substance that no reaction lists: a liquid's evaporating, its freezing, a
// solid's subliming
void add_phase_changes(const Files &files, TableSet &set);

} // namespace chemdata::detail
