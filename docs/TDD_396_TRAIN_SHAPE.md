# TDD 396: a branch's gate runs the self-tests in a train's shape (Stage 396)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): a failed train costs every stage it carries a
second train, and CI's minutes twice. This stage changes only the tools. Every digest, record and session is as it was.

## 1. What was found

Nine trains failed from 2026-12-08 on. Three of the nine failed on a tooling self-test that passed on its branch's own
gate, because a train checks the tree out differently:

| Run | Commit | Entry | Why only on the train |
|---|---|---|---|
| 48122613645 (12-08 17:48) | `cabe2f5da` (307+308) | `gate_cache_fingerprint` | "the plan: the quietest by default" read the gate's own `GATE_PLAN_COST=median` (gate.yml's environment, 308's own change) |
| 48422733865 (12-09 22:40) | `eb663a0dc` | `train_self_test` | `git rev-parse main`: a train's checkout is one commit on `land/train`, with no `main` |
| 48424638806 (12-09 22:51) | `18f09031d` | `train_self_test` | the same, the train halved |

A branch's commit gate checks out its merge with main, the whole history with `main` among its refs, at the commit
level. A train's full gate checks out one commit (fetch-depth 1) on `land/train`, at the full level. Main's sanitizer
gates run under the asan tree's settings (`tools/ci/gate_env.sh`). Four more `gate_cache_fingerprint` failures on main's
sanitizer gates (12-09: 10dc2f195, 35137a88b, d6af9e268, f5a58d90e) came at the same time as those, and their shapes
are covered as well.

## 2. The design

- **`tools/train_shape.py BUILD [--since REV] [--only NAMES]`.**
  - **The entries:** the build's ctest self-tests, about 44 of them: a name ending in `_self_test`, a `tools/` script
    given `--self-test`/`self-test` (`land_refresh`, `verify_main_rule`), or a `tools/test_*.py`
    (`gate_cache_fingerprint`, `pictures_store`, `session_record`).
  - **The shapes:**
    - a train's full gate (core, full, `land/train`);
    - main.yml's sanitizer tier (asan, commit, `main`);
    - verify-main's (asan, full, `main`).
  - **Each shape's checkout:** a new repository holding HEAD alone, fetched on the shape's branch, with origin as the
    checkout's own. The build is a link at its own path, and every path of an entry's command, working directory and
    environment is moved under the clone.
  - **Each shape's environment:** the runner's, plus what `gate_env.sh` exports for the tree and level, plus
    `GITHUB_REF` of the branch.
  - **Running:** each shape's entries run in parallel, with a 300 s limit an entry. Each failure prints its last 40
    lines and fails the run.
- **`--since REV`:** only where HEAD changes the tooling from REV (`tools/`, `.github/`, the Makefile,
  `native/CMakeLists.txt`, `native/cmake/`). A game stage's gate runs none of it.
- **`gate.yml`:** the build job's last step on a branch's commit gate (`merge-main` given, the core tree):
  `train_shape.py native/build-core --since <main's commit>`. It runs after the kit is uploaded, so a later run can
  take the kit. A failure fails the gate before a shard starts.
- **Cost:** about 60 CPU-seconds a shape (the longest entries: `data_sources_self_test` 15 s, `train_self_test` 12 s,
  `pictures_store` 11 s). That is 62 s for all three shapes on this Mac's 12 cores; about two minutes is expected on
  a 4-core runner, on the gates of branches that change the tooling. A failed train costs some 108 runner-minutes and a
  second train for every stage it carries.

## 3. Evidence

- `train_shape.py native/build-core` on this branch: 44 of 44 pass in each of the three shapes (62 s).
- **The two past failures, replayed** (a worktree at the failing commit, this build's listing moved there):
  - `cabe2f5da`'s `gate_cache_fingerprint` fails under the runner's `GATE_PLAN_COST=median`, the environment gate.yml
    gives every step, in all three shapes.
  - `eb663a0dc`'s `train_self_test` fails in the train's shape alone ("git rev-parse main: unknown revision"), and
    passes in the two shapes that have `main`, as it passed on its branch.

## 4. Tests (`tools/train_shape.py --self-test`, ctest `train_shape_self_test`)

- **Choosing the entries:**
  - self-tests, tools' `--self-test`/`self-test` and `tools/test_*.py` are chosen; a non-tool test is not;
  - an entry's `ENVIRONMENT` is kept;
  - only a path under the root moves.
- **Each shape's environment:** at the full level under asan, `GATE_LEVEL=merge`, `GATE_LIMIT_MAX_S=7200` and the
  shape's ref; at the commit level, none of the full level's.
- **A repository of two commits, on a branch and on main:**
  - an entry that asks for `main` fails in the train's shape and passes in main's;
  - an entry that reads the level fails at the full level alone;
  - an entry that reads the build through its own repository finds it;
  - the clone is removed afterwards, and the build is left as it was.
- **`tooling_changed`:** nothing since a commit; a tool changed (a README beside it is not counted); every file
  where git cannot say.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 396.1 | `tools/train_shape.py`, its self-test, ctest `train_shape_self_test` | done |
| 396.2 | gate.yml's build step on a branch's commit gate | done |
| 396.3 | the past failures replayed | done |
| 396.4 | after the land: the step's time on a tooling branch's gate: 91 s on a runner (Stage 406's commit gate, run 48628957584: 46 of 46 in each shape, 30 s a shape) | done |
