# TDD 954: the ledger knows a held branch again

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 10:05)

701, 703 and 712 wait in the queue on purpose, behind 675. They were acknowledged at 09:21 for four hours. The conductor dropped their
marks for some rounds and set them again, and the ledger, which had closed them meanwhile, woke Watch at 10:04 with three new errors.

| Phase | What | Test |
|---|---|---|
| 1 | A `held_in_queue` closed within the wait it was acknowledged for is remembered (`was`); back in the same words within that wait, it is the same error | errors_self_test: back: acknowledged; held on another stage, past the wait, or another kind (`main_red`): new |

Only this kind: main red again within an hour is news.
