# TDD 798: a train never fails on its own changelog assembly

Tooling only: no behaviour of the lab and no record moves.

## Why (the inbox, 2026-12-22 19:15)

A branch made on another stage carries that stage's Unreleased entry. In one train the base is merged and versioned
first; the next branch's merge then brings the base's older Unreleased copy back, below the released one. The lint
refused it ("an Unreleased entry below a released one") and the branch left the train as "version".

- 12 such "version" outs in train.log over 12-21 and 12-22, 7 of them in one train at 19:14 on 12-22 (675, 693, 733,
  745, 742, 683, 761). 683 is the ghost.1 fix of a main red 7 h.
- Reproduced: main + 675 versioned + 693 merged gives that lint error. With this stage: none.

| Phase | What | Test |
|---|---|---|
| 1 | `land.released_copies_dropped`, called from `settled_changelog` (the train's versioning and the pre-land): every Unreleased entry of a stage released above is dropped (not Stage N's own, not a "part"). Stage N's own entry kept twice is still refused. | `land self-test` (`self_test_798`, Stage 306's edited copy now dropped); `train --self-test` |
