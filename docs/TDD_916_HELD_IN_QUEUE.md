# TDD 916: the ledger lists a branch held in the queue

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 06:05)

Stage 882, signed and queued, is made on Stage 785, signed 8.6 h before and not queued. The conductor held 882 from 04:48 and said so
in its log alone; the queue's list said "queued", and Sep took both for on their way. Stage 915 (Flow) writes the hold in the
branch's file (`train_held`, `train_held_at`); this stage reads it.

| Phase | What | Test |
|---|---|---|
| 1 | `held_in_queue`: held for half an hour (`HELD_S`) for a stage "not queued"; the branch's owner's | errors_self_test: 882's case; not ten minutes, not one that only waits for a queued stage to land, not one out of the queue, not one not held |

Before Stage 915 is on main no file has the field, and nothing is listed.
