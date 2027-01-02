# Stage 1851: puzzle 31, salt from the beach

**Why.** One of the approved walk-throughs not in the game (the user, 2026-12-29T18:03:44Z and 18:05:44Z). It waited for a dish that may be boiled dry; the clear quartz
dish has been on main since Stages 1795 and 1813. It needs Stage 1852: with its oil on, the beach water stopped the lab as it boiled.

**What changes.** Data only: the bench `salt_from_beach`, its catalogue row (place 28, after "Two ways back"), design row and steps. The screen's numbers after it move up by one.

## Where it differs from the walk-through

| Written | Built | Why |
|---|---|---|
| 3 g of clean white salt | and 12 g of the oil in its can, and 9 g of the sand on the paper (the Judge, request 2295) | all of it poured into the dish and boiled gives 4.6 g of clean salt: the sand stays behind in the pour, the oil goes into the air. None of the first three steps was needed |
| a bucket | a 250 mL beaker, 50 g of water with 5 g of salt | the sea has 3.5 %; a pool the sun has half dried needs less boiling |
| cups | an oil can, a quartz dish | each thing has its place |

## Goals against what is reached

| Way | Salt (3 g) | Oil (12 g, under 2 g of water) | Sand (9 g) |
|---|---|---|---|
| the oil poured to the line, 20.5 mL | 4.48 | 15.5, water 0.29 | 10.0 |
| 2.5 mL short of it | 4.97 | 13.5, water 0.29 | 10.0 |
| 1.5 mL past it, a low flame | 4.36 | 15.6, water 1.46 | 10.0 |
| 3.5 mL past it | 4.16 | water 3.5: not met | 10.0 |
| boiled as it is | 4.63 | lost | none |
| filtered with its oil on | 5.00 | lost | 10.0 |

The mistake `oil_gone` is told once under 12 g of oil are left anywhere for half a minute. The oil does not burn in the game: it boils away, and the hint says so.

## The scale of puzzles 3, 11 and 12

Not built, and struck from the walk-throughs (request 2294): 11 is another puzzle now, and pointing at a dish shows its grams. 12's second hint recalls 3 already.

## Tests

`test_puzzle_salt_from_beach_1851.cpp`: three ways that win, each goal passed by 8 % and more, the dish uncracked; two that lose the oil, and the mistake told.
PZ1 plays the solution. Counts in main's tests, one puzzle and three goals more: `test_labelwords_1815.cpp` (80 to 81), `test_goal_labels_seen.cpp` (139 to 142); its
bench named in `test_puzzle_labels.cpp`, `test_puzzle_fit_1725.cpp` (opens at 3.2x or closer) and `test_tip_slurry_1689.cpp`.

passes on base: a laid-out puzzle opens at its floor zoom and its labels stand clear (Stage 1725): its list only gained this puzzle; on main, without the bench, the sweep has nothing of it to open and the older rows hold as they did.

## Not covered

Nobody has played it by hand yet. Flow's stage of 2027-01-03 takes sand along in a whole pour: the solution is played again once it has landed.
