# TDD 810: alum's pace parts made again from its points

A record alone; no behaviour of the lab moves.

## Why (2026-12-22)

Stage 670 made alum's golden record again, and with it its points (`bench/verify/alum.points.jsonl`), not its parts' pace
(`data/pace.json`), which says the points they were played from. `verify_golden.alum.0` to `.3` refuse the pair, so from 19:41
UTC every full gate on main failed on them: main's own (run 51152136851) and the train of 787 and 713 (51153250624, 197
runner-minutes).

| Phase | What | Test |
|---|---|---|
| 1 | `tools/check_pace.py --make-parts` for alum on main's build | `verify_golden.alum.0` to `.3` |

Left: a check of the two files against each other, which needs no play and would have failed in 670's own gate (a stage of its
own: it changes CMake).

## Measured

The points moved, so the parts are cut elsewhere. Steps, before to now (the whole's row, 20041, is not touched):

| Part | Steps | At 100x | CPU work (instructions) |
|---|---|---|---|
| 0 | 5444 to 5684 (+4.4 %) | 1530 to 1592 (+4.1 %) | -12.8 % |
| 1 | 3960 to 3540 (-10.6 %) | 772 to 690 (-10.6 %) | -19.5 % |
| 2 | 3960 to 3481 (-12.1 %) | 645 to 558 (-13.5 %) | -19.3 % |
| 3 | 6540 to 7171 (+9.6 %) | 1600 to 1627 (+1.7 %) | -2.2 % |
| all | 19904 to 19876 (-0.1 %) | 4547 to 4467 (-1.8 %) | |
