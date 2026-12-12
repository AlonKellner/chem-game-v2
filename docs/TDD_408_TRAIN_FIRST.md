# TDD 408: a land train's shards meet free runners (Stage 408)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): a stage's wait from queued to landed, and
CI's minutes beyond the floor. This stage changes only how many shards CI's runs other than a train's run at once.
Every digest, record and session is as it was.

## 1. What was found

- **The waits.** From the train log (`land/train.log`, "the train X on CI: N min, M of them waiting for runners"),
  the trains of 12-09 and 12-10 waited about 360 minutes for runners in all. Single trains waited 55, 38, 37, 35, 30
  and 25 minutes. Every stage queued behind a train waited as long: the KPI's "queue" and "train: CI beyond the floor"
  (14.9 h and 7.3 h of the last 24 h's 33.4 h of delay).
- **What held the runners** when six trains' shards were wanted (each train's build ended), counted from GitHub's jobs
  (GitHub's free plan runs 20 Linux jobs at once). The train's last shard started 14 to 34 minutes later.

  | Train | Shards wanted | Last started | Linux jobs held by others |
  |---|---|---|---|
  | 452808dc3 | 12-09 16:56 | +34 min | remote 7, main 4, stage 5, verify-main 1, a stacked train 1 |
  | 45eaa734b | 12-10 01:31 | +27 min | verify-main 10, main 5, stage 3, remote 2 |
  | 317e250a7 | 12-10 09:36 | +16 min | stage 12 (11 of them shards of runs made after the train), main 3, remote 3 |
  | 42e8b60d0 | 12-10 09:56 | +23 min | the stacked train 7, stage 6, main 5, remote 5 |
  | b0e29ce18 | 12-10 10:41 | +19 min | stage 6, remote 4, verify-main 3, main 3 |
  | 2a6e2401e | 12-10 08:43 | +14 min | the stacked train 10, stage 8 |

- **Why the yields did not hold:**
  - Each run yielded on its own: a branch gate planned on 4 shards (Stage 364), a remote run's 3 at a time
    (Stage 378), main's sanitizer shards 3 (Stage 391). Five branch gates at once are 20 shards: between 09:03 and
    09:49 on 12-10, eleven stage.yml runs each ran 4 shards "a train's gate runs: 4 shards at most".
  - Main's own gates in the release tree (main.yml after a land) never yielded.

## 2. The design

- **One share** (`tools/commit_gate.py`):
  - `held_by_others(api, own_run)` counts the Linux jobs (an `ubuntu` label) in progress or queued, in every run in
    progress or queued but a train's (`land/train*`) and the asking run's own.
  - `share_now(n, ...)`: with no train's gate running or waiting, all N shards, as before. With one, what the others
    leave of `RUNNERS` (20) less `TRAIN_NEEDS` (14: a train's 12 shards, a build, the Godot job), at least one, and
    at most a cap (`most`). The plan's log says the count by workflow.
  - GitHub's API refused: all N, as before.
- **Who asks it:**
  - `tools/ci.py parallel_of`: every gate.yml run off `land/*`, in both trees (branch gates, main.yml, verify-main,
    dispatch). The sanitizers' tree keeps `SANITIZER_YIELD` (3) as its cap.
  - `tools/remote.py parallel_now`: remote runs, `YIELD_PARALLEL` (3) its cap.
  - A train's own runs (`land/*`) never yield.
- **What it cannot do:** a run decides at its plan (its build's end). A run planned before the train started keeps its
  shards, and the train meets them until they end. A run planned under a train keeps its share after the train ends.

## 3. Tests

- `commit_gate.py --self-test`:
  - `share_now`: no train (all shards); a train with no others (6), 4 others (2), 11 others (1); a cap; no shard
    (1); the runners not counted (all).
  - `held_by_others` on a fake API: a train's jobs and the asking run's are left out, macOS jobs and finished jobs
    are not counted, a run listed both in progress and queued is counted once.
- `ci.py --self-test` and `remote.py --self-test`: `parallel_of` and `parallel_now` through it in both trees, a land
  ref, refused train and refused count.
- **Live:** with a train on CI (12-10 23:20): `held_by_others` counted 7 Linux jobs (stage 4, remote 2, main 1); a
  12-shard run would take 1 at once. The count takes some 7 s at the plan.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 408.1 | `share_now`, `held_by_others`; `parallel_of` and `parallel_now` ask it | done |
| 408.2 | after the land: the trains' minutes waiting for runners (the train log), a week against §1's | after the land |
