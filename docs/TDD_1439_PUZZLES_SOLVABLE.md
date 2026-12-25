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

## What follows

- Once Stage 1424 (a vessel's weight told) and Stage 1451 (the pipette on 27 and 37) land: 27 carries two solutions, by
  the crust and by density (the inbox, 2026-12-25). A "told" step will check the screen's words along a route.
- q1478's two owed checks, done here (Stage 1416 landed): in `test_puzzle_mysteries.cpp` one guess a bench, and the
  `without_guesses` self-test.
- Playtest's items 6 and 7 (a report a puzzle at close, a journal a puzzle), after Stage 1435.

**Records**: none moves (a test and its data).
