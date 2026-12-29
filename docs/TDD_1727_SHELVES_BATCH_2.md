# Stage 1727: nine more puzzles laid out in shelves (the user's play note 5, 2026-12-27; second batch)

**Why:** note 5 (see `docs/TDD_1725_PUZZLES_BY_SHELVES.md`). The puzzles are taken in the order the user plays them (puzzle 1 upward), by hand,
positions only (`tools/relayout.py`); the fit check's `UNMOVED` list loses nine names (41 left). The fit check's `LAB_FIT_PRINT=1` now prints each thing's
square and size (the working sheet of a layout).

| puzzle | before (squares, ratio to the least) | after (squares, ratio) | opening zoom before -> after |
|---|---|---|---|
| 1 pour_apart | 35 x 7, 3.39 | 19 x 7, 1.0 (stock, then the three cups, one square between) | 1.75 -> 3.29 |
| 2 one_cup_short | 23 x 7, 3.10 | 11 x 7, 1.0 | 2.70 -> 4.0 |
| 3 two_in_one | 15 x 7, 1.32 | 9 x 7, 1.0 | 4.0 -> 4.0 |
| 4 no_room | 19 x 7, 2.11 | 9 x 7, 1.0 | 3.28 -> 4.0 |
| 5 nothing_takes | 31 x 7, 3.75 | 16 x 7, 1.0 | 1.98 -> 3.92 |
| 6 wait_pour | 19 x 7, 2.11 | 11 x 7, 1.0 | 3.29 -> 4.0 |
| 10 wrong_kept | 31 x 14, 1.41 | 17 x 14, 1.0 (the funnel over its flask) | 1.97 -> 3.05 |
| 12 two_small_cups | 24 x 6, 4.59 | 11 x 6, 1.0 | 2.57 -> 4.0 |
| 15 water_three_ways | 27 x 7, 4.27 | 13 x 7, 1.0 | 2.32 -> 4.0 |

Every puzzle keeps its things' left-to-right order, so no layout says more than the old one did; nothing stands over a burner, and no jug is over the cup it
answers. The floors in the second test case are the zooms above, rounded down.

**Left out, named:** carry_safely (2a): the marks' distance is its mechanics (the tests walk "the quickest a person carries it across the bench", and the heat
that reaches the hands depends on the walk), so it waits for a stage that can re-measure the carry. too_much_salt (11) stays after Flow's note 18.

**Tests that held pixels or squares of the old layouts** (the gate's four failures, mended; no limit loosened): 1724's puzzle-4 pour reads the drawn
layers' column at its new place (x 1222, the boundary line at 650); puzzle 1's carried-beaker test looks for a bare place the size of a beaker's footprint
(3 wide) and not 13; the help card's squares are counted on column 28, rows 0..29 (14 and 15 are under it); 1670's zoom is 1.2 (puzzle 1 opens at 3.3x,
and 2.0 on top put the view at 6.6x, where the carried beaker did not leave its place).

passes on base: puzzle next: on a zoomed view a vessel carried over its place is dropped where the pointer is, not at the raw screen point (Stage 1670): it holds a behaviour that was already true on main; here only its zoom factor and the places it looks for moved with the layout, so it passes on the old layout too.

passes on base: puzzles: a beaker pressed and carried at a person's pace, held down, onto a cup and let go there asks what to pour, and poured by it; onto a free square, it stands there (Stages 1228, 1248): the same: its search for a bare place was narrowed to a beaker's footprint, and what it holds was true on main.

passes on base: text player: a square under a puzzle's help card is said to be under it (Stage 1230): the same: it counts the squares under the card on the column the new opening view shows; the behaviour was already true on main.
