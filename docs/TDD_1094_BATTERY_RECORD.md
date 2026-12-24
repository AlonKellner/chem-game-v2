# TDD 1094: battery's pace record, as Stage 909 recorded it

Records only. No behaviour of the lab changes and no digest moves.

## What happened

Stage 909 recorded battery's pace at 633af1a0b2 (12-23 12:40), approved in inbox request 624: work_all 16.35 G instructions, 4.01 G at 100×, at 1,069 steps.

When the train merged main into 909 (15b8d88abb, kept by dfdd4f1500, "records one side's whole"), battery's entry was taken from main's side, its record from before Stage 704: 10.57 G. Main has held that stale record since 909 landed (23:02). Its pace hold has read battery 1.63× dear ever since.

## Measured: one experiment, many builds, the Mac's instruction counts, `make pace-hold ONLY=battery`

| Build | work_all |
|---|---|
| Stage 704's parent | 10.44 G |
| Stage 704 (b2816fa658, levelling) | 32.45 G (3.11×) |
| main before 909 (ffe013e5e8) | 34.68 G |
| 909 at its record (633af1a0b2) | 16.34 G |
| 909 at 7c98414480 | 16.38 G |
| 909's tip (e3b921697f) | 16.80 G |
| main now (65e0c4936, 909 in) | 17.19 G; 4.19 G at 100× |

The step count is 1,069 in every build: the cost lies in each step, not in more steps.

**Stage 704** made battery's every step dearer, in four parts (whole-run instructions):
- the invariant checks: 2.7 to 10.7 G;
- stratify: 1.3 to 6.5 G;
- equilibria: 1.5 to 4.3 G;
- the circuit: 0.8 to 3.0 G.

**Stage 909** halved that. Its record, 16.35 G, is the approved figure.

Main now stands 1.05× over it at 10× and 1.04× at 100×, within the hold's 25 % margin. That rise since 909's record is about 5 %, not looked into.

## The change

`data/pace.json` battery: 909's entry back, whole, with its `work_why`.

## For the train's owner

The record merge took main's side for an experiment whose record main never changed after the merge base (main's battery equals the base's). There, the branch's side is the one to keep. Reported to Watch for the train's owner.
