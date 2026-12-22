# TDD 755: remote runs held 15 minutes at most, released in turn, never one shard for life

Tooling only: no behaviour of the lab and no record moves.

## Why (measured 2026-12-22)

- `tools/remote_hold.py` holds a session's remote run on this Mac while a train is at the runners. With four train lanes
  (Stage 743), a train was there nearly all day.
- 20 runs were held from 0 to 181 minutes, 95 at the median: Sep's 697/704, Mishap's 714, Screen's 679/700, Wall's 740,
  and others. At 12:56 they were all pushed within one minute, about 130 jobs.
- Each run plans its share when it starts (`commit_gate.share_now`). With 130 jobs queued, every run was given 1 shard, and
  the share is fixed for the run's life. An 8-shard SM1 walk then ran its shards one after another for about an hour.
- The keeper that pushes the held runs is started by whichever worktree's make finds none running, so it runs that
  worktree's tools. The keeper at 13:05 came from a worktree older than Stage 729. It allowed remote runs 6 jobs beside a
  train (the limit for 20 runners) on 40 runners.

| Phase | What | Test |
|---|---|---|
| 1 | `HOLD_MOST_S` 3 h → 15 min (`REMOTE_HOLD_S`) | `remote_hold --self-test` |
| 2 | `turn`: at most `RELEASE_MOST` (16) jobs pushed in one look, with a train or without; a larger run goes alone | five 8-job runs: 2 go, the rest wait for the next look |
| 3 | `remote.parallel_now`: at least `REMOTE_LEAST` (3) shards at once (`least` of `share_now`) | 130 jobs held by the others: 3, not 1 |
| 4 | The keeper goes on with the main checkout's `remote_hold.py` (it follows main) whenever its own text differs; `alive` starts that one | by hand: the keeper's log says "goes on with main's" |

A train now waits a little more for runners where remote runs fill them. Trains waited 0 to 18 minutes for runners after
12:57 already. A session's check waits about 95 minutes less.
