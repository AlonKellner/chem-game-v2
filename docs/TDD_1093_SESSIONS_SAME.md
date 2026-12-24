# TDD 1093: a train's sessions re-recorded the same commit nothing; a lane's SystemExit is said

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch and Flow, 2026-12-24 00:37 to 00:46)

The conductor was restarted at 00:37 to free the game lane, which stood behind a stacked train that could not land. Its first train put stage-911 first. 911's merge marks bench/sessions (Stage 277), so they were played again on the merged build, and they came out the very records the merge had made. `git commit` then had nothing to commit, so L.git raised SystemExit. A thread ends on SystemExit without a word (threading's excepthook), so the lane's round ended unsaid, unclaimed, and the conductor made the same train again every 18 s. No line said why, and the game lane stood.

| Phase | What | Test |
|---|---|---|
| 1 | train merged_train: the re-recorded sessions are committed only where the index differs from HEAD (sessions_changed). | train self_test_1093 |
| 2 | train lane_trains: a SystemExit in a lane's round is an error like any other (Stage 318). It is logged with its traceback, the train is tried again once, and the same error twice running stops its branches. Before, it was never said. | train self_test_1093 |
