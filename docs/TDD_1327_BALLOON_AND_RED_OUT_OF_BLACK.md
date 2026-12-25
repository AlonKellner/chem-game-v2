# Stage 1327: puzzles 35 and 74, the balloon kept full and red out of black

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "35. Fill the balloon, keep it full" (in "A base
undoes acid") and "74. Red out of black" (T, in "Gases that hurt, and the hood"): the second of the two stages the inbox
chose (2026-12-25). Both were run in part before: 35 with baking soda, 74 with magnesium; here 35 with chalk and 74 with
iron, as written. Stacked on 1324.

## What it does

- `src/lab.cpp`: a bench goal's `item` may be a balloon as well as a vessel (the lab's `Kind::Bag`), judged by what it
  holds (`gas_ml`). A balloon's gas was not a vessel's to read: the flask's own `gas_ml` and its pressure are the same
  whether the balloon on it is full or slack.
- `data/puzzles/balloon_full.json` (R): an empty flask; the demo bench's balloon; 30 mmol of acid; 1 g of chalk; a
  burner. Two goals: at least 100 mL in the balloon; the flask at 25 C or below.
- `data/puzzles/red_out_of_black.json` (T): 0.6 g of black copper oxide; 10 mmol of sulfuric acid in 60 g of water;
  0.6 g of fine iron dust; 50 mmol of hydrochloric acid in 40 g; a funnel over a flask, a second flask; a burner. One
  goal, handed in: at least 0.4 g of copper, at most 5 mg each of iron and of the black.
- Their entries in `data/sources.json`, with `"refs": []`; their tests in `native/tests/game/test_puzzles_1327.cpp`.

## Tests

With no CHEM_ASSERT.
- 35: hot air (the empty flask to 90 C): 68 mL in the balloon, 0.1 mL cooled to 20 C, not met. Acid and chalk with the
  chalk in first and the balloon on after: 0 mL (the chalk's gas, 10 mmol, is made in the step it goes in), not met.
  The balloon on, then the chalk in: 235 mL, and still there at 20 C half an hour on. Met.
- 74: the black kept near 90 C eight times: all of it into the acid, 7.5 mmol of copper. The iron in, an hour: 0.48 g
  of copper and 0.17 g of iron left together; filtered and handed in so, not met. Then the second acid warmed to 85 C,
  twenty minutes: no iron left; filtered: 0.48 g of copper alone. Met.

## Records

No record moves.
