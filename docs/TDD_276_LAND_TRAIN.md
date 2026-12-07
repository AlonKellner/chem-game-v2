# TDD 276: the land queue and its train (the merge train, part B)

The user (2026-12-07): "I want better automations, locking, syncing and ordered control to make sure that no time is
wasted and all features from all parallel sessions land as quickly as possible", "prioritize reducing CI resource
usage waste and not just merge speed, both are important", and on the plan: "go with halving". Stage 275 cut what
CI spent on nothing; this stage changes how a stage lands; Stage 277 re-records on the train and tells the sessions.

## 1. What it replaces

Until now a land was one branch at a time, each on its own gate:

- `make pre-land` merged main into the branch and waited for CI's full gate on `land/<branch>` (15 to 30 min).
- `make land` took the landing lock, landed, and started `refresh`: every other branch's pre-land made again on the
  new main **and pushed to CI again** (each a full gate).
- Two sessions signed off at once: the second's gate, passed minutes earlier, was on an old main: it waited for a
  new one. Five ready branches made five lands, one after the other, each a full gate after the land before it, and
  each land made the others' runs again: 2026-12-05 to 07, 102 runner-hours of pre-lands passed on merges that never
  landed (TDD 275 §1), and sessions waited their turn.

## 2. The change

- **The queue** (`tools/train.py`, `~/Library/Caches/chem-game-v2/land/queue.json` under `queue.lock`, every
  worktree's): `make land`, after the sign-off check, pushes the branch, puts it in the queue (its tip as signed
  off; a branch queued again replaces its place's tip) and starts the conductor if none runs. It then waits for its
  branch's outcome (`LAND_WAIT=0`: returns at once). `python3 tools/train.py queue`: the queue, each branch's outcome
  and hint, the conductor's last lines.
- **The conductor** (`tools/train.py conduct`, one at a time: `conductor.lock`; its log `land/train.log`): while the
  queue holds branches, a **train** of them all:
  - built in a scratch worktree (`.claude/worktrees/train`) on main's tip, each branch in queue order merged as a land
    alone makes it: `Stage N: main merged` (with the drivers), its version (CHANGELOG's heading, GAME_SPEC's line, the
    next after the branch before it), `Merge Stage N: ...`;
  - a branch that conflicts (with main, or with a branch before it in the train), or whose merge marks sessions'
    records for re-recording, is **left out** with its reason and hint (Stage 277 takes the re-records onto the
    train); the others go on without it;
  - the train's fast tier (the commit level's, as a pre-land's), then **one CI full gate** on `land/train` for all of
    them; none at all where a passed run's tree differs from the train's only by the version lines (a train of one
    whose own pre-land passed: `passed_before`);
  - **passed**: main and each branch at its merge pushed at once (`git push --atomic`, `--force-with-lease` on the
    main tip the train was made on), the primary checkout fast-forwarded, the verifier told, the other branches'
    pre-lands refreshed locally;
  - **failed**: **halved**: the first half (`max(1, n // 2)`) is made and gated alone next, the rest waits for the
    train after it. A branch failing alone has its failed jobs run once more (`gh run rerun --failed`: a runner's
    failure is not the branch's), then leaves the queue with its log's command;
  - main moved meanwhile (a `LAND_TRAIN=0` land): the train is made again on it.
- **A refresh pushes nothing to CI** (`tools/land.py` `ci_push` under `LAND_REFRESHING`): its local merge and fast
  tier still say early whether a branch merges clean, and the train's gate is the one a land waits for.
- **`LAND_TRAIN=0`**: the land as before, one at a time (for a change to the train's own tooling, as this stage's
  land; or the conductor's trouble). `LAND_MAIN` and `LAND_STATE_DIR` (a dry run: a train onto another ref, its own
  queue and states; the branches not pushed).

### What a land costs now

| | before | the train |
|---|---|---|
| CI full gates for k ready branches | k, one after the other, plus the refreshes' | 1 (a failure: about log2 k more) |
| a session's wait once signed off | the lands before it, each a full gate | the train it joined |
| a ready branch after another lands | its pre-land made and pushed again | made again locally |

## 3. The dry run

On a main of its own (`LAND_MAIN=dry/main` from main's f88fac21f, `LAND_STATE_DIR` a scratch directory, real CI on
`land/train-dry-main`), throwaway branches each a stage's shape (a commit, a CHANGELOG entry, a sign-off):

| train | branches | expected | what happened |
|---|---|---|---|
| 1 | 901, 902 (good) | one gate, both landed | one CI gate (2.5 min: the result cache), both landed at once: `Merge Stage 901`, `Stage 902: main merged (Stages 901)`, `Merge Stage 902` |
| 2 | 903 (a failing self-test), 904 (good), 905 (conflicts with 901) | 905 left out; 903 and 904 halved: 903 fails alone, 904 lands | 905 left out at once (`conflict`, its file and hint); 903+904 failed on CI (2.5 min), halved; 903 alone failed in the local tier, out of the queue; 904 alone passed CI and landed, 22 min after it was queued |

What the dry run changed:

- **The train waited for CI's queue** (at most 10 min while over 6 runs were queued or running): `ci.py queue`
  counts the running too, so with a few sessions at work it always waited, and for nothing: GitHub queues the run
  as it would later, and the train is the run every land waits for. Removed.
- **The local tier waited 5 minutes for slots** (another session's land held them) before it was left to CI, in
  each train. A train's local tier now waits at most a minute (`LAND_TRAIN_SLOTS_WAIT_S`, `tools/slots.py`'s
  `SLOTS_WAIT_MOST_S`): it saves CI a run where a failure shows cheaply, never time where the machine is busy.
- Each train's local tier has its own log (`land/train.gate.<tip>.log`, a week's kept): the next train's had hidden
  903's. A branch failing in the local tier is told its log, not a CI run's command.
- `tools/train.py queue` shows the last day's outcomes beside the queue (landed, left out, failed, with the run or
  the hint).

## 4. Open

- Stage 277: re-records within resolution made on the train; the sessions told of their outcome; `make land-status`.

## What was done

| phase | what | state |
|---|---|---|
| 1 | `tools/train.py`: queue, conductor, train, halving, rerun, atomic land; self-test (ctest `train_self_test`) | done |
| 2 | `tools/land.py`: `make land` queues (`LAND_TRAIN`), a refresh pushes nothing, `LAND_STATE_DIR` | done |
| 3 | the dry run on `dry/main` with real CI; its four fixes | done |
| 4 | docs: WORKFLOW "Landing", ARCHITECTURE, CHANGELOG | done |
