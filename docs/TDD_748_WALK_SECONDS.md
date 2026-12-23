# TDD 748: walk shards dealt by each walk's seconds

Tooling only: no behaviour of the lab and no record moves. A follow-up to Stage 732 (walks two at once, shards dealt by
cost).

## Why

A walk's cost was its samples (`million_samples` + 5), which foretold its time badly. On the runners beer (cost 53) took
47 s and separate (cost 16) took 312 s. Dealt by samples, a full walk's eight shards held 30 to 76 minutes of walks,
and a walk waits for its slowest shard.

## What

| Phase | What | Test |
|---|---|---|
| 1 | `tools/ci/walk_seconds.json`: the seed, each experiment's median seconds on a runner from the remote runs' `walk.json` on this Mac (104 of 104) | — |
| 2 | `smooth_record.costs_of`: a walk of known seconds costs seconds / 60 / `MIN_PER_COST`, the others their samples as before. `walk` keeps the seconds its walks bring back (`seconds_kept`: half the old, half the new) in the land cache's `walk_seconds.json`, over the seed's | `smooth_record --self-test` |

## Measured (the seed's seconds, a full walk of 104)

| dealt by | 8 shards: slowest / least | 16 shards |
|---|---|---|
| samples | 76 / 30 min of walks | 46 / 11 |
| seconds | 56 / 56 | 28 / 28 |

At two walks at once (Stage 732), a full walk's slowest shard goes from about 40 minutes to about 30.
