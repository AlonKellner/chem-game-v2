# Stage 1916: puzzle 69a, sooner or later (a mystery)

**Why.** "Identify the metal" is one of the mysteries written after the user's round 3. As written it repeats 65, 67 and 68. Built here with something new: WHEN a metal's
white comes, read by a dye and named by the table of metals (the Judge, request 2385, A).

**What changes.** The bench `sooner_or_later`, its catalogue row after "The base that cannot go too far", design row, steps and text; the mystery's row leaves the
written table. The screen's numbers after it move up by one. No line of the lab changes.

## The bench

Three cups of 20.47 g, clear and yellow: 1 mmol of zinc, magnesium or aluminium with 1 umol of the first dye. 40 mL of 0.4 M caustic soda, 40 mL of 0.4 M acid. Three
rectangles, each judged once. The dyes' and the metals' tables are given; no pH meter.

| Soda | zinc | magnesium | aluminium |
|---|---|---|---|
| none | pH 3.8, yellow | pH 3.7, yellow | pH 3.6, yellow |
| 0.5 mL | pH 6.8, white, green | pH 9.5, white, blue | pH 4.6, white, yellow |
| 4.5 mL | pH 7.3, white, green | pH 10.0, white, blue | pH 4.7, white, yellow |
| 13 mL | white, blue | white, blue | clear, blue |

**Why so little dye.** With 3 umol, as first tried, the three colours part but the white hardly shows: a cloudy cup only looks darker. With 1 umol the cups turn milky green,
milky blue and milky yellow, and a clear blue stands apart from a cloudy one.

**Why a trace of acid in two cups.** Aluminium makes its own water sour, pH 3.6; the other two would begin near 5.4.

## Tests

`test_sooner_or_later_1916.cpp`: each cup names its own metal at every half millilitre from 0.5 to 4.5, and the cups in their rectangles solve it; acid brings each back to
clear and yellow, twice over; 13 mL at once parts the aluminium only; one of the six ways solves it; the soda gone with a cup that had none is told; no cup smells of anything over its mouth (a gram of acetone put in one does); the three begin alike in
grams, in mL to a tenth, in the dye's colour and in every word said when pointed at. PZ1 plays the solution. The puzzle is named in `test_puzzle_mysteries.cpp`,
`test_puzzle_labels.cpp`, `test_puzzle_tools.cpp` and `test_secret_log.cpp`.

## Not covered

Nobody has played it by hand yet. Who cannot tell green from yellow has only the three shades to go by: no word on the screen names a secret cup's colour.
