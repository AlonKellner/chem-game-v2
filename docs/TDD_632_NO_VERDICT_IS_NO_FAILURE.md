# TDD 632: a train with no verdict from CI is queued again, not failed (Stage 632)

**In short:** the conductor treated a train whose CI run was still going at the end of its 90-minute wait as a
failed train. Now that run is waited for while it makes progress; when it stops making progress, or after 4 hours, the
train's branches go back to the queue as they were. A fix forward, asked by the Inbox (2026-12-20): "build it next,
before (b)".

No behaviour of the lab changes, and no record does.

## 1. What happened (2026-12-20, train.log and run 50642261268)

- **The train:** Stage 626's tooling train 7634aab3b was pushed at 15:13.
- **The run waited for runners:** its build ended at 15:37, and its eight shards started between 15:44 and 16:26 as
  runners came free.
- **The conductor gave up:** at 16:43, 90 minutes after the push (`LAND_CI_WAIT_S`), it had no verdict. `ci_gate`
  returned the state it had ("running"), and `settle` takes any state that is not "ok" as a failure: "stage-626:
  failed alone: out of the queue". The stacked train 679ad41a5 (Stage 627) was unstacked behind it.
- **There was nothing to fail:** the run's one failure was shard 1's `lab_tests.rest.8`, main's known failure. The
  conductor lets a train pass past that once it reads a failed run (679ad41a5's own run was passed past it at 16:37).
  626 was queued again by hand.

This is the KPI's biggest item, "left out after a failed train" (TDD 628's baseline: 36.2 h in a day): a branch put
out by no fault of its own waits for its session to notice and queue it again.

## 2. What changes (`tools/train.py`)

- **The wait's end (`ci_gate`).** A run still queued or running at `WAIT_S` is waited for while its jobs keep
  finishing: `jobs_done(run)` (the latest attempt's completed jobs), looked at every `JOBS_LOOK_S` (5 min). It ends
  when no job has finished in `CI_STALL_S` (30 min), or at `CI_HARD_S` (4 h from the push). Then it returns
  "timeout", logged with which limit ended it.
- **A timeout settles as no verdict.** `settle` cancels the run, sets every branch's outcome to "queued" (with the
  run's address in its hint), leaves each in the queue as it was, and notes the timeout. No branch is failed and no
  train is halved.
- **Repeats are told.** `timed_out` notes each timeout (`land/timeouts.json`). A second within 24 h asks the inbox
  (`inbox.ask(kind="question")`: the runners short, or the limits too tight).
- **A failed run's failures are read again when unread.** When `ci_forgiven` could not read the failures (GitHub did
  not answer; `UNREAD`), the conductor polls again up to `FORGIVE_TRIES` (3) times before the train is failed. A run
  that failed only on main's known failures is the train's pass. A failure read once and not forgiven is still the
  train's at once.
- **The Inbox's question,** "a known failure passed at the first read?": it already was. The state is the verdict
  job's, which ends after every shard, and `ci_forgiven` runs at the first "failed" read; 679ad41a5 was passed then.
  Only an unread first read failed the train, and that is the retry above.

## 3. What was checked

- `train.py --self-test`, with the new `self_test_632`. It fakes the clock, CI's states and the run's jobs:
  - a run running past the wait, its jobs finishing at each look: waited for, then "ok", where before it was a
    failure at 100 s;
  - no job finished within the stall: "timeout";
  - jobs still finishing but past the hard limit: "timeout";
  - GitHub unable to say the jobs: "timeout" after the stall;
  - a failed run unread at first, forgiven at the second read: "ok";
  - read and not forgiven: "failed" at once;
  - never read: "failed" after `FORGIVE_TRIES` more reads;
  - `settle` on a timeout: the run cancelled, both branches "queued", nothing else run (flakes not noted, no
    halving);
  - `timed_out`: the first noted, a second within the day asks the inbox, one after a day does not.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 632.1 | A run still going at the wait's end waited for while its jobs finish, to a hard limit | done |
| 632.2 | A timeout queues the train's branches again as they were; a second within a day asks the inbox | done |
| 632.3 | A failed run's unread failures read again before the train is failed | done |
