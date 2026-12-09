# TDD 348: what a train costs on CI, said with every train (Stage 348)

The measurement the user approved after Stage 346 (2026-12-09: "Approved, implement 1 and proceed"). It covers the
first of the two items left open by Stage 346: how long a train's CI run takes, how much of that it waits for
runners, what it spends, its slowest shard, and whether a different number of shards would waste less. The second
item, whether trains should get runners before branch gates do, is to be decided from these numbers. Stacked on
Stage 346, whose `train.py` it extends.

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. What is measured

`tools/ci.py`'s `run_cost(run, jobs)` works from a run's jobs as the API gives them (their own creation, start and
end times, and their steps):

- **Wall minutes:** from the run's creation to the end of its last job.
- **Minutes waiting for runners on its longest path:** start from the job that ended last. Step back to the job
  whose end let it start (the latest end at or before its creation), and repeat. Add up each job's wait from its
  creation to its start, plus the run's own wait for its first job. Jobs that run beside the path (`godot` beside
  `build`) are left out of this sum.
- **Runner-minutes by part:** build, shard, godot, verdict, each job's start to its end.
- **The shards:** each shard's tests (its step `run`) and its setting up (the rest of its job: checkout, the kit,
  the tools), its wait, and the slowest shard by index.
- **Other shard counts (`shard_counts`):** for each train, the shard phase it would have had with k shards. That
  is one shard's setting up plus the slowest shard's tests: the tests split evenly, but as unevenly as they actually
  were (the train's slowest over its mean). The runner-minutes a train would be its tests plus k shards' setting up.
  This leaves out waits, since fewer jobs wait less: the measured waits say how much.

Where it shows:

- `ci.py cost RUN` (one run) and `ci.py costs [--since DATE]` (every train's run since then, and their medians).
  A finished run's cost is read once and kept in `ci_usage/cost-<id>.json`.
- The conductor logs each train's cost as soon as CI's verdict is in (`note_cost`), and adds it to
  `land/train_costs.jsonl`. It never stands in the way: a cost that cannot be read is said and passed by.
- `make land-status`: the last day's trains' medians and other shard counts (lines starting "CI:").

## 2. What it found (the 39 trains of 2026-12-07 to 2026-12-09 09:00)

```
39 trains: 26 min each (the median), 0 of them waiting for runners (104 min in all, 11 %); 86 runner-minutes a
train; the build 9 min; the slowest shard past the median one 1.7 min (at most 22.5)
  with  4 shards: their phase 24.2 min, 73 runner-minutes a train (waits aside)
  with  5 shards: their phase 19.5 min, 74 runner-minutes a train (waits aside)
  with  8 shards: their phase 12.4 min, 75 runner-minutes a train (waits aside)
  with 10 shards: their phase 10.0 min, 76 runner-minutes a train (waits aside)
```

- **Fewer shards would save almost no runner time.** A shard takes some 0.5 min to set up (0.3 to 0.8 measured):
  checkout, the tools, the kit of some 15 MB. A shard that finishes ends its job and frees its runner, so the slow
  shard's lag costs wall time, not runner-minutes. Going from 12 shards to 4 would save some 3 runner-minutes a
  train and add some 15 minutes to its wall time.
  - This corrects Stage 346's §1, which counted the slowest shard's lag as "runner-minutes idle on finished
    runners": they are not.
- **The waits are the measurable waste, and they are growing.**
  - Over the period: 104 minutes in all (11 % of the trains' wall time).
  - The eight twelve-shard trains since 2026-12-08 18:30 waited 55 of their 287 minutes (19 %): 14 min on
    7b91b015c, 20 on b1f87daad, 13 on 3cbfe6d61.
  - In each case one to three shards started up to ten minutes after the build. That is GitHub's limit of 20 jobs at
    once on a free account's Linux runners, shared with every branch's commit gate (`stage.yml`) and main's runs.
    This is the evidence for mechanism D (a train's jobs before a branch's).
- **The build is now the longest step of a train.** Its median is 14 min since 2026-12-08 (15 to 21 min for the
  last eight trains), against 5 to 9 min on 2026-12-07; the shards' phase is 7 to 9 min. That is a ccache that misses
  more and more. Open (2).
- **A hung shard dominates when it happens.** The slowest shard ran 22.5 min past its median on 343ca3391 and 20 on
  0d89aa769 (33.5 and 31.1 min against 11). Since Stage 346 each entry has a time limit (5 to 15 min), so the next
  such shard fails at once, with the entry named.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 1 | `ci.py` `run_cost`, `run_cost_of`, `cost_said`, `train_runs`, `shard_counts`, `costs_report`; `cost`, `costs` | done |
| 2 | `train.py` `note_cost` on CI's verdict, `land/train_costs.jsonl`, `make land-status`'s "CI:" lines | done |
| 3 | self-tests: `ci.py self_test_348` (the longest path, parts, shards, report, shard counts, cache), `train.py self_test_348` (noted, logged, never in the way, land-status) | done |
| 4 | the last three days' trains measured (§2) | done |

## 4. Open

1. **D: a train before a branch's gate.** §2's waits are up to a fifth of a train's wall time. One way to do it:
   when a train's run is waiting for runners, the conductor holds back new `stage.yml` runs (they wait, they are not
   cancelled). This is for the user to decide, once a day of 348's lines has been read.
2. **The build's ccache.** Find why the release build went from 5–9 to 15–21 min on the runners, for example a key
   that changes with every train, or a cache trimmed under GitHub's 10 GB. It is now the largest single part of a
   train's wall time.
3. **The shard count stays at 12.** §2: fewer shards would save almost no runner time and would cost wall time.
