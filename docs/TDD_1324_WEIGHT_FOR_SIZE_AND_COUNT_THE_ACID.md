# Stage 1324: puzzles 18 and 34, heavier for its size and count the acid

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "18. Heavier for its size" (a new section, "How much
room", the volume set's first draft) and "34. Count the acid" (in "A base undoes acid"). The inbox chose these next
(2026-12-25: 18, 34, 35 and 74, as two stages), once every "Run: both" walkthrough was built. Stacked on 1321.

## What it does

- `data/puzzles/heavier_for_size.json` (R): five grey lumps, one piece each (10 mL of aluminium; 5 and 10 mL each of
  iron and lead), weighed by the data's densities; a 100 mL measuring glass with 50 g of water; three trays labelled
  with the walkthrough's densities (2.7, 7.9, 11.3 g in each mL). Three goals, one per tray: all of its metal, none of
  the others. The lumps are Chem's (Stage 1168: a one-particle lump tipped into a measuring cylinder raises its reading
  by its own volume).
- `data/puzzles/count_the_acid.json` (R): 1 g of chalk under 30 g and under 170 g of water; 2.2 M acid in a 3 mL and a
  17 mL cup (20 mL takes both grams, a tenth over). Two goals: each pile gone.
- Their entries in `data/sources.json`, with `"refs": []`; their tests in `native/tests/game/test_puzzles_1324.cpp`.

## Tests

With no CHEM_ASSERT.
- 18: by weight (the two lightest to aluminium, the next two to iron, the heaviest to lead): not met. Each lump into
  the glass: up 5 or 10 mL, 2.70, 7.87 or 11.34 g in each mL; tipped out to the tray between the labels: met.
- 34: the acid matched to the water: the small pile keeps 0.67 g (iteration 2's a22 figure), the big one goes; not
  met. 7 mL from the big acid cup into the small, then one into each pile: both gone. Met.

## Records

No record moves.
