# Stage 1829: "Blue, yellow, blue" asks its order

The Judge, request 2225: puzzle 43 is brought to its written form, "make this cup blue, then yellow, then blue again", by a general field of a goal.
Stage 1823 had tried it with limits on the chloride; acid poured first then lost the puzzle for good, and he refused that: puzzles forgive.

## What it does

- A goal may say `"after"`, a kept goal listed before it (GAME_SPEC §13.5 "A goal in its turn"). Until that one has been reached, this one is
  neither met nor nearer.
- Puzzle 43: "first blue" (kept), "then yellow" (kept, after the blue), "then blue again" (after the yellow). Blue is at least 90 % of the dye in its
  blue form, yellow at most 10 %. No chloride is asked and nothing spoils the bench.
- The card of a goal whose turn has not come says "after: first blue".

## Tests

`test_goal_in_turn_1829.cpp`, five cases: the order; what is forgiven (acid first, a drop that does not turn it, soda twice); saved and loaded between
two stages; what is refused; the card. Main's case of puzzle 43 (`test_puzzles_1305.cpp`) and its solution are as they were: acid first, then soda,
acid, soda solves it still.
Changed line of a main test: `test_goal_labels_seen.cpp` counts the goals of every puzzle, 139 for 137, this puzzle's two more.
