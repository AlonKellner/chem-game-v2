# TDD 870: a branch's own gate runs the cover, and leaves Godot to its train

Tooling only: no behaviour of the lab, no limit and no record moves. The inbox, on the user's behalf (2026-12-23,
question 490, option A): both cuts, and a branch that changes game code goes by a train, never alone on this gate.

From 2026-12-22 21:00 to 12-23 00:45, 45 stages landed on 102 runner-hours (main's sanitizers aside): branches' own gates
49.6, trains 28.8, remote runs 15.3, main's gate after a land 8.5. A game branch's gate took about 50 runner-minutes (tests
36, build 9, Godot 7), and its train ran the same tests again on the merged tree.

| Phase | What | Test |
|---|---|---|
| 1 | `commit_gate.godot_own`: the Godot suite only where the branch changes the project, its host, the C API or how they are built; and where its files are not all known | `commit_gate.py --self-test` |
| 2 | `cover: true` (`stage.yml`), `GATE_CORE_COVER` (`core-run`): of the entries the cover map holds, the cheapest that between them run every line and branch the others run (Stage 123's, the sanitizers' since 398). Entries it does not hold, golden records and scripts run | `impact.py --self-test` (`cover_select`) |

An entry left out is not recorded as passed, so a train's gate, which runs no cover, runs it.

## Replayed

Since 2026-12-20, 152 branch gates failed. One failed in Godot and nothing else. 92 named a failed test: 43 are met by a
test the cover keeps, 25 by a golden record or a script, 24 by a test the map does not hold; none is missed.

## Measured

This stage's gate with `world.hpp` touched, so that nearly every entry is reached (run 51215653495, 2026-12-23): 1,883 entries
instead of 3,175 (of the 2,109 the map holds, 817), all passed. Its four shards took 24 runner-minutes; those of four game
branches' gates the evening before, 40, 38, 36 and 29 (other branches, so not the same work). Choosing the cover took 23
seconds of the build. Its Godot job ran (10 minutes), as this stage changes `gate.yml`; theirs took 6 to 9.

## What is given up

To run a line is not to check it: a branch can pass its own gate and fail its train. The inbox asks for a day's measure:
trains that failed by a branch this gate let through, and their second runs, against the runner-hours saved. If the second
runs eat the saving, the cover goes and the Godot cut stays.
