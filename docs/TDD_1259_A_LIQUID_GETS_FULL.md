# Stage 1259: puzzles 11 and 12, a liquid gets full

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, the section "A liquid gets full". The inbox's answer
to q1199. Stacked on Stage 1255 (the catalogue it adds to).

## What it does

- `data/puzzles/too_much_salt.json`, puzzle 11 (I): 10 g of table salt, a cup with 20 mL of water, a second cup of 20
  mL. The goal: all the salt dissolved in the cup.
- `data/puzzles/two_small_cups.json`, puzzle 12 (R): 12 g of salt, 8 g of saltpetre, two cups of 20 mL. The goals:
  nothing left lying in either cup, nor in the dishes.
- The section "A liquid gets full" after "Wait, or stop it on the paper"; its own entry in `data/sources.json`.

**Left out:** puzzles 13 and 14 (the pink salt washed, and saved): the next stage.

## Tests

`native/tests/game/test_puzzles.cpp`:
- 11: tipped in and stirred 15 minutes, 2.86 g lies there (the walkthrough: nearly 3 g); the second cup poured in, all
  goes.
- 12: a cup for each, 4.86 g of salt and 3.47 g of saltpetre left (the walkthrough: 4.9 and 2.6; dissolving saltpetre
  cools its cup, and colder water takes less of it); half of each in each cup, all four goals met.

## Records

No record moves.
