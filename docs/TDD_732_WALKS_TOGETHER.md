# TDD 732: two walks at once on a runner, shards balanced by cost

Tooling only: no behaviour of the lab and no record moves. Flow's bottleneck list, item 2 (the Inbox's yes, 2026-12-22),
changed by its measurement.

## Why

SM1 walks are the largest single use of GitHub's runners: 183 of 632 runner-hours in the 36 hours to 2026-12-22 11:00
(107 remote runs), besides `smooth.yml`'s daily walk. The plan was the optics' threads: `in_pieces` takes min(6, cores/2),
two on a runner's four. Measured (run 51040888077, `/usr/bin/time` around `chem_tool smooth`):

| experiment | LAB_THREADS=2 | LAB_THREADS=4 | CPU busy | peak memory |
|---|---|---|---|---|
| separate | 5:12 | 5:08 | 134 % / 153 % | 157 MB |
| mixtures | 3:23 | 3:17 | 144 % / 177 % | 206 MB |
| beer | 0:47 | 0:47 | 133 % / 148 % | 165 MB |

More threads gain 1 to 3 %: a walk is mostly one thread. But it keeps only 1.3 to 1.8 of the runner's four cores busy,
so more than one walk fits on a runner. Its findings do not hang on the machine's pace: its screens' clock is its own (Stage
529); the walks at 2 and 4 threads were byte for byte alike but for their `seconds`.

## What

| Phase | What | Test |
|---|---|---|
| 1 | `remote.py`'s shard runs a command's items `together_of(request)` at once: `--together K` (1 to 8), else 2 for a smooth walk (`chem_tool smooth {item}`), else 1; each item its own log, joined in their order | `remote.py --self-test` (`self_test_732`): three one-second items in under 2.5 s, a failure named, the logs in order |
| 2 | `smooth.yml`'s walk shards: two walks at once (`xargs -P 2`); `smooth_record.py walk` hands remote.py the walks' kept costs, and `deal` gives the dearest item to the lightest shard | its next run |
| 3 | Measured on the runners: the same three walks alone, two at once and three at once | below |

## Measured (2026-12-22, one runner each; separate, mixtures, beer: 562 s alone, one after another)

| run | at once | three walks took | each (separate / mixtures / beer) | findings |
|---|---|---|---|---|
| 51040888077 | 1 | 562 s (sum) | 5:12 / 3:23 / 0:47 | — |
| run/stage-732/52991b55f | 2 | 286 s | 4:07 / 3:48 / 0:58 | the same but `seconds` |
| run/stage-732/aa36e84ca | 3 | 415 s | 6:55 / 6:31 / 2:20 | the same |
| run/stage-732/cdbc9a8ab | 3, LAB_THREADS=1 | 308 s | 4:38 / 5:08 / 1:37 | the same |

Runners differ by some 30 % (separate alone took 4:07 on one, 5:12 on another), but two at once took half the
runner-time of one after another, and three gained nothing over two: two it is. The walks' 183 runner-hours in 36 hours
would be about 95 to 130.
