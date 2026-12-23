# TDD 935: the ledger lists main's own gate that judges no land

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 08:05)

A train leaves some long entries to main's own gate (main.yml), which each land starts. Between 06:57 and 08:05 none of its runs
finished: one went on with a runner at a time (Gate), and three were cancelled, each for the next land's. Stage 764 made main fail
lab_tests.freezing_lab.4 at 07:40; the next train met it and nearly blamed its own rider, Stage 785. The ledger had a rule for main's
verifications by the clock (`FINISH_H`) and none for this one.

| Phase | What | Test |
|---|---|---|
| 1 | `main_unverified:main`, Gate's: the first run begun since the last that finished is two hours old (`LAND_FINISH_H`) | errors_self_test: four cancelled and one going on, two hours: listed; 90 min: not; no land since the last that finished, however long ago: not; a later one finished: not |
