# Stage 1826: a cut plate in lines before it is cut (labellayout)

Request (Judge, 2027-01-01): the ten plates cut at a puzzle's opening view, the two dyes of "Two questions, one answer" first; stagger before any cut.

**Finding.** The dye plate of two_dyes (330 px) never fits: its only free x-range at the opening view is 84 px wide (the "never under another vessel's middle" rule and the bodies to its left block every tier), and cutting it did nothing because the cut took a quarter off the *room* (wider than the plate), not off the plate. The second dye's plate was cut instead.

**Change** (`ui_labels.cpp`). `fit_plate` sets a plate that does not fit its room in two, three, then four lines of whole words (`wrap_plate`); `l.h` grows by `LINE` (19 px) per extra line and the drawing paints each line. A cut takes its quarter off `min(room, plate width)`. Plates that fit are unchanged.

**Result.** Opening view: 2 plates cut, of 10 (two_dyes' second dye, water_three_ways' ice: Year1's 1816). Whole view: 55 puzzles, of 59. `test_labelwords_1815.cpp`: `cut_at_open` and `crowded` trimmed (a ceiling each; places for the Judge: the two set lines). New case `(Stage 1826)` reads the words of four plates in the drawn texts.

Not done: the second dye (its plate still reads "second..."), and the whole view (plates keep their size while vessels draw small).
