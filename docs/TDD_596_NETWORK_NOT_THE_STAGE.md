# TDD 596: a train failed by GitHub's network is run again (Stage 596)

Looked for at the user's "Please do" (2026-12-19: the KPI measured again, the next bottleneck looked for). T-DEV;
corrects Stage 415's reading of a run that failed on its runners, and Stage 499's early end of a run.
**In short:** no behaviour of the lab changes, and no record does. A train that GitHub's network failed runs its failed
jobs once more and settles on that, as Stage 415 meant; its branch no longer leaves the queue.

## 1. What was found

- **The KPI (2026-12-19 21:10):** 72 h, 6.46 h wasted a landed stage (42 landed): 90 h of it stages out of the queue
  after a failed train, 47 h main red, much of both while the Mac slept (its lid shut from 23:58 to 18:13).
- **Of the 9 trains that failed in 72 h, 8 failed on their stages' own entries.** The ninth, run 50376051039 (2026-12-18
  19:53, Stage 572 alone), failed on GitHub's network: every shard's checkout ("RPC failed; curl 56 GnuTLS recv error",
  "bad pack header"), the `kept` job's checkout, and the Godot job's download of Godot. No entry ran.
- **Stage 415 re-runs such a train, and did not.** `ci.run_failures`' `infra` read it as the branch's:
  - the Godot job's step `Godot` (its download) is not in `SETUP_STEPS`, so it was "other";
  - a job other than a shard that failed making its runner ready (`kept`'s checkout) counted as "other" too, where
    TDD 415 §2 says any job;
  - Stage 499's early end (`build_failed`) read the Godot job's failure as a build's and cancelled the run; the jobs so
    cancelled counted as "other" as well.
- Stage 572 left the queue (`failed alone`) and was queued again the next day: a day out for nothing of its own.
- Since Stage 415 (12-12), of the 421 runs `ci_failures/` keeps, this is the only one with no entry failed, a runner's
  step failed and `infra` false.

## 2. The design

- **The Godot job's download is a runner made ready** (`tools/ci.py`'s `SETUP_STEPS`: `Godot`). So Stage 499 no longer
  ends a run for it (`train.py`'s `build_failed`), and `infra` reads it as the runners'.
- **Any job that failed making its runner ready counts as the runners'**, not a shard's alone (`run_failures`: `ready`).
- **A job cancelled counts against nothing**: it was cancelled by a failure beside it, or by the train. A run is the
  runners' only where some job failed making its runner ready (`ready > 0`), so a run cancelled whole (superseded)
  never is.
- **Godot's download is tried again** (`curl --retry 5 --retry-all-errors --retry-delay 10`; gate.yml, smoke.yml,
  release.yml): a moment's loss of the network costs the job some seconds, not the train.

## 3. What was checked

- `tools/ci.py --self-test` (ctest `ci_self_test`): run 50376051039's jobs as they were are `infra`; a build failed at
  "Set up job" is; the Godot job's download beside a build's real failure is not; a run cancelled whole is not; a
  setup failure beside a failed entry is not. The first two fail on the old reading (checked: the old rule with the
  new cases), the rest hold what it read already.
- `tools/train.py --self-test` (ctest `train_self_test`): `build_failed` ends no run for the Godot job's download.
- The new reading of GitHub's own records: run 50376051039 `infra`; runs 50533418222 and 50199948311 (two of the 8 real
  failures) not, with their 2 and 5 entries failed.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 596.1 | `SETUP_STEPS` with the Godot download; `run_failures`' `ready`, cancelled jobs counted against nothing | done |
| 596.2 | the self-tests: 2026-12-18's run, a build's setup, a cancelled run, a setup failure beside an entry's | done |
| 596.3 | Godot's download retried (gate, smoke, release) | done |

## 5. Open

- 596.4 (after the land): the next network failure on a train is re-run, its branch kept in the queue
  (`train.log`: "CI failed making its runners ready").
