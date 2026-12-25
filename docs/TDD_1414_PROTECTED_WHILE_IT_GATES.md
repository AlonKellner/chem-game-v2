# Stage 1414: a remade train is protected while it gates

Tooling; no behaviour, no record moves. Found on Stage 1397's land, 2026-12-25 16:44 UTC; a side effect of Stage 1392.

A game train that main moved past is made again as a set, and a passed tooling train that changes the set's files waits for it
(Stage 892), for 90 minutes from the set's record at most (`PROTECT_MOST_S`). With one game lane (Stage 1392) the set of 1389,
1307 and 1371 (recorded 15:11:51) first waited an hour for the train before it. It boarded at 16:10:58; its final gate
began at 16:35. At 16:41:51 its 90 minutes ended, at 16:42:41 the held train of 1397 was let go, and at 16:44:33 the game train
of seven was made again, its run cancelled ("main and the train both changed .github/workflows/impact.yml, tools/ci.py").

## The change

`set_live`: past its 90 minutes a set is still protected while the train its lane runs now carries every branch of it (the
lane's lock says which), to 180 minutes from its record (`PROTECT_RUN_MOST_S`). The three places that read the age use it: a
passed train's land, a boarding, and which of two sets is older. `LAND_PROTECT_RUN_MOST_S=5400`: as before.

The cost: a tooling train over the same files waits up to 90 minutes more, only while such a train is running. One hold's own
bound, 90 minutes, stays.

## Test

`self_test_1414`, on the lane's real lock: protected past 90 minutes while the lane's train carries the whole set, from a land
and from a boarding; not without a train, with a part of the set, past 180 minutes, or once the train is over.
