# Stage 1945: a bench that keeps a volume keeps it in every word (repair of F12..F20)

Watch's review round of what landed (`make review-landed`). Each finding, and what was done.

| Finding | Mend |
|---|---|
| F12 (blocker, Stage 1809) | The pour panel's slider (`paint_panel`) and its spoken form (`slider_said`) wrote the source's mL ("N mL of M mL"), giving away the density in full_or_not and hold_salt: where the bench keeps the source's volume (`limits.hides(id, "volume")`) they say the share ("N% of its liquid"). |
| F13 (Stage 1809) | The bars' spoken regions (`bars_told`: "N mL in it", a boundary's mL, its foot and top) and the tap's `fill:<id>` slider said the volume the bench keeps: they say "some in it" and the target by its line. |
| F14 | TDD_1809's "Not covered" names every puzzle that keeps a volume. |
| F15 | test_labelwords_1815 reads the plates the screen shows (`labels`, the declared ones) as well as `label`. |
| F16 | two_dyes' second dye said "red in acid, yellow in base": methyl orange is yellow in plain water too; now "red in acid, else yellow" (40 characters at most; Year1's 1921 shows the same label, shorter than before). |
| F17 | water_three_ways' plate says "ice" whole; the cut-at-open list is empty, the test compares the plate's own text. |
| F18 | `fit_plate` takes the marked word (`l.strong`) since the marks are stripped before it: a marked word stays on one line. |
| F19 | GAME_SPEC §13: labels stand under their vessel's foot (1790), a goal on a rectangle at the rectangle (1799). |
| F20 | pictures/p1781 removed. |

## Tests
`test_secret_volume_1945.cpp`: every puzzle with a secret bench, each vessel keeping its volume picked up and carried over another with the pour panel pinned: its liquid's mL (whole or tenths) is in no drawn word and no element's label or value. Red on main (the slider's "N mL of M mL").

passes on base: puzzle labels: no vessel's plate is cut at the opening view or the whole view (Stage 1815): its loop now reads the drawn plate's text (the first of `labels`, else `label`) and its `cut_at_open` list is empty (F15, F17); on main no plate is cut at either view, so it stays green there, and what the stage mends in it is what the test reads, not what it finds.

## The benches the volume walk passes over (the Judge, request 2536)
The walk leaves a bench whose `limits.readings` is `"instruments"`, because its instruments tell the volume they read, by design: `acid_or_water`, `acid_water_base` and `four_clear_cups`. The remaining secret benches, 13 of them, are walked. The gate before this line failed three times: the 1815 label test on three bracketed formulas of `saltpetre_from_two` (mended: the brackets went, puzzle 59 stamped same), the volume walk on those three instrument benches (mended: left out, named here), and its floor of 15 benches against the 13 it reaches (mended: the floor is 10).
