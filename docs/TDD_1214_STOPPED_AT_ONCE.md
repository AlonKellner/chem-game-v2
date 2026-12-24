# TDD 1214: a stopped train ends its records at once

A train's records are stopped where its early run fails what no record explains (Stage 1089) or one of its branches is taken
out (Stage 1090). The stop kept only the fanned runs not yet begun from starting. A run already going went on to its end, and
the steps after it (the pace survey, the parts) began all the same.

On 2026-12-24 f214623e4 lost Stage 1177 at 15:18:27 and said that its records stop. At 15:34:05 it began a pace survey. Flow
ended that by hand at 15:43, and the lane made its next train at once: 25 minutes, with ten stages waiting. Ended by its parent's
number alone, the survey left its `chem_tool` runs going on their own, holding slots.

**Now** `records_run` (tools/land.py), which runs every records step:

- begins nothing where the train's records are stopped;
- looks for a stop four times a second while a run goes, and ends the run with everything it started: each has a process group of
  its own, asked to end and after 5 s killed.

`points_once` already puts a stopped train's tip back as it was and drops what its steps returned. It now also looks after its
build, so that a build ended by a stop is not read as one that failed. Runs outside a train are as they were.
`LAND_STOP_ENDS=0`: as before.

Self-test: `self_test_1214`, with real processes: the run and its child gone, none begun after, a train not stopped untouched.
