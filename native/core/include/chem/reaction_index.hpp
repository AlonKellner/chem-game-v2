#pragma once

#include "chem/species.hpp"
#include "chem/sparse_counts.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

// Reactions looked up by what a cell holds (GAME_SPEC §19 "Cost by what a cell holds"; Stage 525,
// docs/TDD_525_COST_BY_WHAT_IS_HELD.md). Each reaction of a list stands under a species it cannot go without, the one
// of those that the fewest reactions name; what a cell holds marks the few that could have anything to do in it, as bits
// in the list's order, and no other is asked. A mark is a may, never a will: each is still asked what it was.
namespace chem {

// the first bit set at `from` or after it; `size` where there is none
inline size_t next_bit(const uint64_t *bits, size_t size, size_t from) {
	if (from >= size) {
		return size;
	}
	size_t w = from / 64;
	uint64_t word = bits[w] & (~uint64_t{ 0 } << (from % 64));
	const size_t words = (size + 63) / 64;
	while (word == 0) {
		if (++w >= words) {
			return size;
		}
		word = bits[w];
	}
	return std::min(size, w * 64 + static_cast<size_t>(std::countr_zero(word)));
}
inline void set_bit(uint64_t *bits, size_t at) { bits[at / 64] |= uint64_t{ 1 } << (at % 64); }
inline bool bit_at(const uint64_t *bits, size_t at) { return (bits[at / 64] >> (at % 64) & 1U) != 0; }

// how many reactions of some lists name each species: what "the fewest name" is by
std::vector<int32_t> times_named(const SpeciesTable &table, std::initializer_list<std::span<const Reaction>> lists);

struct ReactionsBySpecies {
	std::vector<std::vector<int32_t>> of; // by species: the places of the reactions under it, ascending
	size_t words = 0; // of the list's bits, 64 to a word
	void mark(size_t species, uint64_t *bits) const {
		for (const int32_t r : of[species]) {
			set_bit(bits, static_cast<size_t>(r));
		}
	}
	void mark(const SparseCounts &held, std::vector<uint64_t> &bits) const {
		bits.assign(words, 0);
		held.each([&](size_t s, int64_t) {
			if (s < of.size()) {
				mark(s, bits.data());
			}
		});
	}
};

// Equilibria: each under one species it takes and one it makes, so that one which could go either way is marked
ReactionsBySpecies equilibria_by_species(const SpeciesTable &table, std::span<const Reaction> equilibria);
// Reactions with a rate law: each under its own species (Kinetics::in) or one its rate goes with, all of which must be
// there for a rate; and one that nucleates its solid also under what it makes it from
ReactionsBySpecies rated_by_species(const SpeciesTable &table, std::span<const Reaction> rated);

} // namespace chem
