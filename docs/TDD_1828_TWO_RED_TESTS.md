# TDD 1828: two tests that Stage 1823 turned red

Found by Watch on main at e054327b4 (run 53180533672). Stage 1823's gate had left both out for time.

1. `secret_log.2`. Stage 1823 gave "Four salts" (58) `products_hidden`: what forms is kept, what is used up may be named. It
   is the first shipped puzzle with that alone, and the test wanted every puzzle of its list to be secret. The puzzle stays in
   the list, and the test has a branch for its kind: the log's row says what the reaction takes, "?" for what it makes, and
   its heat; nothing of what it makes is said or drawn; the puzzle done, the row is told whole. The count of rows is held as
   before. Checked by hand: with the row logged as hiding nothing, the branch fails.
2. `goal_labels_seen.3`. Stage 1823 set a pipette at [32, 11] on "Four clear cups" (41). With the Supplies open, its label
   pushed the acid jug's plate 146 px and its goal label 171 px off the jug. The pipette stands at [33, 23], beside the
   ice bath. (First at [31, 23], where it stood on the squares the walk-through puts a pan down on: `puzzles_1528.3`, found by the train.) No label code changes. (At [33, 10] the labels were right too, but the bench opened smaller, at 2.09x under its
   floor of 2.2x: `puzzle_fit_1725.2`, found by the gate.)

From now on a stage of puzzle data runs these whole, by name, before its ask, whatever its gate left out: `secret_log`,
`puzzles_1528` (41), `goal_labels_seen`, `puzzle_fit`, `labelwords`, `puzzle_solutions` (the Judge, 2027-01-01).

passes on base: secret log: at a person's pace: on each puzzle that hides anything, the reactions tab names nothing of a reaction run there until the puzzle is done, then names it whole (Stage 1514): what was wrong on main was this test, which wanted every puzzle of its list to be secret; the game keeps what forms in "Four salts" there as here, and main's own text of the case is red on main (run 53180533672).
