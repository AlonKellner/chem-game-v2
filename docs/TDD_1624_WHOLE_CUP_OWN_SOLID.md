# TDD 1624: each pair's whole cup holds its own solid at its goal's minimum

Stage 1606's review left one minor open: the whole-cup test of puzzle 55a (Stage 1585) checked that a mixed cup holds more than
0.27 g of any solid, below four of the five goals' own minimums, so a cup with the wrong solid, or too little of it, passed the
check and then missed its goal for lack of solid, not for its water.

## What changes

- `native/tests/game/test_puzzles_1585.cpp`: each pair names its own solid and its goal's own minimum (chalk 0.32 g, barium
  sulfate 0.37, copper hydroxide 0.31, iron(III) hydroxide 0.22, zinc hydroxide 0.31: the first term of each goal in
  `data/puzzles/make_solids.json`); the cup is checked to hold that solid at that minimum before it is handed in whole, so the
  goal's not being met is the water's doing for every pair.
- The floor is the larger of the goal's own minimum and the old 0.27 g: the rust goal's own minimum (0.22 g) is under the old
  floor, which stays (the rust pair makes about 0.278 g), so nothing is judged less strictly than before.
- No data, code or record changes.
