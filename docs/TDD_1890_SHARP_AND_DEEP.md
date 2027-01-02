# Stage 1890: puzzle 54a, sharp and deep (a mystery)

**Why.** The user's round 3 asks for puzzles that want open testing. The eleven mysteries are written in `PUZZLE_WALKTHROUGHS.md`; this is "Identify the acid: strong or weak, and how much", after 54.

**What changes.** Content only: the bench `sharp_and_deep`, its catalogue row after "The chalk off the rust, no vinegar", design row, steps. The screen's numbers after it move up by one.

Four clear cups of 24.4 g, four rectangles, each judged once. A guess wins one time in 24.

| | rust (a pinch in 4 mL) | chalk (0.3 g in 4 mL) |
|---|---|---|
| strong acid, thin | goes | some left |
| strong acid, thick | goes | goes |
| vinegar, thin | lies | some left |
| vinegar, thick | lies | goes |

**A hand's pinch.** The acids were first 0.19 and 0.94 mol/kg, tested with 10 mg of rust. Tipped by hand (2027-01-02, `play.py --hand`), a press of about a second drops 0.05 to 0.1 g, and the bar cannot set less: all the
rust is under a pixel of it. 4 mL of that thin strong acid takes 26 mg, so it left rust and looked weak (24.6 mg of 50 left), and the leftovers of the right test were specks. At 1.0 and 3.3 to 3.7 mol/kg, 0.1 g of rust goes
in the thin strong acid, and more than 0.2 g and under 0.6 g of chalk tells thin from thick. A hand's pinch of chalk was 0.2 to 0.3 g, so a small one can go whole in a thin acid: hint 3 says to give each the same again. The thick strong acid stands about a pixel lower than the others at the same weight, as it is denser.

**How close it opens.** At first it opened at 2.3x, for rectangles of 8 by 7 squares, and what is left of the rust and the chalk was hard to see (the Judge, request 2425). The rectangles are 5 by 5 now, two squares apart, and the cups,
tubes and jars stand in the same 26 squares under them: it opens at 3.1x, and `test_puzzle_fit_1725.cpp` holds it at 3.0.

What it costs: in the whole view (1x, the "whole" button) three of the rectangles' plates are cut, "thin strong acid", "thick strong acid" and "thick vinegar": the widest needs some 190 pixels and the rectangles stand 140 apart
there. Apart enough for every word, 9 to 10 squares, the bench opens at 2.3x again. So the puzzle joins the list `crowded` of `test_labelwords_1815.cpp`, a ceiling, which is the Judge's to rule on. At the opening view no
plate is cut, and that stays held.

The two questions are crossed, so each test halves the four. 50 asked the first alone; 52 showed that they differ.

## Tests

`test_sharp_and_deep_1890.cpp`: the table above; one of 24 ways solves it; a cup under half is told and wrong; the four cups say the same when pointed at, whatever they hold. PZ1 plays the
solution. The counts in `test_labelwords_1815.cpp` and `test_goal_labels_seen.cpp` are floors since Stage 1864 (merged here) and stay as they stand there; both files reach this puzzle and its four goals; its name joins the lists of `test_puzzle_labels.cpp`,
`test_puzzle_mysteries.cpp` and `test_secret_walkthroughs.cpp`.

## Not covered

Played by hand from start to end once (2027-01-02, `play.py --hand`, by text, by one who knew the answers): samples of 0.7 to 5 g, pinches of 0.07 to 0.09 g of rust and 0.2 to 0.3 g of chalk, every cup more than half full after, all four placed. A secret cup's pour bar names no amount, so a player aims by the level seen; a press held at the bar's foot empties the cup, and the bench says it is spoilt. Nobody who did not know the answers has played it.

**Its gate, asked twice.** The first on the merged tip (53301861614) stopped at main's own failure, `gestures_2.1` (Stage 1954's to mend), before it built a shard. The full one runs on the branch `stage-1890-main`, the
same code (the Judge, 2027-01-02).
