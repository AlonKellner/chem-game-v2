# TDD 1114: the nightly impact map gives way to trains

Tooling only: no behaviour of the lab, no limit, no schedule and no record moves.

On 2026-12-24 at 02:56 UTC, 33 of the 39 jobs at GitHub's runners were main's own background work (the sanitizers 11, the impact
map 8, the smooth walk 8, its blame 3, main's gate 3) while a game train had five jobs queued. A gate's shards, main's sanitizers
among them, a remote run's and the walk's wait before they start while a train's job waits for a runner (Stage 1013). The map's
did not, and its eight, 27 to 101 minutes each, start about 02:45, beside the walk's.

| Phase | What | Test |
|---|---|---|
| 1 | `impact.yml`'s build ends with `ci.py trains-first`, for as many shards as the run has: ten minutes at most, then they start | `commit_gate_self_test` holds the wait; the step is `smooth.yml`'s |
| 2 | Four of the map's shards at once (`max-parallel`); the three of the day's runs as before | the next nightly run |

The nightly map ends later: that night's shards took some nine hours between them, so four at once need about two and a half where
eight took under two. What already runs is not stopped: a train can still meet a full house. (The inbox's question 1002.)
