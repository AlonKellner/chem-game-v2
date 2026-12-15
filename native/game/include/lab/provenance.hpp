#pragma once
// What the screen says of where a substance's numbers come from (GAME_SPEC §4.1 "Where a value comes from", §13.1
// Supplies; Stage 510, docs/TDD_510_PROVENANCE.md): a supply's readout, under what it is. Text for a reader, never physics.
#include "chemdata/provenance.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace lab::provenance {

// a species' own numbers by their class, best first ("measured: heat of formation, entropy", "estimated: heat
// capacity"); none where the sources name none of them
std::vector<std::string> lines_of(const chemdata::Sources &sources, std::string_view species);

} // namespace lab::provenance
