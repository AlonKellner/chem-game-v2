# TDD 1181: the four longest waits held daily

Watch (2026-12-24): Stage 923 took the pace records of ethanol_rises, isopycnic, sedimentation_equilibrium and
spin_a_solution from `chem_tool verify --pace-out`, because `chem_tool pace` ends a step's wait at `WAIT_MOST_S`
(20,000 s, `native/hosts/headless/pace.cpp`) and their tutorials wait far longer. A hold plays `pace`, so it never saw
them complete, and passed over them: their instructions, counted on this Mac alone, were held by nothing. Flow and
Watch agreed where they belong: with the long experiments, once a day on main (`tools/pace_daily.py`), not in each
land's hold (about 20 CPU-minutes between them; some 40 lands a day).

## Measured first (main of 2026-12-24 06:18, `verify NAME --pace-out` against `data/pace.json`)

| Experiment | work_most | work_all | steps |
|---|---|---|---|
| ethanol_rises | 1.067 | 1.059 | 16,359 of 16,359 |
| isopycnic | 1.085 | 1.085 | 5,356 of 5,356 |
| sedimentation_equilibrium | 1.030 | 1.044 | 3,372 of 3,372 |
| spin_a_solution | 1.079 | 1.074 | 6,888 of 6,888 |

All within the 25 % margin; no record made again.

## The change (`tools/check_pace.py`)

- `WAITS_LONGEST`, the four: `longs` (what `--hold long` plays, pace_daily's) takes them; `shorts` (a land's hold) leaves
  them out.
- `played` plays each of them by `verify NAME --modes strict --pace-out FILE` (the strict run takes pace's samples,
  Stage 399; the person and free runs, two thirds of the CPU, are not played) and reads its JSON from the file.
- `import time`: Stage 1159's `played` timed each run with `time.time()` and the file did not import it, so every hold
  failed with a NameError on main (told to Flow and Watch). The self-test now plays `played` itself, with a tool that
  answers as verify and as pace, which would have caught it.

## Checks

`python3 -I tools/check_pace.py --self-test` (`self_test_1181`: the long ones and the short ones; verify's strict run
asked for a longest wait, pace for the rest, each read from where it writes).
