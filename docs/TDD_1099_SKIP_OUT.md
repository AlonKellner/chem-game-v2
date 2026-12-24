# TDD 1099: a train's merges skip a branch taken out of the queue since it boarded

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-24 01:50)

`train.py out` (Stage 987) takes a branch out of the queue. Where a train had already boarded the branch, the train merged it all the same and made its records. Stage 1035 then ended that train at its verdict, so its merges, records and CI run were spent for nothing. Tonight this happened twice:
- 951, taken out at 00:22, was merged into the halved train 76807bf61, made from the failed train's list.
- 830, taken out by Chem at 01:47 so that 693 could board, sat sixth in the stacked train on cebfd40d3, which boarded at 01:44 with its merges not yet begun.

| Phase | What | Test |
|---|---|---|
| 1 | train merged_train: before each branch's merge, out_since_boarded asks 1035's state (carried_out: "stopped", taken out by someone). A branch taken out since it boarded is not merged; the train is made of the rest. This holds for a first train, a stacked one, a halved one, and one made again merge by merge. A branch queued again since (state "queued") merges as ever. LAND_SKIP_OUT=0: merged as boarded, as before. | train self_test_1099 |
