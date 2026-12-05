# TDD 191: The gates on GitHub's runners, brought up (Stage 191)

The redesign's T-DEV-7 (`docs/roadmap/REDESIGN.md`), the third of the stages that move every gate but the GPU's off
the machine (Stage 189: the long runs yield; Stage 190: cheaper rebuilds; Stage 192: CI in shadow beside the local
gates; Stage 193: the switch). **No behaviour changes**: nothing the game does, and nothing the local gates do, moves;
the workflows run only on the `ci-bringup` branch and by hand.

## The request

The user, 2026-12-04: move every flow that needs no GPU to GitHub Actions. Their decisions: macOS arm64 runners gate
everything, with a Linux x64 determinism probe beside them that never blocks; a land waits for the full release suite
on CI at the pre-land's merge, the sanitizers run on CI after the push to main; the commit gate runs on CI at every
push, the local gate optional.

## The design

- **One build, a kit, shards** (`.github/workflows/gate.yml`, reusable; the check `gate (<level>)`):
  - `build` (macOS): the release tree (`native/build-core`), its compiler cache restored per tree; the plan
    (`gate_cache.py ctest --plan-out`): what the result cache does not hold, in shards; a kit of the tree (the
    binaries, the ctest files, the plan: no object, no static library; about 15 MB) as an artifact.
  - `shard` (macOS, a matrix of the shards that hold an entry): the kit unpacked at the same path, the shard run
    (`--plan --index`: the kit's binaries, environment and level checked against the plan's first), the goldens
    unchanged (`git status -- bench data`), its results as an artifact.
  - `godot` (macOS): Godot's official build, the extension (`make native PICTURES=0`), the host's suite.
  - `verdict` (Linux): the shards' results merged into the gate state (`merge-state`: the result cache, the
    measured costs and their history) that the next run starts from; a planned entry no shard ran fails it.
- **The plan** (`gate_cache.py`, `shard_plan`): the entries in groups that share a fixture (ctest plays a fixture's
  setup in every shard that needs it), the longest group first to the least loaded shard; a group's weight its
  entries' seconds, each times the cores it holds (PROCESSORS, at most the runner's three) over three. An entry's cost
  its quietest measured (the gate state's history), else `tools/ci/costs_seed.json`'s (this machine's quiet costs by
  case, 2026-12-05), else its binary's median.
- **What is the Mac's alone**: `CHEM_PACE_CPU=off` (`tools/check_pace.py`): on a runner a pace entry's CPU floor (the
  M3 Pro's, `data/pace.json`) is a note, its steps held as ever. `CHEM_CI_IMAGE` (the runner's image): in every key,
  so one image's passes are not another's.
- **The determinism probe** (`.github/workflows/determinism.yml`, Linux x64, clang; R-CORE-3's first cross-architecture
  test): every session played against its record (made on the Mac) with one thread and with four, and the digests'
  entries.
- `tools/ci.py`: a plan's shards as a job's outputs; a check's state on a commit, waited for; the queue's depth; a
  workflow dispatched. Through `gh`; offline, it says so.
- `make core-run`, `make asan-run`: the runs alone, no build first (`GATE_ARGS` passed on); `asan-gate` is
  `asan-build` then `asan-run`, the sanitizers' environment said once.

## Measured

| | |
|---|---|
| The release suite planned (1,688 entries, the quiet costs) | 4 shards of 3 cores: 667 s each; 6: 445 s each; the floor `lab_tests.bent.15` (673 s) |

## Bring-up

(The runners' first runs, what failed and why, the runners' measured costs against the plan's: here.)

## Tests

- `tools/test_gate_cache.py` (ctest `gate_cache_fingerprint`): a fixture's setup and readers one group; every entry
  in exactly one shard; the heaviest entry alone sets the makespan; an entry of three cores weighs its whole runner;
  the same input, the same plan; more shards than groups; merged results: a failure and a shard that never ran fail,
  passes at their level, the history and costs, the summary.
- `tools/check_pace.py --self-test`: `CHEM_PACE_CPU=off` keeps the steps' misses alone.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | gate_cache's run split, the plan, a shard's run, merge-state; ci.py; the workflows; the pace knob | done |
| 2 | Bring-up on the runners: the gate (commit), the gate (full), the Godot suite, the determinism probe | waiting on the token's `workflow` scope |
| 3 | The runners' costs measured, the plan's shards set by them | |
