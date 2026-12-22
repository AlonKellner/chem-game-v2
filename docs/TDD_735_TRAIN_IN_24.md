# TDD 735: the train's gate in 24 shards on 40 runners

Tooling only: no behaviour of the lab and no record moves. Flow's bottleneck list (the Inbox's yes, 2026-12-22), made on
Stage 729.

## Why

Sign-off to merge took 144 minutes at the median in the 36 hours to 2026-12-22 11:00 (p90 477). A train's CI gate with no
wait for runners takes 22 minutes (train 40d839fab: 12 shards of 11.9 minutes' tests, the slowest 16.6; build 4, Godot 9),
and every session's land waits for trains one after another. On 40 runners (Stage 722, GitHub Pro) the runners allow
twice the shards: `make land-status`'s own estimate gave 12.1 minutes for 12 shards' phase and 9.2 for 16; at 24 the
Godot job (9) and the longest fixture group are left as the longest path, some 14 minutes a train, for about 0.4 minutes
of setting up more a shard (5 runner-minutes a train).

## What

| Phase | What | Test |
|---|---|---|
| 1 | `preland.yml` asks 24 shards where `vars.CI_RUNNERS` is 40 or more, else 12 (the plan still takes as few as hold the work at `GATE_SHARD_S`) | its next train |
| 2 | `commit_gate.TRAIN_SHARDS` (24 on 40, 12 on 20) and `TRAIN_NEEDS` its shards and two; `remote_hold.remote_most` the runners less them (14 of 40, 6 of 20) | `commit_gate`, `remote`, `ci`, `remote_hold` self-tests, at `CI_RUNNERS` 20 and 40 |
