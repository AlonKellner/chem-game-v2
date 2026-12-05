#pragma once
// The author mode's palette (Stage 220, GAME_SPEC §13.11): every kind of item, every glassware kind in every capacity
// it is offered in, and a jar of every species a jar can hold, each a supply's spec (no "at"), its id its name.
#include "chem/species.hpp"

#include <nlohmann/json.hpp>

#include <string>
#include <vector>

namespace lab {

// data/palette.json's items, then a jar of every species neither a wall nor retired nor charged and with its thermo,
// by its phase's rule (the table's order): a solid's grains in a beaker, a liquid in a beaker, a dissolved one in water
// in a bottle (its label its molarity), a gas in a conical flask
std::vector<nlohmann::json> palette(const chem::SpeciesTable &table);

// (Stage 220) a new bench to author: data/palette.json's "bench", the game's grid and room, nothing on it
nlohmann::json empty_bench();

// a bench to author: the file's own, with the palette's entries after its items as supplies, each renamed where the
// file holds its id (a number after it); `added` the palette's ids as the bench names them
nlohmann::json with_palette(const nlohmann::json &file, const std::vector<nlohmann::json> &entries, std::vector<std::string> &added);

// the file again from such a bench (Lab::bench's): the palette's supplies left out, its limits the file's
nlohmann::json without_palette(nlohmann::json bench, const std::vector<std::string> &added, const nlohmann::json &limits);

} // namespace lab
