# TDD 943: the ledger lists a run that holds the Mac far past its estimate

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 08:42)

Two local test runs, their doctest filters so wide that they took in the slow cases, held the Mac for 1 h 40 (its estimate 17 s) and
34 min (3 s). The first was what Stage 924, urgent, waited for. `slots.py status` said "over its 17 s" all the while, and nobody was
told: the ledger's rule for local runs (`local_hung`) is of those that wait, not of those that hold.

| Phase | What | Test |
|---|---|---|
| 1 | `local_overrun:PID`: held for longer than its estimate and `OVERRUN_S` (15 min), and `OVERRUN_X` (5) times it; its name, worktree and slots said. Its owner is the worktree's, named by hand | errors_self_test: both of these listed; not one within a long estimate, one 10 min over, or one with no estimate |

It stops nothing: whose run it is decides.
