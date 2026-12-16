#pragma once

#include "chem/species.hpp"

#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

// A table many times the size of another, to measure by (GAME_SPEC §19 "Cost by what a cell holds"; Stage 525,
// docs/TDD_525_COST_BY_WHAT_IS_HELD.md): the table as it is, then whole copies of it. Every species, reaction and
// medium again under an id of its own ("water~2"), each copy's reactions over that copy's species alone. Nothing a
// bench holds is a copy's, so a lab opened on it does what it does on the table itself, step for step; what more it
// costs is what the size of the table costs.
namespace chemdata {

struct Padded {
	Padded() = default;
	Padded(const Padded &) = delete;
	Padded &operator=(const Padded &) = delete;

	const chem::SpeciesTable &table() const { return *made; }
	std::optional<chem::SpeciesTable> made;
	std::vector<chem::Reaction> reactions; // over `made`: the given ones in their order, then each copy's
};

// `times` as many species and reactions (1: the table and its reactions made again, no copy), or null with the reason.
// A copy's dissolved species are made of the particles the first's are (a table holds MAX_PARTICLES of them), and a
// copy's liquids are water's in what they flow by (MAX_LIQUIDS): both are sized in play by T-FND-6.
std::shared_ptr<const Padded> padded(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, int times, std::string &why);

} // namespace chemdata
