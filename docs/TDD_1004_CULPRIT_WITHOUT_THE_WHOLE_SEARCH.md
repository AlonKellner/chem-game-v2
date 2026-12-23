# TDD 1004: a failed train finds its culprit without remaking every merge

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow's measure of 2026-12-23; the inbox's B on q708)

Today's two searches "to find whose" took 107 and 75 minutes: 7f5e7873f (01:03 to 02:50) and 17a6d49bb (12:04 to 13:19). Each made the train again with every stage's merge checked in turn, records and points made at each. Both failed at the tip's records step (alum's pace parts), not CI. The CI path's search (culprit_of) bisected merges already.

| Phase | What | Test |
|---|---|---|
| 1 | make_train, a tip whose records or points do not hold: bisected (bisect_whose). The first half is merged and checked, then the half holding the failure, until one branch is left: about log2(N) checks, 3 for 8 stages, not 8. That branch is left out ("records") and the rest made a train again at once. A prefix with a conflict: the merge-by-merge search, as before. LAND_BISECT=0: as before. | train self_test_1004_bisect: every one of 8 positions found in 3 checks; a prefix's conflict: None |
| 2 | culprit_search, CI's failing entries: where one carried branch's own change reaches every failing entry new to main by the impact map, no other's any, and not by a file the map cannot follow (a header, data/), it is left out with no search. An experiment's entries reach some 140 sources, so this helps narrow entries (lab_tests) more than records. LAND_IMPACT_CULPRIT=0: as before. | train self_test_1004: one reaches all: it; two, none, unmapped, or by a header: searched |
