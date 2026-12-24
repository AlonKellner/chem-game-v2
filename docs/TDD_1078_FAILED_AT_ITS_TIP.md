# TDD 1078: a train's failure takes a branch out only at the tip that rode

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 22:02)

1074 rode train 99eb60a96 at ac61dee1e and failed there by its own fault. It was mended and queued again at d570f7d45 (21:59:22), and boarded ec510706f (21:59:37). At 22:00:35 the old train's verdict, "stage-1074: failed alone: out of the queue", took the new tip out with it. Watch queued it again by hand.

| Phase | What | Test |
|---|---|---|
| 1 | train failed_out: a branch a failed train carried leaves the queue only where it is queued at the tip that rode. One queued again at another tip meanwhile is left in, and said in the log, as the ledger does (Stage 1058). Used where a train of one fails alone, and where a culprit is found; there the rest are made a train again as before. LAND_FAILED_TIP=0: out whatever its tip, as before. | train self_test_1078 |
