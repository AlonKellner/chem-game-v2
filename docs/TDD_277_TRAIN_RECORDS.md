# TDD 277: records re-made on the train, and each session told (the merge train, part C)

The user (2026-12-07): "better automations, locking, syncing and ordered control to make sure that no time is wasted
and all features from all parallel sessions land as quickly as possible". Stage 275 cut CI's waste, Stage 276 made
lands a queue and a train; this stage takes the train's last two stops: a branch left out only because main moved its
sessions' records, and a session that learns its branch's outcome only by asking.

## 1. What it replaces

- **Records.** A session's record is a digest after every command: two sides that each changed one differ on every
  line, and the merge driver (`tools/merge_golden.sh`) keeps ours and marks the file. A pre-land re-made such
  records on the merged build where every reading was one side's (or within its instrument's resolution); Stage
  276's train left such a branch out (`records`), its session to run `make pre-land` and queue it again: a train's
  wait, for nothing the user is asked.
- **Notices.** `make land` waits for its outcome and prints it, but a session that queued with `LAND_WAIT=0`, or
  whose wait ended (a lost shell, a context's end), learned of a land or a failure only from
  `tools/train.py queue`.

## 2. The change

- **Records on the train** (`tools/train.py` `make_train`): where a branch's merge onto the train's tip marks
  sessions' records, the sessions are played on the train's own build (`tools/land.py` `rerecord`, its main side
  the train's tip: `main_rev`) and, every reading the train's or the branch's or within its instrument's resolution
  of one, re-recorded in a commit of the train (`Stage N: the sessions re-recorded on the merged build`). A reading
  beyond: the branch is left out as before (`records`), what moved in its outcome, the user's approval asked
  (`make pre-land APPROVED=1` on the branch).
- **Every make says the outcome** (`tools/train.py banner`, the Makefile's `_train_banner`, 65 ms): in a worktree
  whose branch has a train's outcome of the last three days:
  - landed: once (`!! land: stage-N landed at HH:MM (main at ..., with ...): the worktree can go`), then marked said;
  - a conflict, a records' move or a failure: at every make while the branch stands at the tip it was queued at,
    with its hint (`!! land: stage-N not landed (conflict, HH:MM): merge main in by hand ... [files]`); once the
    branch moves on (its fix), nothing.
- **`make land-status`**: the queue, the conductor's last lines while a train is on its way, and the last day's
  outcomes (landed with its run, left out or failed with its hint).

## 3. Verification

- `tools/train.py --self-test` (ctest `train_self_test`): the banner's cases (a land said once, a conflict while the
  branch stands, not once it moved, not after three days, nothing while on its way).
- A dry train (`LAND_MAIN=dry/main`, `make_train` alone: no CI run spent): `dry/main` with one line of
  `bench/sessions/demo.jsonl` changed, a branch with another: its merge marked the record, and

| what | result |
|---|---|
| the train's build and the sessions played | 15 s (the build from the shared compiler cache) |
| the record re-made | `Stage 911: the sessions re-recorded on the merged build`, the branch carried, `Merge Stage 911` |
| the train's tip's records against main's | the same bytes: the tip differs from main by the branch's own file alone |

## What was done

| phase | what | state |
|---|---|---|
| 1 | `rerecord(main_rev=)`; the train re-records within resolution | done |
| 2 | `tools/train.py banner` at every make; `make land-status` | done |
| 3 | the dry train with a marked record | done |
| 4 | docs: WORKFLOW "Landing", CLAUDE.md, ARCHITECTURE, CHANGELOG | done |
