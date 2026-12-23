# TDD 1010: a train's tip moved by its records is pushed at once, starting from the early run's passes

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow's measure of 2026-12-23, to 17:36 UTC; the inbox's q721)

12 game trains' tips were moved by their own records step. Stage 630 kept the early run (Stage 397) to its end, and only then pushed the moved tip. Its gate started from the early run's passes, but waited 20-25 minutes a train first: 194 minutes in all, about 2 train slots.

A push of the moved tip to the same ref cancels the early run (preland.yml's concurrency). So the moved tip goes to a ref of its own, and its plan reads what the early run's shards have finished by then.

| Phase | What | Test |
|---|---|---|
| 1 | train.py: a game train's tip moved by records alone is pushed at once to moved_ref(ref) (land/train-moved, -moved2, -moved-2). ci_gate is gated by that run (early_on), and the early run is left to its end on the train's ref. Tooling lanes are not affected. LAND_MOVED_AT_ONCE=0 waits for the early run, as before. | train self_test_1010 |
| 2 | ci.py early-results SHA TREE DIR: on a moved ref, it finds the early run on the train's own ref, on an ancestor of SHA at most 4 commits back. That run's finished shards' results-TREE-full-linux-K artifacts (each uploaded at its shard's end) are merged into this run's state by gate_cache merge_state, as the verdict merges them. MOVED_REFS are in TRAIN_REFS (objects, train-states) and GAME_REFS (branch-states). | ci self_test_1010 |
| 3 | gate.yml: the step "the early run's finished shards" runs on land/train-moved* just before the plan, the one step that fixes what runs. | yaml parse; Gate's review |

## What it costs

Both runs hold runners together for a while: about doubled runner minutes on those trains, accepted on Pro's 40 jobs (q721). An early shard that ends after the moved tip's plan saves nothing, and its entries run twice. An entry whose inputs the records moved runs again by its key, as before.
