# TDD 1064: a lane boards only branches still queued when its train is made

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow, 2026-12-23 20:36)

stage-1063 landed alone by the direct path at 20:36:37. The tooling lane was boarding from the round's earlier read of the queue (its gate asked on the way), and at 20:36:51 it made train 05300b806 of it. The result was a CI run for a stage already on main.

| Phase | What | Test |
|---|---|---|
| 1 | train conductor: after a lane claims its branches, they are checked against the queue as it is now (still_queued). A branch no longer queued, or queued now at another tip, is left to the next round, and said. Nothing left: the lane's claim is released. LAND_STILL_QUEUED=0: as read, as before. | train self_test_1064 |
