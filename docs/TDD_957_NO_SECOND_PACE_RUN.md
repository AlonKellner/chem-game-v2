# Stage 957: no second pace run where the CPU is a note; a verify-played pace is played again by verify

Watch, 2026-12-23: the train at 97b5333d3 (800, 921, 923, 936) passed, but `verify_golden.isopycnic` failed once and
passed at its second try (run 51306682075), its digests the same. Its output:

- "at 100x's cap: the worst sample 26.2 lab s a CPU second (step 7), under 30.6": a runner's CPU (a macOS VM counts no
  instructions, so `work_done` is its CPU time) against the Mac's record, 272 samples of which the worst is judged;
- "!! the tutorial did not complete: step 3 (The gradient makes itself): waited 20000 s".

## Why

A runner's CPU is already not judged: every workflow sets `CHEM_PACE_CPU=off` (Stage 191), which makes the CPU's
misses notes. But `judged` (Stage 163) ran the second run for a miss of the CPU alone first, and took the note after.
The second run was `chem_tool pace`, which stops a step's wait at `WAIT_MOST_S` (20 000 lab seconds): the four longest
waits, paced from their golden play since Stage 923, never complete there, so the second run failed on its own. On the
Mac nothing of this happens: the instructions are counted and the CPU is not held where they are.

## What

- `judged(..., cpu)`: no second run where `CHEM_PACE_CPU` is `off`: it could only add a note. The steps and the
  instructions are held as ever; no limit changes.
- Where a second run is still made (the CPU held, no count: not on this Mac, not on CI), one whose first run came from
  verify's play (`--from`, Stage 399) is that play again (`chem_tool verify ID ... --pace-out`), not `chem_tool pace`.
- The self-test: the CPU short under `off` passes with a note and no second run; the second of a `--from` is verify's.

ethanol_rises, spin_a_solution and sedimentation_equilibrium (Stage 923) were open to the same. No behaviour of the lab
changes and no record moves.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | No second run under `off`; verify's play again for `--from` | done |
| 2 | Sign-off (the inbox), land PRIORITY=1 | |
