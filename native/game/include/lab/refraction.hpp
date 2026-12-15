#pragma once
// A liquid's index at the sodium D line (Stage 474, GAME_SPEC §12.3 "A solution's index", §13 refractometer): what an
// Abbe refractometer reads of a sample.
#include "chem/species.hpp"
#include "chem/world.hpp"

namespace lab::refraction {

// A cell's liquid's index at 589.3 nm relative to vacuum, every volume at `kelvin`: its liquids' own indices by their
// share of their volume (those with an index known), and its solutes' molar refractions by Lorentz and Lorenz over the
// solution's volume (its liquids', its solutes' at infinite dilution, their volume of mixing: Stage 460's law, not
// rounded as the picture's is). A solute with no refraction known is left out, its volume too. 0: no liquid.
double index_d(const chem::SpeciesTable &table, const chem::CellState &cell, double kelvin);

} // namespace lab::refraction
