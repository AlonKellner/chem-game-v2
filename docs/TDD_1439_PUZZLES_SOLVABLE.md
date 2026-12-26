# Stage 1439: every puzzle can be solved (PZ1)

**Why** (the user's R-PUZ-SEQ, through the inbox 2026-12-25; Playtest's item 8): an agent playtester is to solve every
puzzle in sequence. A failure should be about teaching, never about a puzzle that cannot be finished. A machine proves each
one can be.

## What it holds

- `native/tests/data/puzzle_solutions.json` ("chem-puzzle-solutions/1"): each puzzle's walk-through as the lab's commands
  (`Lab::command`). The 59 were taken from the tests of the stages that built each puzzle, the solving path of each.
  The test data is not the game's: the walk-through (`explain`) is the player's own.
- `test_puzzle_solutions.cpp`, the PZ1 check (GAME_SPEC §18):
  - Every puzzle the game lists has a solution, and each solution names a listed puzzle.
  - Each is played on the bench the game opens for it (the catalogue chosen on the screen, `Ui::choose`), a frame after
    each command, then ten frames.
  - The screen has it solved: every goal met at once, as `Ui::puzzle_list` says.
  - Where one falls short, its goals and vessels are told.
- The self-test: puzzle 1's solution cut short leaves it unsolved, and a step the bench refuses fails it.

## Estimates in the extraction, held by the run

Where a stage's test decided at run time (a loop until a reading), the count was fixed from its TDD: 48's 14 drops of
0.05 mL; 67's 23 acid steps of 2 mL; 68's four 1 mL steps after 24 mL; 76's and 77's acid steps and filter pours; tips
left out where the solid is gone by then (23, 66, 72, 74, 75, 76, 77). The first remote run solved all 59.

## The format's three additions

- **Ways**: a puzzle solved more than one way is `{"ways": {name: steps}}`, and each way is played on its own fresh bench.
  27 has two (the inbox's decision, 2026-12-25): by the crust, and by density. In the density way, the pipette's 0.2 mL
  of each cup is weighed (`{"weigh": item, "as": name}`, what the vessel holds, glass not counted). A step
  `{"expect": {"heavier", "than", "by_g"}}` checks what the player reads off the weights: each salt cup at least 4 mg
  heavier than each water cup.
- **Optional steps** (`"optional": true`): a step a hand takes only where it can. Examples are a solid tipped after
  filtering, only if some is left (24, 25, 28), and 22's burner taken off its cup first (Flow's Stage 1471 sets it
  under the salt).
- PZ1 found its first gap on a merge of main: 24, 25 and 28 (Stage 1353) had landed with no solution. Theirs, 19's
  (Stage 1465) and 27's second way are here. All 62 listed puzzles are solved (remote, `test_puzzle_solutions`).

## Done here

- q1478's two owed checks (Stage 1416 landed), in `test_puzzle_mysteries.cpp`: one guess per bench, and the
  `without_guesses` self-test.
- 53's calculator in the walk-through: "chalk dissolved per 1 mL of vinegar (g/mL)", noted beside the user's original.

## What follows

- 19a (Flow's Stage 1470, landed before this one) is here: each cup weighed on the scale, the salt two at least 2 g heavier. From now on a puzzle landing without a solution fails PZ1, so its stage adds it.
- Playtest's items 6 and 7 (a report per puzzle at close, a journal per puzzle): Stage 1482.

**Records**: none moves (a test and its data).
