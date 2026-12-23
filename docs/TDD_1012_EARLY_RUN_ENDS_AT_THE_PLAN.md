# TDD 1012: the early run cancelled once the moved tip's run has planned

Tooling only: no behaviour of the lab and no record moves.

## Why (Gate's review of Stage 1010)

Stage 1010 pushes a game train's tip, moved by its records, at once beside its early run. Once the moved run's plan has fixed what runs, nothing the early run finishes is used any more. Its remaining shards then only hold runners that the moved run's shards wait for, at the very time they want them.

| Phase | What | Test |
|---|---|---|
| 1 | train.py: moved_at_once remembers the early tip (MOVED_FROM). ci_gate's running look (Stage 499's, once a minute) cancels the early run once the moved run has a shard job (planned), once. LAND_EARLY_ENDS=0: left to its end, as in 1010. | train self_test_1012: not before the plan; once after |
