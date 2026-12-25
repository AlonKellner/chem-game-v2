# TDD 1379: branch gates and remote runs give way before a train's shards are made

Tooling only: no behaviour of the lab, no limit and no record moves. The inbox, 2026-12-25 11:45, on the measure below.

A game train's full gate took 28 min at the median on 12-25, 20 on 12-23 and 12-24. Most of the growth was waiting: from the
build's end to the last shard's start 6.8 min, 0.8 the day before. In 24 trains since 06:30, 3 of the 40 runners were free
(median) when a train's shards were made, and it wants 7.5. About 13 of the jobs then on runners, of branch gates (8.2) and
remote runs (4.8), had started while that train was building.

A session's ask of its gate (Stage 1331) and a remote run (Stage 682) gave way to a train only when a job of one waited for a
runner. While a train builds, none does.

| What | Where | Test |
|---|---|---|
| A train's build that has run 5 min, its shards not made, counts as jobs that wait | `commit_gate.py`: `trains_building`, `trains_wanting` | `commit_gate.py --self-test` |
| A session's ask of its gate waits for it on the Mac, 10 min at most as before | `commit_gate.py`: `yield_here` | the same |
| A held remote run waits for it, 10 min from its ask at most; its own 15 min limit is as it was | `remote_hold.py`: `turn` | `remote_hold.py --self-test` |

Main's own gate and the conductor's asks are as before.

`CI_HOLD_BUILD=0`: a build counts for nothing, as before.

To be reported to the inbox a day after the land: the median minutes from a train's build's end to its last shard's start,
against 6.8, and its wall time, against 28. It is undone if it does not pay.
