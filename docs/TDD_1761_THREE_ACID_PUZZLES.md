# Stage 1761: three puzzles of acids: 46, 47 and 50

**Why.** The second group of the approved walk-throughs that were not in the game (the user, 2026-12-29T18:03:44Z and 18:05:44Z; the first is Stage 1760).
46 and 47 stand in "pH and the dye" before 48, 50 in "Strong acids and weak ones" before 51, which uses it.

**What changes.** Data only: three benches (`ten_times`, `ten_thousand_times`, `rust_tells`), their catalogue rows, design rows and steps. No code; no
record holds a puzzle's bench.

## Where they differ from the walk-throughs

| Puzzle | Written | Built | Why |
|---|---|---|---|
| 46 | cups of 100 mL | the acid in a 50 mL beaker, a 250 mL cup | the lab has no 100 mL beaker |
| 47 | acid at pH 1, a thousand times; "the smallest pour the hand can make is 1 mL" | acid at pH 0, ten thousand times, and the title so | the least pour is a drop, 0.08 mL (Stage 1561): at pH 1 one drop in 80 mL is pH 4 at once |
| 50 | as written | the same; no pH is read or told (`"instruments": {"ph": false}`, as in 44 and 45) | a meter would tell strong from weak at once |

## Goals against what the solution reaches

| Puzzle | Goal | Scripted solution | The tempting way |
|---|---|---|---|
| 46 | pH 1.8 to 2.2, 50 mL | 2.04, 100 mL | half and half 1.4 |
| 47 | pH 3.8 to 4.2, 50 mL | 4.00, 100 mL | a drop in the fullest cup 3.50, in all the water 3.58 |
| 50 | 35 mmol of each acid in its jug, at most 0.5 mmol of the other | 50 and 48 mmol | chalk: all four fizz |

In 46 anything from about 7 to 15 mL of acid in 100 wins. 50 is secret, its cups all wearing the same guess, "strong acid?".

## Tests (`native/tests/game/test_puzzles_1761.cpp`)

46 at 8, 10 and 13 mL, and half and half; 47 in two steps and an hour after, and in one step both ways; 50 with a chalk and a rust sample of every
cup, and every other sharing out of the four cups; its cups tell no pH (`test_puzzle_meter.cpp`). 50 joins `test_puzzle_mysteries.cpp` and `test_secret_walkthroughs.cpp`; PZ1 plays each solution.

Stage 1758's sweep counted twelve secret benches; 50 is one more. The file is Stage 1760's as it stands there, which holds the set found to the benches
whose own files say `secret`; the two stages have the same text of it.

## The dates of the puzzles not built

`docs/roadmap/puzzles_written.json`: seventeen written puzzles not built were due on 2027-01-05. This stage moved 31, 42 and the
eleven mysteries to 01-12, and 49, 53, 62a and 70 to 01-19: heating glassware comes on 01-05, and the rest wait on work after it
(settled by the Judge, request 2059).

## Not covered

Nobody has played them by hand yet.
