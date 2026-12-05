# TDD 192: CI in shadow beside the local gates (Stage 192)

The redesign's T-DEV-8 (`docs/roadmap/REDESIGN.md`), the fourth of the stages that move every gate but the GPU's off
the machine (Stage 191: the gates brought up on GitHub's runners; Stage 193: the switch). **No behaviour changes**:
nothing the game does, and nothing a land passes, moves. GitHub's runners gate every push beside the local gates;
the local gates still decide, and the two verdicts are logged side by side until the switch.

## The request

The user, 2026-12-04: move every flow that needs no GPU to GitHub Actions; a land waits for the full release suite
on CI at the pre-land's merge, the sanitizers run on CI after the push to main, the commit gate runs on CI at every
push. The plan (approved the same day): first in shadow, the verdicts compared over ten lands or a week, then the
switch.

## The design

- **The triggers** (`.github/workflows/`), each calling Stage 191's `gate.yml`:
  - `stage.yml`: a push to any branch but main and `land/**`: the commit gate, the check `gate (commit) / verdict`.
    A job on Linux waits three minutes first, and a newer push cancels the run, so a burst of pushes runs once. A
    commit main already holds (`make land` pushes the landed branch) runs nothing.
  - `preland.yml`: a push to `land/<branch>`: the full release gate and the Godot host's suite on the pre-land's
    merge, the check `gate (full) / verdict`.
  - `main.yml`: a merge to main. `tools/ci.py landed` finds the pre-land run that passed on what landed (the branch's
    tip or the few commits before it, main differing from it only in `CHANGELOG.md` and `GAME_SPEC.md`; a run
    still going waited for, 40 minutes at most). The full gate then starts from that run's gate state (gate.yml's
    `state-run`: the verdict uploads its state as an artifact too), so it runs only what the version changed, and
    saves main's compiler caches and gate state, which every branch's run starts from. Then the sanitizers' short
    tier on two shards. The checks `main (full) / verdict`, `main (asan) / verdict`.
  - `verify-main.yml`: every two hours, the sanitizers' full run (five shards) on main's tip once main has been
    quiet half an hour and that commit is not verified yet; on Sundays every entry with the result cache off
    (gate.yml's `cache`). The check `asan (full) / verdict`.
  - `dispatch.yml` (was `ci-bringup.yml`): by hand only. `determinism.yml`: after every land, never a gate.
- **Actions' caches are a branch's own and main's**: a run reads its branch's and main's, never another branch's.
  So only main's runs save the compiler caches (a branch's would evict main's from the repository's 10 GB), and main's
  run cannot read the `land/<branch>` run's gate state from the cache: it takes it from that run's artifact.
- **The Godot host's suite only when its inputs changed** (gate.yml's `godot-key`, on Linux): a key of git's trees of
  `native`, `engines`, `data`, `.github`, the Makefile (not `tools/`: neither `make native` nor the suite reads it) and `run_tests_parallel.sh` (a submodule's commit is
  in its parent's tree); the suite runs when no marker of that key is in the cache, and saves one when it passes.
- **Shadow** (`tools/land.py`, `LAND_CI=shadow`, the default):
  - `pre_once` pushes its merge to `land/<branch>` (`ci_push`, forced: a later pre-land replaces it) before the
    local fast tier runs, and logs the local verdict (`note_shadow`) to `ci_shadow.jsonl` beside the pre-lands'
    states.
  - A refresh (after another stage's land) pushes only while CI's queue holds fewer than `LAND_CI_QUEUE_MOST` (3)
    runs: six waiting branches would otherwise each start a full gate at every land.
  - `make land` deletes `land/<branch>` (a run on it goes on) and prints the comparison's last line.
  - `LAND_CI=0` pushes nothing.
- **The comparison** (`tools/ci.py compare`, `make ci-compare`): the log folded by commit, each local verdict beside
  CI's check on the same merge (and its minutes, the run's creation to its end), and main's local verification
  (`verify/status.json`) beside `main (full) / verdict`. Exits 1 on any disagreement.

## Measured

| | |
|---|---|
| A branch's first push (`stage.yml`, the commit gate; no compiler cache: main has saved none yet) | push to verdict 17 min: debounce 3, build 5, shards 2 (four), the Godot suite 13 (its extension cold) |
| Its next push (docs only) | 15 min: build 7, the Godot suite skipped (its marker), four shards of about 25 s each, which waited for runners behind the pre-land's jobs |
| Then with shards for the work (`GATE_SHARD_S`, 240) | one shard of 19 entries (6 s planned, 33 s on the runner) |
| The pre-land's full gate on its merge (`preland.yml`, the first on `land/stage-192`: 1,688 entries to plan) | push to verdict 24 min: build 7, shards 11 to 14 (four; one started 3 min late in the queue), the Godot suite 13 |
| Its second (the branch's gate state restored: 21 entries) | 14 min: build 8, one shard 1.3, the Godot suite 13.5 (cold) |
| The local pre-land beside them | 71 s and 66 s, both ok; `make ci-compare`: 2 with both verdicts, 0 disagree |

What sets the time now is compiling: no compiler cache reaches a branch until main's first run (this stage's land)
saves one, and godot-cpp's 1,222 units compile cold in every Godot job. The bring-up's warm build was 2 minutes and
its warm Godot job about 2.

## Exit criteria (for Stage 193's switch)

From the plan: ten lands or a week in shadow; no failure on CI that the local gates do not explain; the pre-land's
full gate on CI at most 45 minutes at the 90th percentile; the weekly uncached run agreeing with the cached ones.

## Tests

- `tools/ci.py --self-test` (ctest `ci_self_test`): a check found by its name or a called workflow's job's; a run's
  id from its address; a land's gated run (a candidate whose diff to main is the version alone, its check passed; one
  still running past the wait gives none); the shadow log folded by kind and commit; agreement only once both
  verdicts are in.
- `tools/land.py self-test` (ctest `land_refresh`) as before.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The workflows, gate.yml's `state-run`, `cache` and Godot marker; land.py's shadow push and log; ci.py `landed`, `compare` | done |
| 2 | On the runners: a branch's push (three), a pre-land (two), the shards for the work, the Godot marker; main's run at this stage's land | done but main's run (after the land) |
| 3 | The shadow log over ten lands or a week (Stage 193 reads it) | after the land |

## Open

- A branch's run restores its own last gate state first, and main's only when it has none: main's newer passes do
  not reach a branch that has run once. A union of the two states (merge-state of two caches) would.
- (stage-172-cd's note, 2026-12-05) `check_pace.py --record` writes every experiment from what it is given, so a
  survey of two experiments cannot re-record only those two; a flag that records the surveyed ids alone suits
  Stage 194's surveys on CI.
