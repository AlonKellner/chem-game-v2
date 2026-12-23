# TDD 848: two game lanes

Tooling only: no behaviour of the lab and no record moves.

## Why (the inbox for the user, 2026-12-22 23:50)

774 set one lane a kind, on the inbox's reading of the user's question about fewer parallel CI runs. The user's rule is productive efficiency first.

The commit tier's first game train, f76fcb28d, took 93 runner-minutes for 10 stages, about 9 a stage. Before, a stage took 40 to 68: 188 for 3 stages and 240 for 6, in full. Two commit-tier trains now cost less than one full train did.

The inbox's conditions:
- a commit-tier game train measured;
- the runner queue's p90 not growing over half an hour after the tooling trains' fix (845).

Flow lands this stage once both hold. If runner waits pass the Mac's, LAND_LANES=1 goes back.

| Phase | What | Test |
|---|---|---|
| 1 | LAND_LANES defaults to 2 | self_test_774 |
| 2 | The second game lane takes a train of the branches apart from the first lane's train (765's test), up to LAND_TRAIN_MOST, where it took the oldest alone. Not known apart: the oldest alone, as before. LAND_SECOND_BATCH=0 restores the old behaviour. | the conductor's lanes test (504 and 505 beside, one train) |
