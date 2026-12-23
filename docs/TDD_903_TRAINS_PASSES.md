# TDD 903: a branch's gate starts from the newest trains' passes

Tooling only: no behaviour of the lab, no limit and no record moves.

A gate skips an entry that passed at the same inputs (its key). A branch's gate looked for passes in the state main's gate
last saved and in the branch's own runs. A train's gate also looks in the newest trains' (Stage 298). After a game train
lands, its passes reach no branch until main's full gate has ended: up to some hours, while every branch gated on that main
runs them again.

## Measured, 2026-12-23

What each gate ran, held against the states of the trains ended before it, by key:

| Gate | Entries run | Passed already in a train | Of the test seconds |
|---|---|---|---|
| Stage 899's, tooling (run 51249184792) | 1,160 | 1,087 | 2,420 of 2,554 (95 %) |
| Stage 837's, the game (run 51241413038) | 1,828 | 128 | 1,290 of 5,549 (23 %) |

One train held all of the first's (run 51242896880); the five others looked in, tooling trains' most of them, held none:
the newest are looked for on the game's lanes alone.

| Phase | What | Test |
|---|---|---|
| 1 | `branch_states` joins the newest 4 states of `land/train`, `land/train2`, `land/train-2` at the commit level | `ci.py --self-test` (`self_test_903`) |

Nothing is run less that has not passed at the very same inputs.

## Seen

This stage's own gate (run 51252311232): the states of 4 trains joined, 81 entries to run and 3,139 passed already (Stage
899's, twenty minutes before: 1,171 and 2,046). 24 runner-minutes all the same: by the plan's costs 1,023 s were 8 long entries main
had yet to run, which Stage 899, landed after this gate began, leaves to main.
