# TDD 1024: the spectrophotometer is in Supplies

A playtest (the inbox, 2026-12-23, on main 33f545248) found three cards sending the player to Storage for the
spectrophotometer, which their benches put in Supplies (a bench item without "at"; Storage is empty in standard_addition).

| Phase | What | State |
|---|---|---|
| 1 | "Pick up the spectrophotometer from Storage" -> "from Supplies" in data/tutorials/standard_addition.json, job.json, kc.json | done |
| 2 | Records: verify made again on the runners for the three (the words alone; no reading moves); their times the same words' | done |
| 3 | Sign-off | |

The details panel's "column on the right" in ten other tutorials waits on Screen's stage after 779 (the right-click bringing up
the chosen item's controls), as the inbox said: its place is written then.
