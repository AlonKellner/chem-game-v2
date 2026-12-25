# TDD 1465: puzzle 19, the bead that hangs

**Spec:** `docs/roadmap/PUZZLE_WALKTHROUGHS.md` 19 (iteration 4; layered, the user's round 3; Chem's run on the engine).

## What changes

- `data/puzzles/bead_hangs.json`: a 100 mL measuring cylinder ("a tall glass") with one 5 mm nylon 66 bead (0.074 g); 30 mL of
  26 % salt water as `density_column.json`'s scaled by 1.5; a jug of 100 g of water. Its goal: the bead between the 15 and 25 mL
  marks for 600 s (`for_s`, Stage 1169), judged where the glass stands.
- The goal reads where the bead rests with the measure that was there: `{"what": "nylon_66", "measure": "rests_ml"}` (Stage 485,
  the mark a solid rests at). A goal with no such solid is never met. No new quantity, no lab or screen code.
- `data/puzzles.json`: 19 after 18, its hints and explanation from the walk-through.

## Runs (`native/tests/game/test_puzzles_1465.cpp`)

| Way | Where the bead rests, every 100 s | Goal |
|---|---|---|
| 20 mL salt water, then 20 mL water gently | 22.62, 22.61 ... 22.58 mL (42.6 in the glass) | met |
| Half and half, stirred | 0 (the floor) | not met |
| Water first, the salt water laid over it | 0 (the floor): they mix | not met |
| Matched mix (all 26.6 mL of the cup's salt water, 10.9 mL of water), stirred | 40.86 (the surface) | not met |

The bead rests at the top of the salt water's layer, 22.6 mL: under the 20 mL of water laid over it. Puzzle asked for the matched
mix as a possible second way (real beads hang anywhere in such a mix). On the engine, at the mix the bench's own volumes give, the bead
floats to the top: an edge, so no second way. Nothing was tuned for it.

A note for the science owners: the cup's 26 % salt water (26.58 g of water, 0.160 mol of salt, 35.9 g) reads 26.6 mL. At 1.197 g/mL
it would be 30.0 mL.

No record moves: a puzzle's bench is not digested.
