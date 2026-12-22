# TDD 765: a second game lane takes a branch apart from its first lane's train

Tooling only: no behaviour of the lab and no record moves.

## Why (12-22, 13:00 to 15:35)

The trains used 2,189 of 5,464 runner-minutes. 755's own train waited 30 of its 40 minutes for runners. Nine trains passed
CI and did not land as gated. Four of them were wasted where this stage can help:

| Train | Branches | CI | Why it was gated again |
|---|---|---|---|
| 05afb69b1 | 675, 665, 698 | 35 min, 159 runner-min | the other game lane's land and it both changed bench/smooth/alum.json, quota.json, CMakeLists.txt |
| daa636ccd | 665, 698 | 74 min, 193 | both changed data/sources.json |
| a7ad82f4b | 707 | 80 min, 194 | main's land reached an entry the train's change reaches |
| 7b8de5b2d | 755 (tools-2) | 55 min, 188 | "no scratch at its tip to list its entries from": the second lanes' scratches were never looked in |

| Phase | What | Test |
|---|---|---|
| 1 | `gated_reached` looks in every lane's scratches (both n) | `self_test_765`: the tools-2 and game-2 scratches looked at |
| 2 | `apart(own, theirs)`: no file both change but documents, and no entry both reach (`game_reached`; not known: not apart), as `carried_over` holds a verdict | cases: apart, an entry both reach, not known, a file both change, documents and tools |
| 3 | The second game lane takes the oldest boarding branch `apart_from` its first lane's train (`LAND_SECOND_APART=0`: the oldest, as before). A branch that collides would be gated again after the other lands, so it waits for the first lane instead | `apart_from`: of two, the one apart |
