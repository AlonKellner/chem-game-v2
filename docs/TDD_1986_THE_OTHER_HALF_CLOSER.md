# Stage 1986: the other half, its rectangles closer

**Why.** The Judge (request 2432): "The other half" (Stage 1889) was to get what Stage 1949 gave "A pinch of each" and "Sooner or later", once it had landed. It landed with Stage 1890.

**What changes**, data only:

| | before | now |
|---|---|---|
| a rectangle | 8 by 7 | 6 by 6 |
| from one to the next | 10 squares | 7 |
| the cups | 5 apart | 4 |
| the row of cups, tubes and bottles | row 23 | row 15 |
| the bench opens at | 2.46x | 2.84x |

No goal, amount, hint or explanation changes. In the shipped solution only where a cup is put down moves.

**Why one row between.** The six tubes stay under the rectangles when the cups have gone up. With no row between, the middle and the right cup's "a salt in water" had no place under the rectangle's name (the rule of Stage
1909) and went aside. Two rows pass too, and open at 2.64x.

**Why higher.** With the whole room in view "table salt" and "dye, blue in base" were cut, as on most benches that stand at the foot of the room (Stage 1949). Two squares up they still were; four up none is.

## Tests

- `test_label_pairs_1909.cpp`: its two cases hold this puzzle too: the three cups carried to their rectangles by the mouse, every name whole, each rectangle's name with its cup's under it.
- `test_puzzle_fit_1725.cpp`: the puzzle has a floor, 2.8; it had none.
- `test_other_half_1889.cpp`: a cup is put in the middle of its rectangle, on its foot, whatever the rectangle's size. PZ1 plays the solution.

## Not covered

With the whole room in view and the cups in their rectangles not all three cups' own labels are shown, so the puzzle is held to its names at the opening view alone, as "Sooner or later" is.
No person has played it with the new places.
