# TDD 628: alarms with owners, put to the Inbox (Stage 628)

**In short:** what has waited too long now reaches the Inbox and its owner without anyone having to notice it.

| Alarm | When | Owner |
|---|---|---|
| A known failure on main | open past 3 h (`ALARM_KNOWN_H`) | the stage that landed between the last passing run and the first failing one; one of several, to bisect; or Dev |
| A branch left out of the queue | past 3 h (`ALARM_OUT_H`) and not queued again | that branch's session |

How an alarm is delivered:
- **To the Inbox:** each alarm is put to it once, as a question naming the owner, the claim's session and worktree,
  how long it has held, and the run.
- **To the owner:** while the alarm holds, every make in the owner's worktree says it (`!! alarm (yours...)`).
- **Again:** an alarm the Inbox answered is put again after 12 h (`ALARM_AGAIN_H`) if it still holds.

The check runs at every make, at most once in 10 minutes on the machine. It asks GitHub nothing itself: it uses main's
known failures as the conductor last read them, and reads them afresh (once an hour at most) only when they are older.

`make alarms` lists what holds; `CHECK=1` runs the check now. No behaviour of the lab changes, and no record does.

This is item 2 of the dev-cycle backlog the user approved through the Inbox (2026-12-20), extended by the Inbox's order
after the KPI: branches left out of the queue as well as main's known failures.

## 1. The baseline: the KPI before (24 h to 2026-12-20 11:52)

`make kpi` read 5.05 h wasted per landed stage over 28 landed. Of that:

| Part | Per stage | Breakdown |
|---|---|---|
| delay | 2.51 h | left out after a failed train 36.2 h; the queue 23.5 h; failed trains 5.7 h; CI past its floor 4.7 h |
| CI | 1.59 runner-h | |
| local | 0.60 h | |
| main red | 0.35 h | |

"Left out after a failed train" is the largest part of the delay: branches that went out of the queue and sat until
their session noticed. A known failure on main costs every train the time it takes to see past it, and costs each
session that reads it the time to work out whose it is. Both waited on someone noticing. This stage makes them say so
themselves. The next KPI reading after it lands shows the effect on "left out" and "main red".

## 2. What it does

`tools/alarms.py`:
- **`known_alarms`**: main's known failures (`ci.known_failures`, as `tools/train.py main_known` reads them), grouped by
  the run that first failed them. Those past `ALARM_KNOWN_H` become one alarm per group. Each says:
  - the entries;
  - the workflow and the tree;
  - how many hours, and how many lands since;
  - where it last passed, and the run.

  The owner is the stage landed between the last pass and the first failure. Several stages make "one of N stages
  landed between ... (bisect)". When none landed between, the owner is Dev (a runner's or the tooling's failure).
  When no run read passed it, the owner is also Dev, with the stage still to be found.
- **A newer run waited for** (the Inbox's tuning, after requests 39 and 40). While the failure's workflow runs, or
  waits to run, on a main newer than the failing run's commit (`pending_run`: one question through the shared reader;
  `ci.known_failures` now keeps that commit as `run_sha`), its alarm waits for that run's verdict. A land since may be
  the fix. It waits while that run is younger than `PENDING_MOST_H` (6 h): a run stuck longer is no answer. With
  this, 39 and 40 would have waited for run 50625227865, which carries 606. (Alarm 56, 2026-12-20 18:35: the hold
  was first counted from the failure, 9 h at most, and a 12-hour-old failure was raised while its newer run
  50633698908, which carries 606, had run 4.7 h. The hold now counts from the newer run's start; `pending_run` gives
  it.)
- **`out_alarms`**: a branch whose train ended it with `failed`, `conflict`, `records`, `version` or `stopped`, out
  between `ALARM_OUT_H` and three days, and not queued again.
- **`check`**: at most once in `CHECK_EVERY_S` (10 minutes) on the machine, under a lock that a make never waits on.
  - It reads the queue, each branch's outcome, the claims, and main's known failures. The conductor keeps those in
    `land/main_known.json`; they are read afresh through the shared reader only when over an hour old.
  - It keeps the alarms that hold in `land/alarms.json` and drops those that no longer hold.
  - It puts each alarm that is due to the Inbox: new, or answered over `ALARM_AGAIN_H` ago and still holding. An
    alarm is a question (`inbox.ask(kind="question")`), asked from the owner's worktree where it has one, so that
    worktree's inbox banner says the answer.
- **`banner`**: in a worktree whose branch owns an alarm, every make says it.
- **Hooks:** `tools/train.py banner` (every make) calls `alarms.check`; it never fails a make, and does not run on
  GitHub's runners. `main_known` keeps what it read for the check (`alarms.note_known`).

## 3. What was checked

- `alarms.py --self-test`:
  - main's failures grouped by their first failing run;
  - one younger than 3 h not raised;
  - one stage, several (bisect) and none (Dev) as owners, with the claim's session, and lands since;
  - a branch out 4 h raised; one queued again, one out 1 h, one landed and one out over three days not raised;
  - `check` raises each once, and not again within 10 minutes or while the Inbox has it open;
  - one answered lately is not raised again; after 12 h, one that still holds is;
  - one newly past 3 h is raised;
  - the owner's banner says its own;
  - an alarm that stops holding is dropped;
  - main's failures are read afresh only past an hour.
- `train.py --self-test`: no alarm state written to the machine's folder.
- **Live, on 2026-12-20 at 15:25** (the check ran at a make in this worktree before the sign-off), two alarms went to
  the Inbox:
  - request 39: main's sanitizers fail 178 entries for 8.8 h since bb8bc1baa, the flame table's stack overflow, which
    Stage 606 fixed at 12:06 with main's next sanitizer run still pending. Owner: one of 13 stages landed between.
  - request 40: `lab_tests.threaded.13` under ASan for 3.6 h. Owner: Dev, since no run read passed it.

  Both are Dev's, and the Inbox was told. No branch was out of the queue past 3 h.
- After the tuning, the same check at 15:35 held both: main's sanitizers were running on a main with 606
  (`pending_run` true). The self-test covers it: one whose workflow runs again waits, and after 6 h it is raised.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 628.1 | Main's known failures past 3 h: an alarm with its owner, to the Inbox and the owner's worktree | done |
| 628.2 | A branch out of the queue past 3 h: the same | done |
| later | The KPI read again after a day with it: "left out after a failed train" and "main red" against §1 | open |
