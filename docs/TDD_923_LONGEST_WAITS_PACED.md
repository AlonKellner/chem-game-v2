# Stage 923: the four longest waits paced

Stage 921 left four experiments with a golden record and no pace record, their reason written: `chem_tool pace` stops a
step's wait at `WAIT_MOST_S` (20 000 lab seconds), and their tutorials wait far longer. They are the longest waits in
the lab, so the very ones where a slowdown costs a player most (Watch, 2026-12-23).

## What

- Their golden runs already play them to the end: `chem_tool verify` has no such limit. With `--pace-out` (Stage 399)
  the same run takes pace's samples, and their `verify_golden` entries hold it to the record once one exists. So the
  records are taken from that run, the very run their ctest plays, on the Mac (`LOCAL=only REASON='records'`):

  | Experiment | Lab time | Samples | Steps |
  |---|---|---|---|
  | `ethanol_rises` | 864 398 s (ten days) | 272 | 16 359 |
  | `isopycnic` | 259 416 s | 88 | 5 356 |
  | `sedimentation_equilibrium` | 172 942 s (two days) | 56 | 3 372 |
  | `spin_a_solution` | 345 840 s | 114 | 6 888 |

  Every digest held (`strict: ok`). Their reasons leave `data/pace.json`'s `"unpaced"`, now empty.
- `tools/check_pace.py --update` (and `--record`) kept only `about`, `rules` and `experiments`: it dropped Stage 921's
  `"unpaced"`. It is kept now, less the experiments just recorded.
- `WAIT_MOST_S` is not raised: `chem_tool pace` is the survey's tool and these four would take its runs from seconds
  to minutes each; nothing holds pace through it where a verify run gives the same samples.

Where they are held (the inbox, q581): the instruction counts are the Mac's record and are compared only where macOS
counts them (`lab/work.hpp`), on this Mac; on GitHub's Linux runners (`CHEM_PACE_CPU=off`, Stage 191) only the steps
are held, which are the run's own and the same on every machine. The records were taken on the Mac.

No behaviour of the lab changes; no golden record moves.

## Checks

- `pace_covered`: every one of 100 golden records paced (none unpaced).
- A fresh `verify sedimentation_equilibrium --pace-out` held to its new record by `check_pace.py --from`.
- `check_pace.py --self-test`.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The four recorded from their golden runs; `--update` keeps `"unpaced"` | done |
| 2 | Sign-off (the inbox, request 581) | done |
| 3 | Land PRIORITY=1 (after 921) | |
