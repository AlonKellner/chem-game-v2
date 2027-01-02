# Stage 1833: eighteen more puzzles laid out in shelves (the user's play note 5, 2026-12-27; fourth batch)

**Why:** note 5 (`docs/TDD_1725_PUZZLES_BY_SHELVES.md`, and the batches of Stages 1727 and 1729): every puzzle's vessels in the smallest rectangle.
Positions only (`tools/relayout.py`); no thing, amount, word, goal or limit changes. The fit check's `UNMOVED` list loses eighteen names
(17 left), and each of the table's twenty benches gains a floor for its opening zoom and the check that its labels stand clear.

| puzzle | before (squares, ratio to the least) | after | opened at | opens at |
|---|---|---|---|---|
| Acid for the chalk (`chalk_with_acid`), still listed | 26 x 6, 5.39 | 17 x 6, 2.30 | 3.2x | 4.0x |
| Salt from two that bite (`salt_from_two`), still listed | 29 x 7, 2.60 | 25 x 7, 1.93 | 2.9x | 3.4x |
| Heat when they meet (`hot_without_fire`) | 21 x 7, 2.58 | 14 x 7, 1.15 | 4.0x | 4.0x |
| Too much salt (`too_much_salt`) | 18 x 6, 2.58 | 12 x 6, 1.15 | 4.0x | 4.0x |
| Green (`green`) | 32 x 8, 2.32 | 22 x 8, 1.10 | 2.6x | 3.8x |
| Blue, yellow, blue (`blue_yellow_blue`) | 16 x 6, 2.04 | 12 x 6, 1.15 | 4.0x | 4.0x |
| Cold from what dissolves (`cold_without_ice`) | 18 x 7, 1.90 | 13 x 7, 1.00 | 4.0x | 4.0x |
| Two piles, one acid (`spend_the_acid`) | 23 x 7, 1.63 | 18 x 7, 1.00 | 3.7x | 4.0x |
| Lighter, with nothing poured away (`lighter`) | 19 x 8, 1.60 | 15 x 8, 1.00 | 4.0x | 4.0x |
| Ice that melts to freeze (`no_cold_bath`) | 16 x 7, 1.50 | 14 x 7, 1.15 | 4.0x | 4.0x |
| Acid or water? (`acid_or_water`) | 49 x 9, 3.06 | 30 x 16, 1.15 | 1.7x | 2.8x |
| Two questions, one answer (`two_dyes`) | 50 x 7, 2.97 | 31 x 16, 1.14 | 1.7x | 2.7x |
| Acid, water or base (`acid_water_base`) | 50 x 9, 2.69 | 31 x 16, 1.03 | 1.7x | 2.7x |
| One dye, and a little base (`one_dye_a_little_base`) | 44 x 7, 2.47 | 28 x 16, 1.14 | 1.9x | 3.0x |
| Full or not (`full_or_not`) | 40 x 9, 2.04 | 20 x 16, 1.14 | 2.1x | 2.9x |
| Halves of a salt (`four_salts`) | 37 x 7, 1.88 | 28 x 7, 1.08 | 2.3x | 3.0x |
| Which into which (`without_a_bubble`) | 15 x 7, 1.32 | 13 x 7, 1.00 | 4.0x | 4.0x |
| Count the acid (`count_the_acid`) | 15 x 7, 1.32 | 13 x 7, 1.00 | 4.0x | 4.0x |
| The stronger half (`blue_no_base`) | 17 x 7, 1.28 | 16 x 7, 1.14 | 4.0x | 4.0x |
| Sharp, or deep? (`sharp_or_deep`) | 26 x 7, 1.28 | 25 x 7, 1.18 | 3.2x | 3.4x |

**How.** A bench of one row keeps its order and closes its gaps, as far apart as the limit (1.2) lets its labels stand. The five benches 40 squares
wide or more with tubes ("Full or not", "Acid or water?", "Acid, water or base", "Two questions, one answer", "One dye, and a little base") become two shelves: what is used and what is filled above, the cups to be told apart and the tubes below, three
squares between for the plates.

**Owed from Stage 1828, done here:** `test_secret_log.cpp` names the puzzles that keep only what forms (`four_salts`). A wholly secret puzzle
that turned to that would fail there, and not take the milder branch.

**The labels (`test_labelwords_1815.cpp`).** No label that main shows whole is cut, at the opening view or zoomed right out ("whole"). The second dye's, cut at
main's opening view, is whole now; "Acid, water or base" and "Blue, yellow, blue" leave the list of benches cut at the whole view. "Acid for the chalk" and "Salt
from two that bite" stop short of the limit for it: of a dozen and a half layouts tried, none within 1.2 keeps their labels whole. The first has its empty cup between
two plates and opens as close as a bench can (4x) all the same; the second opens at 3.4x. Both stay in `UNMOVED`.

**Tried and put back:** "A little tells all" (`hold_salt`), 42 x 18 to 29 x 16. Solved, each cup's label says what it held, and is wide: with the two rectangles
closer, cup 2's stood some 700 px from its cup at the whole view, where on main it stands right under it. It keeps main's bench and stays in `UNMOVED`.

**Named as played:** the last case of `test_goal_in_turn_1829.cpp` says "at a person's pace" (owed from Stage 1829); nothing in it changes.

**Left out, named:** carry_safely (its distance is its mechanics, Stage 1727) and the thirteen benches with a funnel over a flask or a bath, whose
rectangle is their stack's height: first_crystal, both_alone, red_out_of_black, clean_chalk, copper_from_blue, rust_clean, not_that_one, base_leaves,
copper_round, salt_fire, copper_from_dust, chalk_off_rust, blue_no_acid.

passes on base: secret log: at a person's pace: on each puzzle that hides anything, the reactions tab names nothing of a reaction run there until the puzzle is done, then names it whole (Stage 1514): main's puzzles are right already; the change closes the milder branch to all but the puzzles named in it (owed from Stage 1828), so that one which comes to keep only what forms fails there.
