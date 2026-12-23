# TDD 972: a branch left out while its train is made is said at once

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 12:59)

stage-800 headed the game train made again at 12:04. At 12:39 the per-entry search left it out: the train went on from 921's merge.
- Nothing said so. Its queue line read "on its way" and train.log had no line.
- Its outcome would be written only once the train was formed, with 948 and 945 still to merge.
- Six sessions were still planning on "800 lands at 13:15". It was seen only because Watch read the train tree's reflog.
- Its reason was held only in the conductor's memory.

| Phase | What | Test |
|---|---|---|
| 1 | merged_train's left-outs (LeftSaid): each one is said as it is left out. A log line gives the branch, the kind (conflict, records, build, version) and what failed. The branch's state gets train_left, train_left_why and train_left_at. The train's own outcome after is unchanged. | train self_test_972 |
