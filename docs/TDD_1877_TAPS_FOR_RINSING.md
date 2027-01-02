# Stage 1877: a tap in two rinsing puzzles, and one that keeps its jug

**Why:** the user, 2026-12-27: "In any puzzle where there's a large amount of water available and having infinite water won't change the puzzle, I want a tap instead." Third and last group of
the table of all 80 (request 2301); Stages 1854 and 1868 are the first two.

| puzzle | the water before | now |
|---|---|---|
| What nothing takes (`nothing_takes`) | 150 g in a beaker | the salt's cup is filled at the tap; a rinse comes in a cup that has been emptied |
| No helper on the shelf (`own_helper`) | a jug of 150 g | the rinse comes from the tap in the spare cup |
| Wait before you pour (`wait_pour`) | a jug of 45 g | the jug stays: see the trial |

Data only: no goal, amount, hint or explanation changes; the other things close the gap the water left.

## The trial the Judge asked for (request 2301)

"For Wait before you pour first the trial you name (several quick rinses must not win), and if they win it keeps its jug." They win, so it keeps its jug.

The pile's cup filled to 100 mL at a tap, stirred, and poured into the sink at once, over and over (bec43495c, https://github.com/AlonKellner/chem-game-v2/actions/runs/53230404624). Its goal allows
under 0.3 g of salt and all of the chalk; about 1.08 g of chalk of 1.1 g stays throughout.

| stirred each time | stood before the pour | solid salt left after rinse 1 | 2 | 3 | 4 | won |
|---|---|---|---|---|---|---|
| no | no | 8.90 g | 8.80 | 8.70 | 8.61 | no, in 8 |
| 5 s | no | 5.28 g | 2.67 | 1.08 | 0.27 | yes |
| 5 s | 5 s | 4.63 g | 1.87 | 0.47 | 0.02 | yes |

The tap left running over the pile does not win in ten minutes (2.4 g of salt left), and takes the chalk with it. So endless water does change this puzzle: waiting, its point, is not needed.
The trial's code was for the bench with a tap and is not kept.

## Tests

- The solutions, `test_puzzle_nothing_takes_1801.cpp` and `test_puzzles_1336.cpp` take their water at the tap; no check changes.
- "What nothing takes", Stage 1824's way of putting the salt's pile into the beaker of water is the tap's water onto the pile now: that beaker is gone.
- Found by these tests, and mended first in Stage 1894: a tap used again right after a powder was tipped let out its whole main.
- "What nothing takes" opens at 3.02x, not 3.3x: its floor in `test_puzzle_fit_1725.cpp` is 3.0, as Stage 1854's "Too much salt". The opening view takes in the tap and its sink, which set its height.
- passes on base: a laid-out puzzle opens at its floor zoom and its labels stand clear (Stage 1725): its floor for "What nothing takes" goes from 3.3 to 3.0, where the tall tap puts it; main's bench has no tap and opens at 3.3 or closer.
