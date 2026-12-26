# Stage 1611: the records of main made again (28 that no longer matched main's code)

Requests: Chem and the Inbox (Speed's Stage 1600 found them; 2026-12-26). No code, no data: the records only.

## What was found

Main's own code, with no change, no longer matched 28 of its records (`bench/verify/ID.jsonl`, `ID.readings.jsonl`). Measured on
the runners:

- Stage 1600's tree and main's own 3012e0e76 (scratch tree, no change) made every record: 208 of 210 files came out the same on
  both; the 28 stale ones are main's own (`boiling_point`, `entropy`, `quota` made alone on main moved the same).
- The A/B of Stage 1577's merge (cfb6e1fcbd) against its first parent (cfb6e1fcbd^1), `make verify-record ID=quota`, each held to
  the record file as it stood at that commit: on the parent quota's record is the code's (nothing moves); on the merge it moves.
  The merge changed the settling (Stage 1577's rule, `SAME_KELVIN`), after Stage 1393 made these records at 11:04.
  Measured for quota only. The other 27 are in the same span (main's records and code since Stage 1577), probably
  the same cause, but not measured one by one across that merge.
- This stage: every record made again on the runners from main's tip 6549c0480 (`make verify-record`), the 28 listed here
  (extraction's and triiodide's are Stage 1600's).

## Every record within its resolution

Each reading's move is read as `chem_tool` reads it (`resolutions_between`, `native/game/src/record.cpp`): a reading marked
relative (conductivities, `[value, 0.005, true]`) has the larger of its two values times its resolution as its resolution,
an absolute one its own. By that, the largest move of each experiment, in resolutions (the reading named; none beyond 1):

iodine_clock 0.279 (c2 celsius, step 14), quota 0.259 (funnel celsius, step 15), heating_curve 0.034 (ice water l g, step 13),
mixtures 0.017 (bath water l g, step 12), rate 0.006 (hot celsius), oxygen_chlorate 0.0049 (crucible celsius),
boiling_point 0.0043 (solution water l g), crystal_violet 0.0040 (c1 celsius), spin_law 0.0011 (a celsius), manometer 0.0010
(flask celsius), dumas 9e-4 (flask uS/cm), vacuum 3.7e-4 (flask water l g), combustion 2.8e-4 (flask celsius),
combustion_ideal 2.5e-4 (the report's share), demo 2e-5, entropy 1.9e-5, copper_cycle 1.8e-5, lechatelier 3e-9,
vapour 2e-9, neutralisation 7e-11, tap 3e-11, partial_molar_volume 3e-12. The digest only, no reading moved: yield,
standard_addition, soap, job, batch_settling, ammine.

None is beyond its resolution: nothing for `make approvals`. (Speed's first lists read a conductivity's 0.005 as
absolute uS/cm and named six conductivities beyond their resolution: that was wrong, and is withdrawn.)

Nothing else moves: no code, no data, no points file, no pace or times entry.
