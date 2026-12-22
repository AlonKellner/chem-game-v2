# TDD 778: the slots, fair to the big runs

Tooling only: no behaviour of the lab and no record moves.

## Why (the inbox, 2026-12-22 17:31)

At 17:31, 4 of the 10 slots were free while ten runs waited 6 to 10 minutes. Five of the waiting runs asked 6 slots
each (verify-record 601 s, pace-hold 514 s and 373 s, chem-tool 368 s, core 338 s). Smaller runs kept slipping in
ahead of them (Stage 283's backfill).

Before, over the 6 hours to 17:40 (`slots/history.jsonl`; runs that started, not LOCAL ones):

| Runs | Number | Median wait | 90th percentile | Longest |
|---|---|---|---|---|
| Asking 6 slots or more | 112 | 101 s | 283 s | 394 s |
| Asking fewer | 583 | 0 s | 178 s | 420 s |

In the same 6 hours, 396 runs were refused (rc 75).

| Phase | What | Test |
|---|---|---|
| 1 | A run queued past `SLOTS_STARVE_S` (120 s) is backfilled past by none: smaller runs wait behind it. The places beside the slots (Stage 541) are not touched. | `self_test_778` (`starved`) |
| 2 | A run that can be held to fewer slots takes `SLOTS_SHARE` slots at most (half: 5 of 10), so two big runs go at once. A run can be held to fewer when its `-j`/`--jobs` can be cut, or when it reads `SLOTS_HELD` (check_pace.py, gate_cache.py). | `self_test_778` (`shared`); the cases before it run at the whole width |
