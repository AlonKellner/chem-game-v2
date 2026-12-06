#pragma once
// An experiment's unknowns as a seed rolls them (Stage 230, GAME_SPEC §13.11; §13.10): what Lab::open holds of a range
// and of alternatives, named so the author's inspector shows the same; and "roll another seed".
#include <nlohmann/json.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

namespace lab {

// a value, or a range [lo, hi] rolled by the seed under its key ("<item>:<species>"): lo + (hi - lo) (1 + share) / 2
double rolled(const nlohmann::json &value, uint64_t seed, const std::string &key);

// which of n alternatives (an item's "one_of") the seed gives the item
size_t rolled_pick(size_t n, uint64_t seed, const std::string &item);

// "roll another seed": the next of a fixed sequence (a SplitMix64 step, to 31 bits, never 0)
uint64_t next_seed(uint64_t seed);

} // namespace lab
