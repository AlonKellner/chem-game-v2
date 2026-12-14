#pragma once
// A draw by height (Stage 474, GAME_SPEC §13 `fill` at a height, §18 DR1): what a sample drawn from a vessel's contents
// takes from each cell it comes from.
#include <cstdint>
#include <string>
#include <vector>

#include "chem/species.hpp"
#include "chem/world.hpp"

namespace lab::draw {

// what a draw takes from one cell: each species' quanta
struct Taken {
	int32_t cell = -1;
	std::vector<chem::SpeciesAmount> amounts;
};

// one cell a draw may take from: what it held as the draw began
struct Held {
	int32_t cell = -1;
	std::vector<int64_t> amount;
};

// DR1: each species taken from each cell is at most what it held and none of a wall; a draw `whole` (its slab the whole
// of the contents) takes every quantum of each cell's liquid, dissolved and `sinking` species. "" when it holds, else what
// fails.
std::string check_DR1(const chem::SpeciesTable &table, const std::vector<Held> &held, const std::vector<Taken> &taken, bool whole,
		const std::vector<bool> &sinking);

} // namespace lab::draw
