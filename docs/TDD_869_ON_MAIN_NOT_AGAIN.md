# TDD 869: a branch already on main not landed again

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 01:05)

stage-789 landed twice:
- at 00:52, as 8c0d53e68, with its changes;
- at 00:56, as 79bc14449, an empty merge.

Its make land queued it a second time at 00:51 while its train ran. Main moved for nothing, and its checks after a land ran again.

| Phase | What | Test |
|---|---|---|
| 1 | Each round, a queued branch not under way whose tip main has already (merge-base --is-ancestor, kept by tip and main) is dequeued, told, and its outcome is landed. LAND_ON_MAIN_DROP=0: never (the conductor's own cases queue the tree's HEAD). | self_test_869; at 01:10 none of the 29 queued tips was on main |
