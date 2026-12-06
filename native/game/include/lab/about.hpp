#pragma once
// What each thing in the supplies cabinet is and how it is used (GAME_SPEC §13.1 Supplies, Stage 246;
// docs/TDD_246_DRY_ACIDS.md): data/about.json, embedded at build. Text for a reader, never physics.
#include "lab/lab.hpp"

#include <string>
#include <string_view>

namespace lab::about {

// what an item is of in data/about.json: glassware:<id> for a vessel of a glassware; kind:condenser for a condenser;
// kind:lamp for a discharge lamp; else kind:<kind>
std::string key_of(const ItemView &item);
// its description, or empty where data/about.json has none
std::string_view of(const ItemView &item);
// a key's (kind:timer, kind:tubing, glassware:beaker), or empty
std::string_view of_key(std::string_view key);

} // namespace lab::about
