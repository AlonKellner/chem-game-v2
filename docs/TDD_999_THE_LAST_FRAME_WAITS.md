# TDD 999: the threaded lab is compared once the kept time has run

A test's fix: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23)

`lab_tests.threaded.13` (Stage 586) failed, then passed when run again, on two trains: c46776d0c (12-22 22:37) and 69a6cbcf8
(12-23 17:05, 120 steps against 121). It compares a screen whose frames wait for nothing with a plain one right after the last
frame. A frame gives its time to the batch still running; where the batch has run its last step and is making its views
(`step_batch`), that time is no longer read by it and `finish_batch` leaves it owed to the next frame. In play the next frame
runs it, so no time is lost. In the test there was no next frame, and on a slow runner a step was still owed.

| Phase | What | Test |
|---|---|---|
| 1 | The last of the 240 frames waits (`set_unwaited(false)`), so what was owed is run before the comparison; ticks, steps and digest are compared exactly, as before | `threaded: a frame that finds its steps still running ...` |

## Proof

With 20 ms of sleep put between the last step and the views (not kept): the old test fails on its three comparisons (113 steps
against 121), the new one passes. Without it all 13 threaded tests pass.
