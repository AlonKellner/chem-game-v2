# Stage 1701: puzzle 2a's words ask for the gear (the user's note 3, 2026-12-27)

**Why:** "'Carry safely' doesn't ask or require me to put on my safety gear." What the goals require is the **gloves** alone: every goal asks
the four bars at least 0.99 (Stage 1645), judged by the lowest each has been since the bench opened, a loss that does not heal (Stage 1644:
`docs/TDD_1644_THE_WORST_BAR.md`), and a bare hand on the hot beaker fails (`test_puzzle_2a.cpp`, Stages 1644 and 1645). The eyes' and the
body's bars take no harm on this bench (lab_safety.cpp: a harm of 0: the game has no splash or spill harm yet, so the open beaker of acid reaches neither), and the
puzzle is solved with gloves only (`test_puzzle_2a.cpp`): **for the goggles and the coat the user's note still holds, and this stage does not
change it**; they become required by the next stage, a goal quantity for the gear worn through a hazardous hold (the pH and heat hazards, Judge's design); a splash or spill harm (Mishap's) and puzzle 70 come on their own track and do not hold it.
What was missing for the gloves, and is mended here, is the asking: the summary said "let no bar fall", the second hint said "the gear for each
part of you that a beaker could hurt" without saying which piece guards which part or where the gear is.

**What changed (words only; the bench, the goals and PZ1's solution are as they were):**
- the summary: "Put each beaker on its marked place, with your gear on: no bar may fall on the way.";
- the second hint says where the gear is (four small icons at the top of the screen, left of the clock, each beside its bar: the game draws no
  hook), names each piece against its bar, says the hot beaker reaches the hands, and to put on a part's guard before picking up a beaker that could hurt it;
- the third hint and the explanation say what the goals read: all four bars at the lowest each has been since the bench opened, so once any
  bar has fallen all three goals are lost for good, even healed (Stage 1644); open the puzzle again to try again.

**Tests:** `test_puzzle_2a_texts_1701.cpp` reads the catalogue's words: the summary says the gear, the second hint names each piece
against its bar, the third says "since the bench opened" and "does not come back", the explanation "at its lowest". No behaviour moves.

**Left out:** the asking is in the list's summary and the hints only; nothing on the open bench asks for the gear until the second hint is opened (the strip's goal names are as they were, "the acid on B"); the goals' drawn names are as they were ("the acid on B"); the strip does not say "no bar lowered" (a name change would
move the tests that read them).

**Meets the "ask" half of note 3 and not the "require" half** (Judge, 2026-12-28): note 3 stays open until all the gear is required, in the next stage (a goal quantity for the gear worn through a hazardous hold).

**Records:** none.
