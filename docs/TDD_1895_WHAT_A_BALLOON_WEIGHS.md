# Stage 1895: puzzle 62c, what a balloon weighs (a mystery)

**Why.** The user's round 3 asks for puzzles that want open testing, "Replicate this mysterious gas" among them. It was written twice, after 36 and after 62. At 36 the
player has made one gas only, so there is nothing to find out; it is built once, here, where chalk's gas and iron's are both possible (the Judge, request 2312).

**What changes.** The bench `what_a_balloon_weighs`, its catalogue row after "Only the red", design row, steps and text. The screen's numbers after it move up by one. No
line of the lab changes.

## What the scale reads

The flask (80 g) with a balloon on its mouth; the scale takes no balloon by itself, and says so. It reads what is left when the air has carried its part, as a real one does.

| The balloon on it | Reads | Its gas itself |
|---|---|---|
| empty | 81.97 g | 0 |
| full of air | 81.97 g | 0.60 g |
| full of hydrogen | 81.41 g | 0.04 g |
| full of carbon dioxide (the puzzle's) | 82.28 g | 0.92 g |

So air can be ruled out too: the full balloon is heavier than the empty one. No balloon rises by itself in the game, whatever is in it, so looking tells nothing.

## The ways

- Chalk and the acid, the balloon on: 0.33 g of carbon dioxide within a minute; the goal asks for 0.25 g.
- Iron and the acid, warmed: hydrogen. Told as "this is the other gas" from 2 mg of it in the balloon; the goal stays open.
- Chalk in before the balloon is on: the gas is gone, and that is told.
- The full balloon put on the flask and warmed, to catch some of its gas in the second: none comes over.

There is acid for one gas, so a wrong one is begun again; the first two steps take a player a few seconds.

## Dropped

"Identify the liquid", written after 42, asks the same four names by the same tests as 41 (the Judge, request 2311). The walk-throughs say why.

## Tests

`test_what_a_balloon_weighs_1895.cpp`: the scale for each of the four; the right gas solves, with room; the other is told and does not; the gas lost is told; the full balloon
gives nothing away to the second. PZ1 plays the solution. `test_puzzle_mysteries.cpp`: the full balloon, the second and the flask name no gas when pointed at.
Counts of main's tests: `test_labelwords_1815.cpp`, `test_goal_labels_seen.cpp`; the puzzle named in `test_puzzle_labels.cpp`.

## Not covered

Nobody has played it by hand yet.
