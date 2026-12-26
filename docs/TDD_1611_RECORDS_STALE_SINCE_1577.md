# Stage 1611: the records of main made again (28, stale since Stage 1577)

Requests: Chem and the Inbox (Speed's Stage 1600 found them; 2026-12-26). No code, no data: the records only.

## What was found

Main's own code, with no change, no longer matched 28 of its records (`bench/verify/ID.jsonl`, `ID.readings.jsonl`). Measured on
the runners, three ways:

- Stage 1600's tree and main's own 3012e0e76 (scratch tree, no change) made every record: 208 of 210 files came out the same on both;
  `boiling_point`, `entropy` and `quota` alone on main moved 21.2, 3.38 and 2,942 resolutions: the stale ones are main's.
- The A/B of Stage 1577's merge (cfb6e1fcbd) against its first parent (cfb6e1fcbd^1), `make verify-record ID=quota`, each held to
  the record file as it stood at that commit: on the parent quota moves 0 resolutions (clean); on the merge it moves 37.7
  (the settling of Stage 1577's rule, `SAME_KELVIN`, read after Stage 1393 made the records at 11:04). It is 1577's.
- This stage: every record made again on the runners from main's tip 6549c0480 (`make verify-record`).

## The records made again (28; extraction's and triiodide's are Stage 1600's)

Largest reading move against its instrument's resolution, per experiment:

Beyond their resolution (six, all conductivity in uS/cm, resolution 0.005 on values of 1e4 to 6e5; for `make approvals`):
quota 2,942 (14 uS/cm on 347,846 uS/cm, relative 4e-5; 439 readings), iodine_clock 1,170 (5.8 uS/cm on 10,662; 380),
rate 143 (73), boiling_point 21.2 (38), crystal_violet 11.3 (35), entropy 3.38 (314).

Within their resolution (made again): copper_cycle 0.932, demo 0.298, heating_curve 0.034, combustion_ideal 0.023,
mixtures 0.017, oxygen_chlorate 0.0049, combustion 0.0041, spin_law 0.0011, manometer 0.0010, dumas 5.3e-4,
vacuum 3.7e-4, lechatelier 1.5e-5, neutralisation 3.2e-6, vapour 1.8e-9, tap 2.2e-11, partial_molar_volume 8e-13.

The digest only, no reading moved: yield, standard_addition, soap, job, batch_settling, ammine.

Nothing else moves: no code, no data, no points file, no pace or times entry.
