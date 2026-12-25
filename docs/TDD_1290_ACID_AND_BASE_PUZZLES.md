# Stage 1290: puzzles 32, 37 and 38, a base undoes acid

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, the first of part two: "32. The chalk out of the salt,
with only acid", "37. Acid or water?" and "38. Acid, water or base". Stacked on Stage 1281. Puzzles 25 and 28 ("Cold
gives back") were built here first and held: a seed of saltpetre grows 0.18 g in 20 min near 0 °C, where the walkthrough
needs grams in minutes; Chem's Stage 1294 mends the rate and the breeding of crystals in a stirred cup.

## What it does

- Two new sections in `data/puzzles.json`: "base" (A base undoes acid) and "a_little" (A little of a cup tells about all
  of it).
- `data/puzzles/chalk_with_acid.json` (I): 3 g of table salt and 1 g of chalk as one pile, 30 mL of 1 M hydrochloric
  acid, 5 mL of caustic soda of the same amount, an empty cup. One goal: at least 0.98 g of chalk with at most 0.01 g of
  salt on the pile.
- `data/puzzles/acid_or_water.json` (I): six cups, three of 1 M acid and three of water, six test tubes, crumbs of chalk,
  two jugs. Each jug's goal holds its own liquid and no calcium.
- `data/puzzles/acid_water_base.json` (R): two cups each of acid, water and 2 M caustic soda, twelve test tubes, a jar of
  1 M acid, crumbs of chalk, three jugs, each holding its own and nothing of the others.
- Their entries in `data/sources.json`, with `"refs": []`; their tests in `native/tests/game/test_puzzles_1290.cpp`.

## Tests

With no CHEM_ASSERT:
- 32: the acid on the pile eats all of the chalk. Not met. The soda into the acid (30.2 °C), then onto the pile, stirred
  ten minutes, poured off: 0.998 g of chalk, no salt. Met.
- 37: a crumb in each cup spoils the acid (the acid jug 0.0015 mol of calcium). Not met. 2 mL of each in a tube with a
  crumb: eaten in acid, 0.050 g whole in water; the jugs hold 0.069 mol of chloride and 72.0 g of water. Met.
- 38: chalk alone finds the acid, but the still four guessed wrong spoil the jugs. Not met. The still four tested again,
  2 mL with 2 mL of the jar's acid: eaten where it was water, 0.0498 g whole where it was base. Met (0.050 mol of
  chloride, 34.0 g of water, 0.090 mol of sodium).

## Records

No record moves.
