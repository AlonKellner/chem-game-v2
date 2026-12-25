# Stage 1266: the puzzles' sources name their works, and puzzle 10 puts its funnel on last

Stacked on Stage 1265. No behaviour of the lab changes, and no record moves.

## What it does

- `data/sources.json`: the five puzzle entries of Stages 1253 to 1265 gain `"refs": []` (benches of our own design,
  naming no work). From 12-26 01:00 UTC an entry without `"refs"` fails every gate (Watch).
- Puzzle 10's test (Stage 1253) puts the funnel on its flask just before the pour, not first. Put on first, the tips into
  the stirred liquid and the wait after them trip `lab_pouring.cpp`'s CHEM_ASSERTs: a pour's cell is added within a step,
  and then "no such cell" follows twice. Release builds report it and go on, so 1253's gate passed; debug builds abort.
  The fault is told to Watch: bench `wrong_kept.json`, then attach, stir, two tips, wait 600.

- Stage 1180's list test reads how many puzzles there are from `data/puzzles.json`, and each puzzle stage from here puts
  its tests in a file of its own (the inbox, 22:24: no third land lane; 1253 and 1259 were held behind other stages for
  their lines in `test_puzzles.cpp`).

**Left out: puzzle 4, "No room for water".** Chem's Stage 1252 mended its X3, but its riddle does not hold on the engine.
Acid poured into the cup filled to the brim sinks and pushes plain water over the rim (80 of 90 g stay), and every grain
of the chalk goes, with 0.025 mol of acid or with 0.021. The walkthrough's "any acid poured in runs over the side" needs
another bench, and that is told to the inbox.

## Tests

`lab_tests puzzles:*` with no CHEM_ASSERT.
