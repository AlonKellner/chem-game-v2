# TDD 1024: the spectrophotometer is in Supplies

A playtest (the inbox, 2026-12-23, on main 33f545248) found three cards sending the player to Storage for the
spectrophotometer, which their benches put in Supplies (a bench item without "at"; Storage is empty in standard_addition).

| Phase | What | State |
|---|---|---|
| 1 | "Pick up the spectrophotometer from Storage" -> "from Supplies" in data/tutorials/standard_addition.json, job.json, kc.json | done |
| 2 | Records: verify made again on the runners for the three (run 51409137586). kc's is unchanged; job's digests from step 5 and standard_addition's moved, every reading unchanged (no .readings.jsonl moved). The word is not their cause: the steps before the move are the same, and their last record (Stage 786, 08:00) predates the lab changes main took since (Stages 989, 936, 948, 945, 968's merges); their digests are main's now | done |
| 3 | Sign-off | |

The details panel's "column on the right" in ten other tutorials waits on Screen's stage after 779 (the right-click bringing up
the chosen item's controls), as the inbox said: its place is written then.
