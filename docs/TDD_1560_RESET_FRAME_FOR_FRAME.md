# TDD 1560: a reset drawn as the bench opened, frame for frame (Stage 1560)

GAME_SPEC §13.4 (the plume bench, Stage 1162); invariant SM1. Main's own failure since Stage 779: `lab_tests.plume_bugs.2`
("reset after every tap was opened, each vessel is drawn as the bench opened"), Watch's report of 2026-12-26.

## What was found (probes, remote runs 51938960581, 51941060314, 51941061795)

- Only the vessel `stirred` was off: 0.02173 at frames 1 to 5 after the reset, 0.02 allowed; 0.005 at frame 6. The same
  by the clock's menu, by the keys, and with the hand moved off: not the hand's road, nor anything covering it.
- The reset's first 60 frames are the opening's, identical frame by frame, on main before 779 (5d0b41bb9) and after:
  no colour is left over. The upper point read the liquid's colour at frames 1 to 5 and the vortex's dip after: a stirred
  liquid starts at rest (`Item::swirl` from 0) and its stir bar spins it up, at opening and at reset alike.
- The test compared the reset's frame 1 with the opened bench's frame 60: the spin-up cost 0.012 of the 0.02 before 779;
  since 779 the settled vessel is drawn 0.008 differently (the bench stands lower), and it crossed.

## The user's answer (q1642, A)

"Compare the same frame after reset as after opening", the limit staying 0.02. The test reads the opened bench at frames
1, 30 and 120 and the reset's at the same frames. Nothing in the game changes; no record moves.

## Left for its own stage

The spin-up arrives in the lab's steps: the dip comes 0.015 in one frame at frames 6 to 7 on every stirred bench's
opening and reset. An SM1 stage of its own (the inbox, 2026-12-26), made smooth, not recorded.
