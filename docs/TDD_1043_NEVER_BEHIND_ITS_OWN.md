# TDD 1043: a branch is never behind one made on it; a held behind is said

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 19:18)

827 (priority 1, its gate passed) was passed over at 18:59 and 19:18. At its queuing, Stage 859 put it behind 880, whose old tip its new tip conflicted with. But 880 is made on 827, so Stage 687 holds 880 until 827 lands. Each waited for the other for ever. Nothing said so: Watch found it only by reading queue.json.

| Phase | What | Test |
|---|---|---|
| 1 | train behind_looked_at (each round): a branch is never behind one made on it, however far (made_on: its stage among the other's Unreleased entries, Stage 796's under_of). Dropped from its "behind" and said. LAND_BEHIND_ON=0: kept, as before. | train self_test_1043 |
| 2 | train behind_said: a branch held behind another still queued is said once a tip, "!! stage-N: behind stage-M, which it conflicts with in FILES", in the log and in its state's train_held (land-status), as Stage 687's holds are. | train self_test_1043 |
