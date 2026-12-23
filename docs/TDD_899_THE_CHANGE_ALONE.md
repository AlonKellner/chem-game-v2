# TDD 899: a tooling change's gate leaves main the tests earlier lands left

Tooling only: no behaviour of the lab, no limit and no record moves.

The commit tier leaves out entries over 10 s, but for those "the change reaches", 1,200 s of them (Stages 372, 787). "The
change reaches" was read as "has no pass at these inputs". After a game stage lands, its long entries have none until main's
gate has run them, so every tooling change gated meanwhile ran them, though it cannot move them.

2026-12-23, 01:50 to 04:20: three trains of one or two tooling stages each (runs 51237129228, 51238043885, 51243833020)
took 24 to 27 runner-minutes and ran about 100 entries, 1,850 to 1,980 s of CPU, 1,157 to 1,187 s of it (by the plan's
costs) such long entries. Two of them, six minutes apart, had 100 entries in common.

| Phase | What | Test |
|---|---|---|
| 1 | `GATE_BASE`: main's commit a branch's or a train's gate is held to; `changed_since` | `test_gate_cache.py` |
| 2 | `reached_by`: where nothing under `native/`, `data/`, `engines/`, `bench/` differs, a long entry runs only where it reads a file that does | `test_gate_cache.py` |

What touches the game is planned as before, and so is a change that cannot be told. Entries to 10 s and a train's
`Gate-Must` run as before. What is left has no pass, so main's full gate, which has no limit, runs it.

## Seen

This stage's own gate, a tooling branch's (run 51249184792): 49 long entries left to main's gate, none of them run; passed.
