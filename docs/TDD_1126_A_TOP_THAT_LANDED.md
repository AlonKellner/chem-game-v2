# TDD 1126: a stage queued with a top that has landed boards

Tooling only: no behaviour of the lab and no record moves.

A stage queued with another (`WITH=`, Stage 1038) boards a train only where that one does. On 2026-12-24 1111 was queued with 1097; 1097
landed without it at 04:46, left the queue, and 1111 then waited for a branch that could never board again. The conductor's log
alone said it ("held until it does"): the queue's listing said "queued" and the ledger (`make errors`) nothing.

| Phase | What | Test (`train.py`, `self_test_1038`) |
|---|---|---|
| 1 | `with_tops`: a top on main is met, read as `on_main` does for the stages below (Stage 823) | two bases whose top is on main board; with another stage there, or none, they are held as before |
| 2 | `tops_told`: the hold kept as `train_held`, as the others' are. "not queued" is in it only where the top is not queued, which the ledger tells the owner of after its usual wait | both sentences |

Tried on main's own history: 1111 with 1097 boards; the same with 693, not landed, is held.

Unchanged: a train split so that a base would ride without its top still leaves the whole group out.
