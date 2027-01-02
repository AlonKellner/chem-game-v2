# Stage 1864: puzzle 14a, a pinch of each (the first mystery)

**Why.** The user's round 3 asks for puzzles that want open testing: "Identify the mysterious powder". Eleven are written; this is the first built (the
Judge, request 2300: three jars and three rectangles, as in 27).

**What changes.**

- The bench `pinch_of_each`, its catalogue row after "Keep the pink", design row and steps. The screen's numbers after it move up by one.
- **One rule of the lab.** A sorting goal calls a vessel "too little left" by all it holds, by mass. Before, it read its liquid only, so an emptied jar of
  powder would have counted as right. Only 27 had such a goal. A save of 27 from before keeps its cups' first amounts in mL, within 6 % of their grams.

- **One wrong thing in a rectangle for one** is told as "This does not belong here"; it was "None of these belongs here" (the Judge, request 2345).

## Where it differs from the row it was written as

| Written | Built | Why |
|---|---|---|
| one powder: salt, saltpetre, chalk or sand | three jars, three rectangles | one guess among three is won by chance one time in three, this one in six |
| sand among them | left out | it is tan since Stage 1753 and gives itself away |
| M14, a row of the mysteries' table | 14a, a section of its own | the catalogue takes a number, or a number and a letter |

A rectangle for one jar is full with one, so each is judged as its jar is put down, not all three at the third. Chance is the same, one in six.

## What the player can read

| 1 g in 20 mL, a minute stirred | Water | Look |
|---|---|---|
| table salt | 19.3 C | clear |
| saltpetre | 16.7 C | clear |
| chalk | 20.0 C | white |

Each jar holds 4 g and a million grains, and says the same words when pointed at. Its mL is not told (Stage 1424's rule for a secret bench), so density is no way in.

## Tests

`test_pinch_of_each_1864.cpp`: the three told apart and the bench solved; one of the six ways solves it; a jar under half is told and wrong; the three jars say the
same when pointed at. PZ1 plays the solution. Two counts of main's tests (`test_labelwords_1815.cpp`, `test_goal_labels_seen.cpp`) are floors now, at least 82 and 143 (the Judge, request 2344); the puzzle named in `test_puzzle_labels.cpp`
and `test_puzzle_mysteries.cpp`.

## Not covered

Nobody has played it by hand yet.

**Left for a stage of its own, by 2027-01-05** (the Judge, 2345): once a jar stands in its rectangle, "table salt" is cut to "table...", with room beside it. Two
things at one foot share the place under it, and the second, set beside the first, is counted as having found none, so the longer name is cut. The mend is the
placing's own rule and moves labels on other benches too (a funnel on its flask), so it has its own test and gate.
