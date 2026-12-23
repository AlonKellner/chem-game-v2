# TDD 1056: a branch left out of a train on golden records boards again with them made before CI

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow's measure, 2026-12-23; inbox q901: (b), step 1)

Records and pace rounds took about 8 of the game lanes' 12.8 lane-hours today. One of them: 827 was left out of a train on golden records, queued again at the same tip, and failed the same goldens in the next train (1c1f). That cost 49 minutes of the second game lane.

| Phase | What | Test |
|---|---|---|
| 1 | train settle: a culprit left out on golden records alone (moved_ids of its failures) keeps their ids for its tip, in its state's train_records. | train self-test |
| 2 | boarded_records (Stage 1036): queued again at that same tip, those ids are marked at its merge and made on the train's tip before CI. At another tip, not (it was fixed). LAND_RECORDS_LEFT_KEEP=0: not kept. | train self_test_1036 |

Step 2, apart: the digest share of the trains' Mac remaking, measured, then moved to the runners (Stage 801).
