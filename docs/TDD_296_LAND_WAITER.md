# TDD 296: a land's waiter hears its outcome (Stage 296)

Reported by peer session fe on 2026-12-08: `make land` never returned after its branch landed. Seven `land.py land`
processes had been waiting 1.5 to 19 hours. The user's standing word for the landing track ("Approved, land 292 and
proceed") covers fixing it.

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. What was found

- **The record went before its waiter read it.** `make land` queues the branch and then polls the branch's state file
  every 15 s for the train's outcome (`train.wait_for`, Stage 276). Right after a land, the conductor starts
  `land.py refresh` in the background. Since Stage 119 the refresh has forgotten every merged branch's record at once
  (`refresh_plan`), and that includes the branch that just landed. The waiter then read `{}`, never saw an outcome,
  and slept for ever.
  - **Who was hit:** every land that found a conductor already running. A land that started its own conductor
    returned earlier, while the record was still there. On 2026-12-08 the stuck waiters were for 287, 290 (twice),
    256 and 292. All of those branches were on main.
  - **The same forgetting** emptied `make land-status`'s "last day's outcomes" and the banner's "landed" line for
    every landed branch.
- **A train lost.** Stage 288's train (`d66145154`, 2026-12-07 22:27) went to CI, and then 288 left the queue between
  22:27:14 and 22:28:27. `queue.log` has no note of that, so the writer predates Stage 285's notes, which means a
  worktree on old tools. `train.log` has no outcome either. Its record stayed "on its way", and its waiter could not
  tell this case from a long CI run.

## 2. The design

- **A train's outcome is kept for a day** (`land.recent_outcome`, `OUTCOME_KEEP_S`). The refresh no longer forgets a
  record that holds a final or running train outcome from the last 24 h, even when its branch has merged or its tree
  is gone. That covers both of the refresh's paths: a record with a worktree and a record without one. After a day it
  is forgotten as before. A kept, merged record is not pre-landed again.
- **The waiter checks main** (`train.wait_for(b, since, tip)`, `landed_tip`). While its record holds no outcome newer
  than the wait, a queued tip that is already in `main` or `origin/main` counts as landed. The waiter says so, with
  main's commit, and returns 0. This holds whatever forgot the record.
- **A lost train is said** (`conductor_runs`, `in_queue`). The waiter treats its train as lost if, on two polls in a
  row (about 30 s), the branch is out of the queue, no conductor holds `conductor.lock`, no outcome has been written,
  and the tip is not in main. It prints `its train was lost ... make land again` and returns 1. Two polls, not one,
  allow for the moment between a landed branch leaving the queue and its record being written.

## 3. Tests

- **`land_refresh`** (`tools/land.py self-test`): a landed record from a minute ago is kept, whether its branch merged
  or its tree went; one from two days ago is forgotten; and neither is pre-landed again.
- **`train_self_test`:**
  - a record that is gone, then old, then on its way, then landed is waited through to the landing;
  - a gone record with the tip in main is a land at main's commit;
  - a lost train returns 1 after two polls, and a conductor seen running in between resets the count;
  - a final outcome of its own ("failed") is believed before main is checked.

## 4. Measured

- **The hung waiters on 2026-12-08:** 15142 (19 h), 12998, 45649, 73212, 78558, 95943 (this session's 292) and 2986.
  Every branch but 288 was on main. Each owner was told and stopped their own.
- **Stage 288:** its branch is not on main, and 0a was told to land it again.

## Open

- **Who took 288 out of the queue** is not known. The writer left no note, so it ran tools from before Stage 285.
  Stage 292's banner now tells such worktrees to merge main. 0a found that the train's CI run (47935114349) was
  cancelled: a cancelled run with its branch dequeued points at a second conductor, or a land on old tools that pushed
  `land/train` over it.
