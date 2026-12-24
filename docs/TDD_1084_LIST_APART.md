# TDD 1084: a tooling train whose scratch has moved on lists its entries from a tree of its own tip

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow, 2026-12-23 22:45, from the train log)

A passed tooling train whose main moved carries its verdict over where no entry its change reaches also reaches main's change (Stage 656). Those entries are told by the ctest listing of a tree at the train's tip, one of the lanes' scratches. When the train was held, for instance for another lane's train (9fe1c31c2 was held 5,291 s on 12-23), its lane's scratch had moved on to the next train. The verdict was then not carried ("no scratch at its tip to list its entries from"), and the train was made again in full. That happened seven times on 12-23, out of 15 tooling remakes over 12-22 and 12-23 that read "its entries not listed".

| Phase | What | Test |
|---|---|---|
| 1 | train gated_reached: with no scratch at the tip, a detached worktree of the tip is made under the land cache, configured and listed (3.6 s measured on main's ffe013e5e: 24 entries listed), and removed after (rmtree, worktree prune). The listing and the impact map are read as from a scratch (listed_reached). LAND_LIST_APART=0: made again, as before. | train self_test_1084; a run on ffe013e5e |
