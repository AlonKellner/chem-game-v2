# Stage 1262: puzzles 13 and 14, the pink salt

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, the end of "A liquid gets full". The inbox's answer to
q1199. Stacked on Stage 1259, with main merged for Chem's pink rock salt (Stage 1177).

## What it does

- `data/puzzles/pink_washed.json`, puzzle 13 (R): 6 g of pink rock salt (5280 millimetre grains) with 1 g of saltpetre,
  50 mL of water, a jar of 30 g of white salt, a funnel with paper over a flask. The goal: at least 5 g of the pink salt
  on the paper, with no saltpetre on it.
- `data/puzzles/pink_saved.json`, puzzle 14 (T): the pink salt with 1 g of chalk and 1 g of saltpetre, thin acid (0.05
  mol of hydrochloric acid in 50 g of water), the white salt, the funnel and flask. The goal: at least 5.5 g of the pink
  salt, with no chalk and no saltpetre.
- The section's summary gains its last line, "Fill it with what you want to keep"; its own entry in `data/sources.json`.

## Tests

`native/tests/game/test_puzzles.cpp`:
- 13: in plain water an hour, none of the pink salt is left. Filled with white salt (25 g stirred into the water,
  poured off through the paper), the powder stirred into the full water 20 minutes and filtered: 5.97 g of the pink
  salt on the paper, no saltpetre.
- 14: in plain acid an hour, none of the pink salt and none of the chalk is left. In acid filled the same way: 5.64 g
  of the pink salt (the walkthrough: 5.6 of 6), no chalk, no saltpetre.

## Records

No record moves.
