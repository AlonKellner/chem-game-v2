# TDD 486: CI's cost counts only the jobs a runner ran (Stage 486)

The user, 2026-12-14: "Look for another dev-cycle bottleneck". The KPI (`make kpi`) is the target, so it is checked
first.

T-DEV. **In short:** no behaviour of the lab changes, and no record does. `tools/ci.py usage`, and with it the KPI's
CI part, counts a job's minutes only where a runner ran it.

## 1. What was found

- **Main's gate looked cancelled after an hour.** In `main.yml`'s runs, `main (full) / build-linux` was cancelled 11,
  36 and 65 minutes after it started (runs 49377627479, 49342440461, 49350215602). Those jobs have no runner and no
  step. They waited in the `main-full` concurrency group behind the gate before them, and a newer land replaced them.
  GitHub gives such a job a start and an end, and `ci.jobs_of` counted the time between as runner-minutes.
- **Over the KPI's 72 hours to 2026-12-14 20:15**, of 682 completed runs:

  | Workflow, conclusion | Counted, no runner | Ran on a runner |
  |---|---|---|
  | main.yml, cancelled | 18.2 h | 16.4 h |
  | remote.yml, cancelled | 12.8 h | 1.2 h |
  | main.yml, success | 4.4 h | 38.9 h |
  | stage.yml, cancelled | 0.4 h | 1.2 h |
  | **All** | **35.9 h** | |

- **What was called waste was mostly these.** The KPI gave main 17.7 runner-hours of waste and remote 13.0; nearly
  all of it was jobs that waited in a concurrency group and cost nothing.

## 2. The design

- **`ci.ran(job)`:** a job ran where it has a runner (`runner_id`, `runner_name`) or a step.
- **`ci.jobs_of`** keeps only such jobs. Its kept file takes a new name, `ci_usage/<id>.v2.json`. The cache is shared
  by every worktree, and a tree not yet merged with main keeps reading and writing the older `<id>.json` as before.
- **Not changed:** `run_cost`, a train's cost by its path. A train's run is not left waiting in a concurrency group.

## 3. What was checked

- `tools/ci.py --self-test` (`self_test_486`): a cancelled job with no runner counts no minutes; a cancelled job that
  ran counts as waste; a file in the older form is not read; a file in the new form is read and GitHub not asked again.
- `tools/dev_kpi.py --self-test`.
- **The KPI over the same 72 hours (`tools/dev_kpi.py --hours 72`), before and after:**

  | | Before | After |
  |---|---|---|
  | KPI, hours wasted per landed stage | 2.332 | **1.879** |
  | CI runner-hours in all | 488.4 | 455.7 |
  | CI bought nothing (runner-hours) | 61.0 | **30.1** |
  | of it cancelled | 34.1 | 3.2 |
  | main's waste | 17.7 | 0.0 |
  | remote's waste | 13.0 | 0.2 |

- **What remains of CI's waste:** failed trains (19.3 runner-hours) and superseded pre-lands (7.6). The KPI's largest
  part is now the delay (1.11 h a stage), most of it one stage left out after a failure for 35.7 hours (stage-404).

## 4. Open

- **486.1:** `make kpi-trend` shows a step down at this stage's land. It is the measure corrected, not the cycle made
  faster.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Found: jobs with no runner counted | done |
| 2 | `ci.ran`, `jobs_of` and its kept file | done |
| 3 | The KPI before and after | done |
| 4 | Docs; TDD 477's 477.1 corrected | done |
