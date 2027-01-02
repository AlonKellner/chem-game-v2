# Stage 1877: a tap in the three rinsing puzzles

**Why:** the user, 2026-12-27: "In any puzzle where there's a large amount of water available and having infinite water won't change the puzzle, I want a tap instead." Third and last group of
the table of all 80 (request 2301); Stages 1854 and 1868 are the first two.

| puzzle | the water before | now |
|---|---|---|
| What nothing takes (`nothing_takes`) | 150 g in a beaker | the salt's cup is filled at the tap; a rinse comes in a cup that has been emptied |
| No helper on the shelf (`own_helper`) | a jug of 150 g | the rinse comes from the tap in the spare cup |
| Wait before you pour (`wait_pour`) | a jug of 45 g | the pile's cup is filled at the tap |

Data only: no goal, amount or hint changes (one word of an explanation, "from the jug", is "from the tap"); the other things close the gap the water left.

## The trial the Judge asked for (request 2301)

TRIAL

## Tests

- The solutions, `test_puzzle_nothing_takes_1801.cpp`, `test_puzzles_1336.cpp` and `test_puzzles.cpp` (puzzle 6) take their water at the tap; no check changes.
- "What nothing takes", Stage 1824's way of putting the salt's pile into the beaker of water is the tap's water onto the pile now: that beaker is gone.
