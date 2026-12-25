# TDD 1369: puzzle 58 as a hand at the pour bar plays it

GAME_SPEC §13.7 Puzzles; `docs/roadmap/PUZZLE_WALKTHROUGHS.md` (iteration 3), puzzle 58 (Stage 1312's bench,
`data/puzzles/four_salts.json`). Puzzle asked whether a person at the pour bar can meet its pH band of 4 to 10.

## What the bar gives

The four bottles hold the same volume, 40.0715 mL each (within 1e-5 mL), so the bottle's 20 mL mark (a bar stop) pours
20.07 mL of each: the first halves match far inside the 4 µmol a pH of 4 to 10 asks. The second half, poured all,
leaves the bottle's wet film behind, about 0.07 mL (0.07 g of water) short.

| cup | its two pours | pH |
|---|---|---|
| NaCl | hydrochloric's first half, soda's first half | 5.6 |
| KCl | hydrochloric's rest, potash's first half | 11.0 |
| NaNO3 | nitric's first half, soda's rest | 3.0 |
| KNO3 | nitric's rest, potash's rest | 5.6 |

So with 4 to 10, an honest player fails on the order the pours happened in. Puzzle chose 2 to 12: the ions still part
right pairs from wrong (each cup's 19 mmol of its two ions, at most 0.1 mmol of the others), and a wrong bottle is still
caught by its ions. Puzzle's words too: the summary and the goals say "the acid and the base spent on each other", not
"no acid or base left" (a cup at pH 3.0 still has some acid).

## Tests

| test | what it holds |
|---|---|
| `test_puzzles_1369.cpp` "puzzles: 58, four salts by hand…" | the order above, through the bar's stops, meets all four; a wrong pair still does not |
| `test_puzzles_1312.cpp` (unchanged) | exact 20 mL pours meet all four (pH 5.2 to 5.9) |

## Records

None: no experiment, no digest moves.
