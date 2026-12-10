# TDD 375: the tooling lane: a dev-cycle stage lands beside the game's trains (Stage 375)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): a landed stage's delay (the queue, the train's
CI, failed trains). Tooling alone: every digest, record and session as it was.

The user, 2026-12-09: "when anything changes about the train mechanism - it shouldn't run the full CI of shaders and
invariants and whatever, it's an orthogonal change. Find a way to make the trains take only stages which changed
something related to them, otherwise - they should be able to get on another train type or something which will merge
them faster."

## 1. What was found

- **The queue at 17:00 on 2026-12-09** held 13 branches.
  - Nine were dev-cycle stages (364–368, 371–374), which change only tools, CI and documents.
  - Train 452808dc3 carried six of them with three game stages (350, 362, 345), and 372–373 were stacked on it.
  - Each waited for the whole train's gate: its build, the Godot suite, every entry the game stages reached.
  - Each would also fall with any of the game stages' failures. Train 623d7599f's six failures, four of them 345's,
    cost its dev stages a culprit search and a halving.
- **A tooling stage's own gate is small.** With the impact map (Stage 305) its change reaches the tools' self-tests and
  the few entries that read the tools it changed. Its train still built everything, and waited for the game
  stages it rode with.
- **One train at a time.** The conductor ran one train (and one stacked on it) at a time. Where main moved while a
  train was gated, it made and gated the train again.
- **The cleaner took the stacked train's scratch.** `tools/worktrees.py` protected `train` and `train-dry` alone; the
  stacked train's `train2` counted as a merged worktree, so the cleaner could remove it.

## 2. The design

### What is the tooling's

A branch's change is taken from its merge base with main (`git diff main...tip`). It is the tooling's
(`lane_of_change`) where every file is one of these:

- under `tools/`, `.github/` or `docs/`;
- `Makefile`, `gates.sh`, `CHANGELOG.md`, `GAME_SPEC.md`, `CLAUDE.md`, `README.md`, `.gitignore` or `.gitattributes`;
- `native/CMakeLists.txt`, where the diff adds or removes only a tool's self-test (`add_test(NAME *_self_test COMMAND
  Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/*.py ...)`, its `set_property(TEST *_self_test ...)`), comments and
  blank lines (`cmake_self_tests_only`).

Everything else is the game's: the native code, data, benches, the Godot project, `run_tests_parallel.sh`.

- **Measured on the queue at 17:00:** 364–368 and 371–374 are the tooling's, including 364's and 365's CMakeLists lines.
  350, 362, 345 and 342 are the game's.
- **Kept on the game's lane:** `make land LANE=game` does it for one branch (the queue entry's `lane`).
  `LAND_LANE=game` in the conductor's environment does it for every branch, as before.

### Two lanes, side by side

- **One conductor, a thread a lane.** It is still one process holding `conductor.lock`, so every waiter's check of it
  holds. `conduct` runs each lane's round (`lane_round`) on a thread of its own: a train, the train stacked on it, and
  their settling. It starts a lane's round where that lane has branches queued and none under way.
  - Priorities (Stage 371) hold within a lane.
  - A branch carried by one lane's train is never taken by the other's.
  - Where main's tools changed under it (Stage 334), it starts no new train, and starts again once every lane's has
    ended.
- **The tooling lane's trains:**
  - land on `land/train-tools` and stacked `land/train-tools2`, so every reader of `land/train*` takes them as trains:
    CI's `gate.yml`, `ci.py`'s usage and train states, `dev_kpi.py`, the commit gate's yielding (Stage 364);
  - are made in `.claude/worktrees/train-tools` (`train-tools2`);
  - are gated on CI alone: no local tier and no culprit search here, since their scratch has no build (a failure is
    halved). CI's full gate runs what their change reaches.
- **One push of main at a time** (`PUSH_LOCK`): main is checked, pushed and its checkout moved by one lane at a time.

### When main moved under a train (`carried_over`, `remade_on`)

- **The verdict holds where:**
  - main moved by its versions alone; or
  - a game train, main moved by the tooling lane's files alone, and none of them is the train's own.
- **Where it holds**, the train is made again on the new main. It lands without a new gate if the same branches merge,
  and its merges differ from the gated ones only by main's change and the versions.
- **Otherwise** it is gated again, as before.
- **A tooling train is gated again over any game change:** its entries may read what the game's changed (a tool's
  rule, the data it checks).
- **What no gate ran:** a game train and a tooling train landed one over the other were not gated as one. A tool's new
  rule over a game stage's new data, say, is left to main's gate after the land (fixed forward, the user's policy).

### The cleaner

`tools/worktrees.py` keeps every train's scratch: `train`, `train2`, `train-tools`, `train-tools2`, the dry runs'.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 375.1 | The lanes (`lane_of_change`, `lane_of_entry`), each lane's refs and scratch, `conduct` a thread a lane, the tooling gate CI's alone | built |
| 375.2 | `carried_over`, `remade_on` in `settle` under `PUSH_LOCK`; `make land LANE=`; `make land-status`'s lane | built |
| 375.3 | `ci.py`'s `TRAIN_REFS`, `worktrees.py`'s scratch kinds | built |
| 375.4 | Live: the first tooling train beside a game train; a game train's verdict carried over a tooling land | |
| 375.5 | The user's sign-off ("Approved, land and proceed", 2026-12-09) | done |

## 4. Tests

- `tools/train.py --self-test` (ctest `train_self_test`), `self_test_375`:
  - **The lanes:** the paths; CMakeLists with a self-test, its labels, a comment, against a subdirectory or a binary's
    test; a tip that is not a commit; `LANE=game` and `LAND_LANE=game`; the refs and the scratch.
  - **`carried_over`:**
    - holds over versions alone, and over tooling files that are not the train's;
    - not over a game land, nor over a file both changed;
    - a tooling train not over a tooling or a game change.
  - **`remade_on`:** made again the same way it lands; a branch left out, nothing made, or a merge that differs
    (a re-recorded session) is gated again.
  - **The tooling gate:** no local tier.
  - **Side by side:** a tooling train lands while a game train is gated. A conductor that runs one lane at a time
    fails the test, and so does one that runs the tooling gate's local tier (both tried).
- `tools/worktrees.py --self-test`: a `train-tools2` scratch is the train's.
- `tools/ci.py --self-test`: train states with the tooling lane's refs.
- The existing conductor tests (errors, restarts, stacking) pass on the threads.

## 5. Open

- **`settle`'s carried-over landing is not tested whole:** its push and checkout would run here. Its parts are tested.
- **The tooling gate still runs the Godot job** wherever `.github/` or the Makefile changed (`gate.yml`'s Godot key
  holds them), beside the build.
- **The gain is not yet measured:** `make kpi` after a day of the two lanes.
