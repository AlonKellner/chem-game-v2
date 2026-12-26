# Stage 1569: puzzle 48 (green) under the least pour: its solution ends green in whole drops

Stage 1561 made the least a pour gives one drop of its liquid off its lip (a bottle's or beaker's lip, water 20 C
0.078 mL). Puzzle 48's solution drew fourteen "0.05 mL" pours from `cup_1`, a beaker: each is now one drop, 0.078 mL.

## The arithmetic (Puzzle's design question: is a drop still a small enough step?)

- The soda is thinned 1 mL in 99 mL: 0.01 M, 10 umol per mL. A drop of it is 0.078 mL = **0.78 umol**.
- The goal (pH 6.8 to 7.4, Stage 1336) is met by 0.68 to 0.95 mL of it: **6.8 to 9.5 umol**, a window about 2.7 umol wide.
- So a drop is 29 % of the window: about 3.5 drops across it, and the cup's pH after each drop, on the lab (the first
  fourteen of sixteen, `test_puzzle_green_drops.cpp`):

  | drop | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 |
  |---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
  | pH | 4.07 | 4.16 | 4.28 | 4.43 | 4.66 | 5.16 | 6.19 | 6.64 | 6.89 | 7.08 | 7.23 | 7.36 | 7.48 | 7.59 | 7.69 | 7.79 |

  Drops 9 to 12 are inside 6.8 to 7.4: **four drops of room**, over Puzzle's rule of two. The first build's fourteen steps
  ended at 7.59, past the green (the first build's 0.05 mL pours had 0.28 mL of room, five or six steps).
- **The Inbox's "a drop about a fifth of the window" was set aside**: it would thin the soda to 1 mL in 149 mL and ask
  a person for 17 to 23 drop pours for one cup (a click each); with four drops of room the lesson ("too strong, so thin
  it") is the same. Puzzle chose this (2026-12-26) and tells the Inbox.

## What changes

- PZ1's steps for 48 (`puzzle_solutions.json`): ten drops, not fourteen (the tenth, pH 7.08, mid-window).
- 48's `explain` in `data/puzzles.json`: "in pours of 0.05 mL" becomes "a drop at a time (the least a pour gives is one
  drop, 0.08 mL)", "about 0.7 to 0.95 mL" "about 9 to 12 drops (0.7 to 0.95 mL)"; the three hints are unchanged ("the
  smallest pours" is a drop).
- `PUZZLE_WALKTHROUGHS.md` 48's run paragraph gets the drops' readout.
- No bench, goal or data row changes.

## Tests

`test_puzzle_green_drops.cpp`: the cup's pH after sixteen drops (the table above): four inside the window (drops 9 to 12),
the tenth in it, the eighth below and the fourteenth above. PZ1 (`test_puzzle_solutions`) plays the ten-drop solution.
