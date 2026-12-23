# TDD 887: a train CI passed, made again on a moved main, keeps its set

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 03:20)

Train 01ae16215 carried eight branches, 683 (main's fix for ghost.1) among them. It passed CI at 03:14, but main had moved under it in files both changed, so it was made again.

The lane's next train took the queue's top ten: the same eight plus 766 and 741 (ddb105769). If either newcomer moves alum's cut, the points check fails again, and the eight face another merge-by-merge search (8 min a merge, 1 h 30 min the first time).

| Phase | What | Test |
|---|---|---|
| 1 | settle: where a lane's first train passed CI, main moved and its verdict does not hold, its branches are kept for the lane (train.proven.json, kept across a handover). lane_trains: the lane's next train is that set alone where every branch of it is queued still. The set is used once and forgotten either way. LAND_PROVEN_KEEP=0: as before. | train self_test_887 |
