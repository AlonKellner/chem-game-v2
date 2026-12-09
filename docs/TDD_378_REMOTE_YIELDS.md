# TDD 378: a remote run's shards give way to a land train (Stage 378)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): a landed stage's delay, of which a train's wait
for GitHub's runners is part. Tooling alone: every digest, record and session as it was.

## 1. What was found

- **The KPI on 2026-12-09 at 22:30** (48 hours, 70 stages landed) was 3.30 hours a stage. Its delay was 2.10 of them:
  the queue 64.8 hours in all, failed trains 26.6, a train's CI beyond its floor 23.3.
- **A train waited for runners.** Train 452808dc3's CI took 75 minutes, 55 of them waiting for runners (the train's
  own cost line, Stage 348).
- **What held the runners.** Every job of the afternoon's runs was sampled every ten minutes, by when it was created,
  started and completed. GitHub's free Linux runners were all twenty busy from 16:20 to 17:40:

  | Time | Running | The train's jobs waiting | Remote shards running |
  |---|---|---|---|
  | 16:20 | 20 | 0 | 12 |
  | 16:30 | 20 | 2 | 14 |
  | 16:40 | 20 | 4 | 11 |
  | 16:50 | 20 | 1 | 6 |
  | 17:00 | 20 | 12 | 6 |
  | 17:10 | 20 | 22 | 7 |

  - The rest of the twenty were branches' commit gates (2 to 6), main's gates after a land (1 to 6) and main's
    verification (1 to 4).
  - Stage 364 has since made the commit gates take 4 shards while a train runs.
  - A remote run (`make remote`, `make remote-check`) still took up to eight at once, whatever waited.

## 2. The design

- **`tools/remote.py`'s `parallel_now`.** It runs in the remote build job, when the build ends. While a land train's
  gate runs or waits (`commit_gate.train_running`: `preland.yml` on `land/train*`, in progress or queued), the
  shards run `YIELD_PARALLEL` (3) at a time; otherwise all at once. GitHub's error, or no token, yields nothing and
  says so.
- **`remote.yml`:** the build job's output `parallel` is the shard matrix's `max-parallel`. The build job's step has
  `GH_TOKEN` (the workflow reads actions already).
- **The same work, longer:**
  - a remote run of eight shards whose train is under way takes some three rounds instead of one;
  - its session waits in the background (Stage 210), so no one waits on it at a keyboard;
  - a train's gate is what every queued stage waits on.
- **Not changed:**
  - the shards' plan, what they run, the run's files;
  - a run that started before the train keeps its shards (the matrix is set when the build ends).

## 3. Phases

| Phase | What | State |
|---|---|---|
| 378.1 | `parallel_now`, the build's `parallel`, `remote.yml`'s `max-parallel` | built |
| 378.2 | Live: run 48423150460, while trains eb663a0dc and e1639d785 gated: "a land train's gate runs or waits: 3 of the 8 shards at a time", `parallel=3`, three shards in progress and five queued | done |
| 378.3 | The user's sign-off ("Approved, land and proceed", 2026-12-09) | done |

## 4. Tests

- `tools/remote.py --self-test` (ctest `remote_self_test`):
  - a train under way: 3 of 8 at a time;
  - none under way: 8;
  - a run of 2 shards keeps 2, and none gives 1;
  - GitHub's error: 8.
- Live: 378.2.

## 5. Open

- **Main's own gates still take every runner they ask for.** Main's gate after a land took 6 of the twenty at 17:00,
  and its verification 1 to 8 between 16:40 and 18:20. They judge main; yielding them would delay a red's discovery.
  Left as they are.
