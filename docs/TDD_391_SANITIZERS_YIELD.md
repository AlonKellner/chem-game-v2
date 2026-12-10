# TDD 391: main's sanitizer gates yield to a train (Stage 391)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): a stage's delay, the train's CI beyond its
floor. This stage changes only the tools. Every digest, record and session is as it was.

## 1. What was found

A land train's shards often waited for GitHub's runners (some twenty Linux runners at once on the free plan).

- **The measure.** Each train's shard wait is its first shard's creation to its last shard's start, from the jobs of
  the `land/train*` runs of `preland.yml` since 2026-12-08 (`gh api`, the runs' jobs). Over 63 trains, their shards
  waited 369 minutes.
- **110 of those minutes were while six or more sanitizer shards ran** (verify-main's, or main.yml's short tier).
  Since Stage 364 (branch gates take 4 shards while a train runs) and Stage 378 (remote runs take 3), the sanitizers
  are the largest contender left. The worst cases:
  - **12-10 01:31-01:58, 27 minutes** (train 45eaa734b): 17 jobs were running, 10 of them verify-main's daily
    backstop (it started at 01:26, after the train had started) and 4 main.yml's short tier;
  - **12-09 01:26, 18 minutes**: 13 sanitizer shards running;
  - **12-08 19:22, 14 minutes**: 14 sanitizer shards running.
- **Why the sanitizer shards weigh so much.** Each runs about an hour, so a train that comes after they start waits
  for them to finish.

## 2. The design

- **`tools/ci.py`'s `parallel_of(tree, ref, n)`** decides how many shards run at once.
  - For the sanitizers' tree, off a `land/**` branch, while a train's gate runs or waits
    (`commit_gate.train_running`, as Stage 378's): `SANITIZER_YIELD`, 3.
  - Otherwise every shard.
  - A train that cannot be asked (no token, GitHub's error) yields nothing.
- **`ci.py shards PLAN TREE REF`** adds `parallel=` to the build's outputs.
- **`gate.yml`**: the plan step asks, with the run's token. The shard matrix's `max-parallel` reads the answer;
  where a run has none, every shard runs at once (20).
- **The cost: slower sanitizer verification while a train runs.** Ten one-hour shards take about four hours three
  at a time, against one hour, so main's verification answers later while a train is on CI. That is the trade the
  user's rule names ("reducing CI resource waste and not just merge speed, both are important"): a train's minutes
  delay every stage it carries, and nobody waits on verification. Out of a train's time it runs as before.
- **Its limit:** the choice is made when the plan is, so a train that starts after the sanitizer shards do still
  meets them.

## 3. Tests (`tools/ci.py --self-test`, ctest `ci_self_test`)

`self_test_391` checks:
- the sanitizers yield to a train: 3 of 10 shards;
- no train: all 10;
- a release tree never yields, nor a `land/**` branch;
- a gate of 3 shards or fewer runs whole;
- a refused question yields nothing;
- `shards` adds `parallel=` only when asked.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 391.1 | `parallel_of`, `shards`' `parallel=`; gate.yml's plan and `max-parallel` | done |
| 391.2 | after the land: a sanitizer run during a train, three shards at a time; trains' shard waits again | after the land |
