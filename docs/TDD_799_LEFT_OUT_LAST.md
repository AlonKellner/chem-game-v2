# TDD 799: a train carries only what it names

Tooling only: no behaviour of the lab and no record moves.

## Why (found 2026-12-22 19:25, looking into the inbox's alum list)

`merged_train` leaves a branch out (version, conflict, records) by resetting the scratch, which stays at that branch's
merge or tip. `points_once` then checks and commits on the scratch's HEAD.

When the branch left out was the last one, the train's records commit sat on that branch's merge. At 19:13 the train of
665, 698 and 725 was built on 693's merge, because 693 was left out for its CHANGELOG. Its tip dbd337cf9 carried 693, and
675 under it, whole to CI, under neither name. The alum and solubility list ("0.38 g less water at step 19") was made on
that build and attributed to no branch. 675, water's and air's properties, is under it.

| Phase | What | Test |
|---|---|---|
| 1 | `merged_train` ends at the train's tip (`checkout --detach tip`). | `train --self-test` case (b'): the last branch refused for its version, the points' commit on the train's tip, its file not in the tree; fails without the fix ("stage-3 rode unnamed") |
| 2 | `stowaways` before every land: the first parents reach main's tip, and each merge on them is a carried branch's; otherwise the train is made again. | the same case, a merge of a branch not carried and a tip built on a branch's merge; dbd337cf9 itself: "its first parents do not reach main's 48a8ee720" |
