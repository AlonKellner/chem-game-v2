// A solid's sizes (GAME_SPEC §9, Sizes; Stage 509, docs/TDD_509_SIZE_CLASSES.md): a solid in a cell of more than one size is
// kept as classes of equal spheres (CellState::grades), each with its own grains as they grow and dissolve. A solid of one
// size has none: its count and its amount are its one class.
#pragma once

#include "chem/species.hpp"
#include "chem/world.hpp"

#include <cstdint>
#include <vector>

namespace chem {

using Grades = std::vector<Grade>;

// the most classes a solid keeps in a cell: past them, the two whose joining changes its area the least are made one
inline constexpr size_t GRADES_MOST = 8;
// two classes whose grains are no further apart than this, across, are one (equal spheres of their count and amount have
// their area to some 0.03 %)
inline constexpr double GRADES_ALIKE = 1.05;
// a nucleus, quanta: a few hundred formula units (a critical nucleus holds tens to thousands: Stage 125), of a quantum's
// 6e11. What it weighs is taken from its solid's other grains, and is nothing to them
inline constexpr double NUCLEUS_QUANTA = 1e-9;

// whether a solid is kept as classes in a cell
bool graded(const CellState &cell, SpeciesId species);
// its classes there, the widest first: those kept, or the one of all of it (none of it: none)
Grades grades_of(const CellState &cell, SpeciesId species);
// its classes set: those left with nothing dropped, the alike made one, no more than GRADES_MOST, their quanta scaled to
// what the cell holds of it and its count theirs (one class: kept as its count alone)
void put_grades(CellState &cell, SpeciesId species, Grades classes);
// classes holding `total` quanta instead, every grain's diameter changed by the same length (McCabe's law: a solid grown or
// dissolved at one rate over its surface, whatever its grains' sizes); a class whose grains come to nothing is left none
void grow_alike(Grades &classes, double total);
// one grain of a class, m across
double grade_diameter(const SpeciesDef &solid, const Grade &grade);
// the area of a solid's grains in a cell, m^2: each class's as equal spheres (GAME_SPEC §7)
double solid_area(const SpeciesTable &table, const CellState &cell, SpeciesId species);

} // namespace chem
