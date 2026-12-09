# TDD 357: a conflict the train would meet is said when the branch is queued (Stage 357)

The user, 2026-12-09: "There seem to be a lot of dev friction in general, try to analyze it and think of ways to
improve the dev cycle", then "Go with your recommendation". The idea is Bar's (another session's): "Train conflicts are
found only at train time (345 vs 349 in ui_flat.cpp). That cost a whole train cycle; a conflict check against queued
branches at `make land` time would have caught it at once."

**In short:** tooling only. Every digest, record and session stays as it was.

## 1. What was found

From the train's log, 12-07 to 12-09 (the friction analysis behind Stages 355 to 359):

- **Eight branches were left out of a train for a merge conflict:**
  - `tools/pass_budget.json` and `shader_budget.json`: three times (290 twice, 78 minutes; 330, 40 minutes);
  - `Makefile`: 311, 93 minutes;
  - `test_masks.cpp`: 268, 57 minutes;
  - `ui_compose.cpp`: 265, 8.4 hours (overnight);
  - `data/pace.json`: 340;
  - `ui_flat.cpp`: 345.
- **Each was found only when the train was made.** For a branch behind a running train that is 25 to 60 minutes after
  its `make land`; the session learned of it from the train's outcome, then merged main and queued again.
- **Some were between two queued branches, not with main** (345 against 349's `ui_flat.cpp`, both queued at once).
  The second was bound to conflict once the first landed, and that was knowable when it was queued.

## 2. The design

- **`queue_conflicts(tip, main, ahead)`** merges the way the train does, without a worktree:
  - The branch is merged with main (`git merge-tree --write-tree`, with the repository's merge drivers and
    attributes).
  - Then each branch queued ahead is merged in the queue's order onto main and the ones before it. A clean merge is
    made a commit no ref names (`commit-tree`, a probe). One that conflicts with those before is skipped, as the train
    leaves it out.
  - At each step the branch is merged onto the probe. The files new to that step are that branch's conflict.
  - The merge drivers' golden marks go to a scratch file (`CHEM_GOLDEN_MARK`), never the worktree's git directory.
- **`make land` checks before it queues.** A branch that would conflict is not queued and exits 1. It is told:
  - with main: the files, "merge main, then make land again";
  - with a queued branch: the files, which branch, "the train would leave it out once that one lands; wait for it to
    land, merge main, then make land again (the sign-off stands)".
  - `LAND_CONFLICTS=0` queues it all the same.
- **`make land-check`** (printed by every gate) adds a line for the queued branches.
- **Each branch checks against those ahead of it.** One queued after another checks itself against it, so every pair
  is checked once.

## 3. Measured

Against the live queue (stage-351, 354, 345, 353) on 2026-12-09, about a second a branch:

| Branch | With main | With the queued |
|---|---|---|
| stage-352 | none | stage-345: `tools/pass_budget.json`, `tools/shader_budget.json` |
| stage-319 | none | stage-345: `optics_scene.cpp`, `ui_compose.cpp`, both budgets |
| stage-353, 350, 341 | none | none |

Both conflicts are real ones the train would meet. The budgets' are what Stage 358 removes: budget files re-written,
not merged.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 357.1 | `merged_probe`, `queue_conflicts`, `conflicts_said`; `land` checks before it queues; `check` prints the queued branches' | built |
| 357.2 | The user's sign-off | |

## 5. Tests

`tools/land.py self-test` (ctest `land_self_test`), on a scratch repository:

- **Queue q1, q2 and q3.** q2 conflicts with q1, so the train leaves it out. A branch that conflicts only with q3 is
  said to conflict with q3 alone, not with q2.
- **A branch that conflicts with q1:** said as q1's.
- **An empty queue:** nothing.
- **A conflict with main** is said as main's, and not again as a queued branch's.
- **The lines** name main, the branch and what to do.

## 6. Open

- **A queued branch that moves on later** (Stage 355) is checked at its newer tip only when it is queued again.
- **Conflicts the drivers resolve** (`data/*.json` by `merge=tables`, the goldens by `merge=golden`) are not
  conflicts here either; their re-records happen on the train as before (Stage 359 takes those).
