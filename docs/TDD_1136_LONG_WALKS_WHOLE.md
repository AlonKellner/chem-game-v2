# TDD 1136: ksp and triiodide walked to their end

Tooling only: no behaviour of the lab and no record moves.

The smooth walk gives each experiment 75 minutes. `ksp` and `triiodide` met that in both of the walks of 2026-12-23 20:40 and 12-24
02:40, so what they show late was seen by nobody.

**Measured** (run 51533223163, both on one runner, two threads each): `ksp` 3,215 s, `triiodide` 8,067 s, each to its end.

| Phase | What | Test |
|---|---|---|
| 1 | `smooth_record.py LONG_WALKS`: the two, each with its own limit (5,400 and 10,500 s: a runner's pace varies by a third); they are in the shard `long` alone | `smooth_record.py --self-test`: every experiment once in the nine shards |
| 2 | `smooth.yml`: the ninth shard, two threads a walk, 190 minutes at most; a walk asked by hand has the same limits (`smooth_record.py limit ID`) | the next walk |

The inbox asked for about 120 minutes, "enough to finish"; `triiodide` needs 134. Speed makes the two cheaper: one that fits 75
minutes leaves the table and walks with the rest.
