# Stage 1744: puzzle 2's way back after too much is poured (grouped with the two debts of 1740)

## The way back, measured (Puzzle, 2026-12-29, main 850d789695)
- By lab commands: 45 mL poured into C (29.1 mL oil, 15.4 mL water), C poured back, 29 mL again, the rest into B: all three goals met.
- By hand, at a person's pace (`test_puzzle_2_way_back_1744.cpp`): the pointer still, so all 79 mL go into C; C set down, picked up, held over the first
  cup until empty; the first cup picked up again, held over C, the pointer put on the layers' line 0.6 s after the press, held to the stop: `oil_in_c` met
  (C holds 29.0 mL, no water). The pick-up's own 1.5 s is wait enough: the layers part while the cup is carried; waits of 0, 1, 2, 3 and 5 s after it all met.
- No film or drop spoils the goals. Ctrl+Z is not a way back: the undo key brings back only what the trash holds ("the trash is empty"), pour or none.
- Puzzle 3 (one_cup_short) has no way back by this: acid poured onto the water mixes for good. Not told there.

## The words
Hint 3 (`data/puzzles.json`): "If too much goes into C, pour cup C back into the cup it came from and try again." The card's step 2
(`data/tutorials/pour_apart.json`): "If too much goes into C, pour C back and try again." The explain: "Too much into C
is not the end: pour C back into the cup it came from and aim again." The explain's "Solved:" sentence lost its second colon. `docs/roadmap/PUZZLE_WALKTHROUGHS.md` step 2 reworded to the aim.

Tests: `puzzle 2: the way back by hand ...` (failed first: the three sentences; its hand part holds what already worked).
Records: none moved.

## A test mended on the way
`puzzle help: ... a second press over another cup as the first pour comes back ...` (Stage 1338) held the first pour 3 s; since the faster pour
(1673) that pours all 79 mL, leaving nothing for B, so it failed on main's data too (`lab_tests.puzzle_help.8`). The first press is now held 1 s.
The card's sentence is "pour C back and try again" (a longer one is no cause; it was not the card).
