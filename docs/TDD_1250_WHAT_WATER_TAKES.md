# Stage 1250: puzzles 3 and 5, what water takes and what it leaves

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, the section "What water takes, and what it leaves".
The inbox's answer to q1199: puzzle benches from the walkthroughs, "Run: both" first, in catalogue order. Stacked on
Stage 1242 (the catalogue it adds to).

## What it does

- `data/puzzles/two_in_one.json`, puzzle 3 (I): 6 g of table salt and 4 g of saltpetre in two dishes and one cup of
  20 mL of water; the goal: both solids gone into the cup.
- `data/puzzles/nothing_takes.json`, puzzle 5 (I): a dish each of table salt, chalk and sand (quartz, Stage 727), 1 g
  each; water; acid. Goals: the salt dissolved in the water, the chalk in the acid, and all the sand handed in with
  nothing else.
- `data/puzzles.json`: the section, with the walkthroughs' summary, after "Pour it all"; the two puzzles in it.
- `data/sources.json`: an entry of their own (so the next puzzle stage does not meet this one on one line).

**Left out: puzzle 4, "No room for water".** Its riddle is acid poured into a cup full to the brim running over with the
water. A pour that runs over fails the kernel's X3 invariant (ionic strength 222 after, 0.39 before, in one step), told to
Watch for the error ledger, 2026-12-24. It comes with the kernel's fix.

## Tests

`native/tests/game/test_puzzles.cpp`: 3, both solids tipped into the cup and stirred: both gone, the cup at 12.8 C (the
walkthrough: about 13 C). 5, the salt into the water, the chalk into the acid, the sand handed in: every goal met; the
sand tipped into the acid stays whole after ten minutes. Stage 1180's list test counts five puzzles.

## Records

No record moves.
