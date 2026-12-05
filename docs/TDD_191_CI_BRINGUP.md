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
| The release suite planned here (1,688 entries, this machine's quiet costs) | 4 shards of 3 cores: 667 s each; 6: 445 s; the floor `lab_tests.bent.15` (673 s) |
| The runners (`macos-26`, arm64, 3 cores; Xcode 26.6, Apple clang 21.0.0 `clang-2100.1.1.101`, this Mac's 21.0.0 `2100.4.1.1`) | |
| The release tree built cold / warm (ccache restored) | 6 min / 2 min |
| The extension (godot-cpp's 1,222 units) cold, then the Godot host's suite (16, 8 s) | 10.5 min |
| Every release entry in 4 shards (the first run: no measured cost, the seed's limits not yet read) | 526 to 705 s a shard, 7,048 s summed (here: 8,109); `bent.15` 593 s (here 673) |
| The commit gate on a change to `lab_tests` (603 entries unchanged, 928 run) | push to verdict 4 min: build 2, shards 1.5 each, verdict 10 s |
| The full release gate (every entry at the merge level; the seed's costs) | push to verdict 15 min: build 2.5, shards 605 to 678 s, 7,123 s summed, all 1,688 passed |
| The sanitizers' gate (every entry; 8 shards, the seed's costs) | push to verdict 77 min: build 13 (cold), shards 1,181 to 2,596 s in two rounds (five macOS jobs at once), 35,103 s summed (here: 29,333), all 1,587 passed |

The sanitizers' shards were unbalanced (planned 1,160 s each; the longest 2,596): the seed's costs under the
sanitizers are this machine's, and the runner's ASan is about a fifth slower. Their measured costs are now in the
gate state (`gate-state-asan-full-*`), which the next plan reads first. Five macOS jobs at once is the budget's
limit: eight shards run in two rounds, so Stage 192's sanitizer runs take five shards, or six with the godot job off.

The runners are no slower than this machine's performance cores for a test: the plan's costs serve as they are.

## Bring-up

- **A runner's first run had measured nothing**, and the commit level's limit (`--limit build-core:10`) left out
  nothing: the long tier ran at a commit gate. A limit's costs now start from the seed (`costs_for`).
- **`godot_api_matches_binary`** reads godot-cpp's `extension_api-*.json`: the shards check out the submodule.
- **`lab_tests.signals.12`** (three monitors' cost, held under 15 % of a frame's work): a runner's virtual Mac counts
  no instructions (`proc_pid_rusage`'s `ri_instructions` is 0), `work_done` reads the thread's CPU time, and the ratio
  was a clock's (20 %). Held where the work is instructions (`work_is_instructions`), reported elsewhere.
- **No `CHEM_TIMING`** (the plan's knob for the clock's checks): every release entry passed on the runners but the
  monitors' cost above; the others time and print, or hold the work, not the clock.
- **Linux**: glassgen's guard of `Vessel`'s size (libstdc++'s `std::string` is 32 bytes, libc++'s 24): the probe
  builds on libc++, the Mac's library, so it compares the architectures and not two libraries. LLVM's clang 21 warns
  of a designated initializer that leaves a member to its default (the kinds' tables, `kinds.cpp`), Apple's does
  not: `-Wno-missing-designated-field-initializers` for LLVM's clang only (the Mac's commands unchanged: `make core`
  rebuilt nothing).
- **R-CORE-3's first finding**: on Linux x64 every session differs from its record (made on the Mac) from its first
  command, every reading within its instrument's resolution (the demo: 497 moved, the most by 0.0004 of one); one
  thread and four the same. The core has its own arithmetic (`chem/math.hpp`, ctest `core_no_libm`); the lab calls
  the platform's libm in about 40 files (`std::exp`, `std::pow`, ...: glibc's last bits are not Apple's). The probe
  says which: the same, drift, or a reading beyond (`::warning::` for drift; it fails only beyond). Making the lab's
  digests the same on every platform (the lab's functions through the core's) is R-CORE-3's own stage.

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
| 2 | Bring-up on the runners: the gate (commit), the gate (full), the sanitizers' (full), the Godot suite, the determinism probe | done: every entry passes on the runners |
| 3 | The runners' costs measured (above); their gate states saved for the next plans | done |
