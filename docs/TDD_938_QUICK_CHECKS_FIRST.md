# TDD 938: a branch gate's quick checks before its shards

Tooling only: no behaviour of the lab, no limit and no record moves; the same entries run, once each.

From 2026-12-23 04:20 to 07:50, 23 of 61 branch gates failed: 902 of 2,371 runner-minutes. Of 63 red gates since 12-22 whose
shards ran, 41 failed on an entry that checks a list, a record or a tool (`pace_points` 9, `credits_drift` 10,
`evaluate_scorer`, `pace_covered`, `census_self_test`, ...), often on that alone. Such entries take 3 s at most each and some
100 s of CPU together, and their answer came with the slowest shard's. Where the cost of those red gates was read, 761 of
981 minutes of their shards and Godot jobs were in gates such a check had failed.

| Phase | What | Test |
|---|---|---|
| 1 | the plan sets the quick checks apart (`--quick-first`, `quick_of`): no test case, 3 s at most by a measured time, alone in their fixture group, 150 s together | `test_gate_cache.py` |
| 2 | the build job runs them once the kit is kept; one that fails and is not main's own stops the gate (`ci.py quick-failed`) | `ci.py --self-test` |
| 3 | their results are the verdict's as a shard's are, so what failed is named as before and what passed is kept | the stage's own gate, and one broken on purpose |

A train's gate and main's are as they were: a train runs what it holds to the end, to say which of its stages failed.

What it costs: a gate that would have failed on both a quick check and a test now says the first alone, and the second at
the next gate. The build job is longer by the half minute the shards are shorter.

**On the runners.** This stage's own gate (run 51284146653) passed: 67 quick checks in 34 s, one shard of 5 entries after them.
A branch broken on purpose, a line too many in `data/CREDITS.md` (run 51284161244): stopped there, no shard started, and its
verdict names `credits_drift`; 17 runner-minutes, 7 of them the Godot job's, which starts beside the build.
