# Stage 722: CI's caps for forty runners (GitHub Pro)

**Stage:** 722 (2026-12-22; the inbox's order, after the runner stall of that morning). Tooling only: no behaviour of the
lab and no record moves.

## Why

At 10:17 UTC the repository ran 20 jobs, GitHub's limit for a free account, and 69 waited across 21 runs: nothing was
stuck, the runners were full (CI spent 572 runner-hours from 2026-12-21 to 10:00 on 2026-12-22, about 400 a day
against the 480 twenty runners give). The user bought GitHub Pro (2026-12-22): 40 jobs at once
(docs.github.com/en/actions/reference/limits). Our own caps were written for twenty and would leave the new room
unused: a remote run's shards three at a time beside a train (stage-648's walk waited 7 h behind its own cap), the
smooth walk four of eight.

## What changes

| Cap | Was (20 runners) | Now (40) |
|---|---|---|
| `commit_gate.RUNNERS` | 20 | 40 |
| `commit_gate.OTHERS_RUN` (others' running jobs that leave a run its share) | 14 | 34 |
| `commit_gate.SHARE_BESIDE` (a run's shards beside a train) | 3 | 6 |
| `remote.YIELD_PARALLEL` (a remote run's shards beside a train) | 3 | 8 |
| `smooth.yml` `max-parallel` | 4 | 8 |
| `gate.yml` `max-parallel`'s default | 20 | 40 |

`TRAIN_NEEDS` (14: a train's 12 shards, its build, Godot) is the train's own and stays.

## Evidence

`commit_gate.py --self-test` and `remote.py --self-test`: the share arithmetic held on the twenty-runner constants it
was written for (pinned in the tests), and on forty: a run beside an idle train's gate gets its 12 shards, beside a busy
one `SHARE_BESIDE`'s 6; a remote run beside a train all 8.

## Phases

| Phase | Status |
|---|---|
| The caps, the self-tests | done |
| Sign-off (inbox) | to ask |
