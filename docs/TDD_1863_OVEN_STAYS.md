# TDD 1863: the oven stays where it stands

Main's SM1 walk (run 53114484005, Stage 1802) has steps that change at once by 78.1 on the eye in `separate` (13, 14),
`copper_cycle` (20, 21) and `yield` (21, 22): the largest of its rows, one cause.

**Cause.** "Pick up the dish and click the oven" gave `heat`, which puts a burner under a vessel where the vessel stands. So
the oven went across the bench to the dish in one frame (from x 1503 to 408 on the screen), and back in one as the dish was
taken out. Not the closer view of Stage 1669: that made the oven larger on the screen, no more.

**Now.**
- `heat` takes `"onto": true`, as `weigh` does: the vessel goes to the oven, its foot on the oven's and centred on it. The
  screen gives it for a vessel put onto an oven (Stage 557's rule: an instrument stays on its own squares). Not for a spirit burner: the flask
  went to it, and `combustion` 10 could not put the burner back on the square it had stood on (found by the gate).
- Where the vessel cannot go there (joined, drained into, no room) the burner goes under it as before (over 0.15 s, Stage 1803, which landed
  meanwhile: with it alone the oven slides across the bench to the dish and back, no longer at once).
- Taken out, the vessel leaves the oven where it stood; it cannot be set down on the oven's own squares. An oven taken from
  under a vessel that stands on those squares goes beside it.

**Not changed.** What heats what, and by how much. `heat` without `onto` is as it was, so a journal, a play and a record are too.

Walked again on main with Stage 1803: `separate` 13 and 14, SM1 holds.

**What is left to this stage.** The jump of 78.1 itself is mended on main by Stage 1803. This stage's own is that the oven does
not go to the dish at all: the dish goes to the oven.

Tests: `test_oven_stays.cpp` (the command; and by the hand at a person's pace, the dish on the oven's own squares in every frame it is in
it, which fails with the screen's `onto` taken out: the Judge, 2397), and in `test_sm1_rows.cpp` the walk of both steps of `separate`, which failed at
119.93 s by 78.06 on main's code before Stage 1803.
passes on base: separate: the oven stays on its squares as the dish is put into it and taken out (Stage 1863): Stage 1803 landed meanwhile and made the oven glide, so main changes nothing at once there; it guards that this stage's other way keeps it so.
passes on base: oven: without "onto" the oven goes under the dish where that stands, as a journal before has it (Stage 1863): it guards what must not change.
