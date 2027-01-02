# Stage 1949: the rectangles stand close under what goes in them

**Why.** The Judge (request 2432), of "A pinch of each" and "Sooner or later": the rectangles stood nine squares apart, far wider than the jars that go in them, so the
bench was wide and opened small. "The other half" (Stage 1889) is to follow when it has landed.

**What changes**, data only:

| | before | now |
|---|---|---|
| a rectangle | 8 by 7 | 6 by 6 |
| from one to the next | 9 squares | 7 |
| the cups, the jars | 5 or 6 apart | 4 |
| the whole bench of "Sooner or later" | its cups in row 23 | in row 18 |

No goal, amount, hint or explanation changes. In the shipped solutions only where a thing is put down moves.

**Why higher.** With the whole room in view the plates keep their size, and a bench at the foot of the room has one row of room for them: the rectangles' names came down into it
and "caustic soda" was cut (Stage 1815's rule), at every spacing tried. Five squares up there is a second row, and no plate is cut; four and six do as well.

**Why six wide.** Five was tried. A jar is two squares wide, so it cannot stand in the middle of five; its name then left its rectangle's column, and the rule of
Stage 1909 (each reads down alike: the rectangle's name, then its jar's) failed.

## Tests

- `test_label_pairs_1909.cpp`: its two cases, written for "A pinch of each", hold both puzzles now. The places are read from the bench and not written in the test.
  "Sooner or later" is held to them at the opening view alone: with the whole room in view its names are whole now,
  and whether each pair reads down alike there as well is not tested.
- `test_puzzle_fit_1725.cpp`: both puzzles have a floor, 3.0; they had none.
- `test_pinch_of_each_1864.cpp`, `test_sooner_or_later_1916.cpp`: a thing is put in the middle of its rectangle, on its foot, whatever the rectangle's size.
