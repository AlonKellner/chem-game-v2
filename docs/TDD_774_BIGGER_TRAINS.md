# TDD 774: bigger trains, one lane a kind

Tooling only: no behaviour of the lab and no record moves.

## Why (the inbox for the user, 2026-12-22: merge CI runs, fewer parallel ones)

The repository is public, so its runner-minutes cost nothing. The cap is about 40 jobs at once, and every train pays
its own setup and its own full gate.

Numbers on 12-22 (`train.log`, `train_costs.jsonl`):

- 79 trains were made. 57 of them carried one branch.
  - Priority 1 rode apart (Stage 371).
  - Each second lane took one branch alone (Stage 743).
- CI's verdicts:
  - Trains of one branch: 35 passed and 4 failed.
  - Trains of several branches: 13 passed, 1 failed and 1 timed out.
  - So about 9% of trains fail. Of those that carried several branches whose own gates had passed, 1 in 14 failed.
- 50 lands in 17.5 hours, about 3 an hour (3.9 an hour from 11:00 to 17:00).
- Train CI used 5,404 runner-minutes: 108 a land. From 13:00 to 17:00 it was 2,209 for 12 lands, 184 a land.

| Phase | What | Test |
|---|---|---|
| 1 | `lane()` takes every boarded branch, highest priority first (the queue's order within one priority), up to `LAND_TRAIN_MOST` (6). A failure is searched for its culprit, then halved, as before. `LAND_BATCH=0`: the highest priority alone. | `self_test_774` |
| 2 | One lane a kind (`LAND_LANES` defaults to 1, was 2): a second lane's train split the 40 runners for one branch. `LAND_LANES=2`: as Stage 743. | `self_test_774`; the earlier cases run with the old values, as written |

Stacked trains (Stage 309) stay: a train made on top of a running one carries what boarded since.
