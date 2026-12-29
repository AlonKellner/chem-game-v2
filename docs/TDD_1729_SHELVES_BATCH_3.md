# Stage 1729: six more puzzles laid out in shelves (the user's play note 5, 2026-12-27; third batch)

**Why:** note 5 (see `docs/TDD_1725_PUZZLES_BY_SHELVES.md`, `docs/TDD_1727_SHELVES_BATCH_2.md`). Taken in the order the user plays them, by hand,
positions only (`tools/relayout.py`); the fit check's `UNMOVED` list loses six names (35 left).

| puzzle | before (squares, ratio to the least; for 17a, 17b, 18 and 22 the old measure, which counted the hidden balance or burner, so not comparable with the after) | after (squares, ratio) | opening zoom after |
|---|---|---|---|
| 17a same_room | 47 x 8, 2.82 | 23 x 8, 1.0 (lumps, jar, trays, scale) | 2.69 |
| 17b same_weight | 47 x 8, 2.82 | 23 x 8, 1.0 | 2.69 |
| 18 heavier_for_size | 47 x 8, 2.19 | 29 x 8, 1.0 (five lumps) | 2.12 |
| 19 bead_hangs | 17 x 11, 1.89 | 9 x 8, 1.0 (the tall glass at [24, 21], its foot level with the cups') | 4.0 |
| 19a heavier_water | 44 x 7, 2.47 | 28 x 7, 1.0 | 2.20 |
| 22 one_burner | 27 x 7, 3.24 | 11 x 7, 1.0 | 4.0 |

**Two rectangles, both held to the same limit (1.2):** the old one, every thing counted as on main (so a balance or burner the setup puts under a vessel counts at its old square: 17a, 17b, 18, 22 are 28, 28, 34 and 15 squares wide by it, all within the limit), and beside it the one a player sees (`fit_of(v, true)`), leaving out what stands under a vessel, since its square is the vessel's (the widths in the table). `UNMOVED` reads the old one only. No limit moved; no check was replaced.

Each keeps its things' left-to-right order; nothing stands over a burner. The floors in the fit test's second case are the zooms above, rounded down.

The density jar of 17a and 17b stands at row 21 (as bead_hangs' glass), so jar and balance share the row's foot (the review's minor); 18's stays at row 22: its walk-through (Stage 1402) read the jar at the other square and failed in the gate.

**Left out, named:** carry_safely (2a) and too_much_salt (11), as in Stage 1727.
