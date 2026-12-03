#pragma once

#include "chem/species.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

// The components of a set of reactions (GAME_SPEC §8, Components): what every one of them conserves. A cell's fast
// equilibria move its species among themselves and leave these sums as they were, so a cell at equilibrium is known
// by them and its energy: they are what its equilibrium is solved in. Whole numbers throughout: no rounding, the same
// on every platform.
namespace chem {

struct Components {
	// false: a number passed int64 on the way (no chemistry's stoichiometry does: such a set is refused)
	bool ok = false;
	// the species the reactions name, ascending: what the columns below are over
	std::vector<SpeciesId> species;
	// how many of the reactions are independent, and which: the first of each (one left out is a combination of
	// those before it)
	int rank = 0;
	std::vector<size_t> independent;
	// what every reaction conserves: `species.size() - rank` rows over `species`, independent, each of whole numbers
	// with no common factor and its first one positive. For a row c, the sum of c[i] times the amount of species[i] is
	// unchanged by any extent of any of the reactions. (A basis over the rationals of all that is conserved.)
	std::vector<std::vector<int64_t>> conserved;
	// the reactions' invariant factors (Smith's normal form; `rank` of them, each dividing the next). All 1 (`whole`):
	// whole extents of the reactions reach every whole-number change of the species that keeps what is conserved, so
	// an equilibrium solved in real numbers rounds to whole extents with nothing left over.
	std::vector<int64_t> factors;
	bool whole = false;
};

// Of reactions (their terms): the columns are the species they name. `factors` false: the invariant factors are
// left unfound (`factors` empty, `whole` false), for one that has them of the whole set already (Stage 158: a cell's
// solve, of the reactions that can go in it: the sums and the rank are what it reads).
Components components_of(std::span<const Reaction> reactions, bool factors = true);
// Of a matrix, a row a reaction and a column a species, each entry the species' stoichiometric number (rows of one
// length): `species` are then the columns' indices. What datagen and the tests give.
Components components_of(const std::vector<std::vector<int64_t>> &rows, bool factors = true);

} // namespace chem
