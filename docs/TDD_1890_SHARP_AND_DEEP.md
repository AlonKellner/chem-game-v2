# Stage 1890: puzzle 54a, sharp and deep (a mystery)

**Why.** The user's round 3 asks for puzzles that want open testing. The eleven mysteries are written in `PUZZLE_WALKTHROUGHS.md`; this is "Identify the acid: strong or weak, and how much", after 54.

**What changes.** Content only: the bench `sharp_and_deep`, its catalogue row after "The chalk off the rust, no vinegar", design row, steps. The screen's numbers after it move up by one.

Four clear cups of 24.4 g, four rectangles, each judged once. A guess wins one time in 24.

| | rust (10 mg in 4 mL) | chalk (0.1 g in 4 mL) |
|---|---|---|
| strong acid, thin | goes | some left |
| strong acid, thick | goes | goes |
| vinegar, thin | lies | some left |
| vinegar, thick | lies | goes |

The two questions are crossed, so each test halves the four. 50 asked the first alone; 52 showed that they differ.

## Tests

`test_sharp_and_deep_1890.cpp`: the table above; one of 24 ways solves it; a cup under half is told and wrong; the four cups say the same when pointed at, whatever they hold. PZ1 plays the
solution. Counts of main's tests go up by this puzzle and become floors (the Judge, 2027-01-02: stages that add puzzles stop each other no more): `test_labelwords_1815.cpp` 80 to at least 81, `test_goal_labels_seen.cpp` 139 to at least 143 goals; its name joins the lists of `test_puzzle_labels.cpp`,
`test_puzzle_mysteries.cpp` and `test_secret_walkthroughs.cpp`.

## Not covered

Nobody has played it by hand yet.
