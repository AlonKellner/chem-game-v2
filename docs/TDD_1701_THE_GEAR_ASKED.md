# Stage 1701: puzzle 2a's words ask for the gear (the user's note 3, 2026-12-27)

**Why:** "'Carry safely' doesn't ask or require me to put on my safety gear." The goals already require it: every goal asks the four
bars at least 0.99 (Stage 1645), judged by the lowest the bar has been since the bench opened, a loss that does not heal (Stage 1644:
`docs/TDD_1644_THE_WORST_BAR.md`), and a bare hand on the hot beaker fails (`test_puzzle_2a.cpp`, Stages 1644 and 1645). What was
missing is the asking: the summary said "let no bar fall", the second hint said "the gear for each part of you that a beaker could hurt"
without saying which piece guards which part.

**What changed (words only; the bench, the goals and PZ1's solution are as they were):**
- the summary: "Put each beaker on its marked place, with your gear on: no bar may fall on the way.";
- the second hint names each piece against its bar (goggles for the eyes, the lab coat for the body, gloves for the hands, the gas
  mask for the lungs) and says to put on a part's guard before picking up a beaker that could hurt it;
- the third hint and the explanation say what the goals read: each bar at the lowest it has been since the bench opened, so a fallen bar
  loses the goals that name it for good, even healed (Stage 1644).

**Tests:** `test_puzzle_2a_texts_1701.cpp` reads the catalogue's words: the summary says the gear, the second hint names each piece
against its bar, the third says "since the bench opened" and "does not come back", the explanation "at its lowest". No behaviour moves.

**Left out:** the goals' drawn names are as they were ("the acid on B"); the strip does not say "no bar lowered" (a name change would
move the tests that read them).

**Records:** none.
