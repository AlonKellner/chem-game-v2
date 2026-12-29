# Stage 1741: puzzle help's second press, held to a first pour that leaves liquid at the doubled pace

Main's `lab_tests.puzzle_help.8` ("a second press over another cup as the first pour comes back pours into the cup under the hand", Stage 1338) failed on main from Stage 1673 (pour twice as quick). The kept-beams entries (`kept.1`, `kept.2`) failed on main from the same stage: they are Artifact's own stage, not this one.

## Cause (no loss for a player)
The test held the first pour 3 s ("wait 3") over cup C. At 1673's doubled pace 3 s pours the whole bottle: C 79.03 mL, with or without the second press, B 0. The second press had nothing to pour, so B stayed empty. The game was right; the test's premise (liquid left after 3 s) was not.

## The change (test only; no game code, no record)
- First hold 1.5 s (same part of the pour as 3 s at pace 1). Measured, bottle left after the first hold: **26.2 mL at pace 1 with 3 s (HAND_POUR_PACE temporarily 1), 0 mL at pace 2 with 3 s, 27.4 mL at pace 2 with 1.5 s**. C at the end of the play with the second press: 51.89 mL (= C alone), B 27.37 to 27.40 mL at every delay.
- Delays `{0.5, 0.8, 0.2, 0.1, 0.3, 0.6, 1}` (0.1 s to 1 s over the move to B): B at every one.
- New check at the second press's start: `layers` still holds more than 5 mL (27.4), so the test says so if a later change to the pace pours the bottle out again, not by a silent B 0.

## Why 1673's gate did not catch it
Not established. 1673's TDD names the tests it mended by failure (test_puzzle_fit_1725.cpp, test_ui's pour cases) and not this one; Watch says main's runs had not left it out. What the stage that changes a frame's rounds or the lab's pace must do: run `puzzle_help.*` and every pouring test (`make remote-check` with THOROUGH=1) before its ask.

passes on base: puzzle help: at a person's pace: a second press over another cup as the first pour comes back pours into the cup under the hand, never the one it left (Stage 1338): this stage mends main's own red test, so the case as changed passes on main's code by design; it failed first as main's: with the old 3 s hold it fails on main (C 79.03 mL, B 0, run on main since Stage 1673, and a stage branch's remote check of 1741's base). The check it adds (left > 5 mL at the second press) fails at a 3 s hold (0 mL left; measured above).
