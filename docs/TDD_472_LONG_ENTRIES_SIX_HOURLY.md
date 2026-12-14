# TDD 472: main's long entries every six hours with the sanitizers (Stage 472)

The user, 2026-12-14: "Run main's long entries every 6 hours with the sanitizers".

T-DEV. **In short:** no behaviour of the lab changes, and no record does. `tools/ci/main_only.txt`'s eight long
entries run on main every six hours, beside the sanitizers, not after every land.

## 1. What was found

- **A land's gate leaves eight long entries to main** (Stage 299, `tools/ci/main_only.txt`): `alum_lab.4` and `.5`,
  `ghost.1`, `column.2`, `bent.15`, `cabinet_tabs.13`, `knobs_rates.9` and `verify_golden.alum.person`, each
  270 to 550 s on a runner. Main's full gate after the land (`main.yml`) runs them.
- **A game land reaches nearly all of them**, so main's gate after a land was some 51 entries in 3 shards, about 33
  runner-minutes (8bc46a931, ca7de8f1f), most of it these eight. That is some 12 runner-hours in the two days to
  2026-12-14, for about 22 lands.
- **Stage 469 moved main's sanitizers to every six hours.** These are the same kind of check: they verify main
  after the land, and no land waits on them.

## 2. The design

- **`gate.yml`:** a new input `main-only`:
  - `leave` drops the eight from the plan (`tools/remote.py share --leave`, as a land's gate does);
  - `only` keeps them alone (`share --only`, new);
  - empty leaves the gate as before.
- **`main.yml`:** main's full gate after a land sets `main-only: leave`.
- **`verify-main.yml`:** a new job `long (full)`:
  - the release tree, `main-only: only`, three shards, no Godot;
  - beside `asan (full)` at every run the six-hourly `decide` lets go;
  - keyed by reach from main's gate state, so a long entry nothing reached since its last pass is not run again.
- **`tools/ci.py main_red`:** main is red where verify-main's newest run that judged it failed in either verdict,
  the sanitizers' (`asan (full) / verdict`) or the long entries' (`long (full) / verdict`). The red recheck after a
  land (Stage 393) reads both.
- **What the user takes on:** a failure in one of the eight is seen within about seven hours of its land, as for the
  sanitizers. No land waited on them before either.

## 3. What was checked

- `tools/remote.py share linux <build> OUT --only tools/ci/main_only.txt`: 8 of 2,607 entries, the eight.
  `--leave`: 2,599, the eight left.
- `tools/ci.py --self-test`: main is red by the long entries' failed verdict beside a passing sanitizers' one, and
  green where the long entries' verdict passed. `tools/remote.py --self-test` passes.
- The workflows parse (Ruby's YAML): `main.yml` (recheck, landed, full); `verify-main.yml` (decide, asan, long,
  macos-smoke, smoke, determinism).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | `gate.yml` `main-only`, `remote.py share --only`, `main.yml`, `verify-main.yml` `long` | done |
| 2 | `ci.main_red` reads both verdicts; self-tests | done |
| 3 | After the land: main's gate after a land runs no long entry; verify-main's `long (full)` runs them by reach | open (after the land) |
