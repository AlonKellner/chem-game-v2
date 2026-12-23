# TDD 915: a branch held below is said held in the queue and in its state

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23)

`tools/train.py queue` (`make land-status`) listed stage-882 as "queued", but the conductor had been holding it since 04:48: it was made on Stage 785, which was not queued. Only train.log said so, and Sep took the branch to be on its way. 839 stood the same way on 802.

| Phase | What | Test |
|---|---|---|
| 1 | hold_stacked writes the hold into the branch's state (land/stage-N.json): `train_held` ("made on Stage 785, Stage 785 not queued: make land on it", or "made on Stage N, not landed: waits for it") and `train_held_at` (when). Those that board have both cleared (held_cleared). | train self_test_915 |
| 2 | The queue's listing says it: "queued (held since 04:48: made on Stage 785, ...)". | train queue --offline, by hand |

For Watch's ledger: the fields are `train_held` and `train_held_at`, in `land/stage-N.json`.
