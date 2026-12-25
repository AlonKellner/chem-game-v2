# TDD 1355: a build tree at 37 % of its size

Tooling only: no behaviour of the lab, no limit and no record moves. Watch and the inbox, 2026-12-25: the Mac's disk fell
10 GB an hour, 315 GB of it build trees in 228 worktrees.

| What | Where |
|---|---|
| (a) The lab is linked from its objects. `libchem_lab.a` was each of them a second time | `native/CMakeLists.txt`: `chem_lab_objects`, `chem_lab` |
| (b) A RelWithDebInfo build holds functions, files and lines for a debugger, not every variable and type | `native/cmake/fp.cmake`: `CHEM_DEBUG_INFO` |
| `DEBUG_INFO=full make core`: the variables too, for one tree | `Makefile`: `DEBUG_SET`; `docs/WORKFLOW.md` |

Each is a commit of its own, so either can be taken back alone.

## The flag of each toolchain

| Toolchain | Where | Flag |
|---|---|---|
| Apple clang | the Mac | `-gline-tables-only` |
| clang | every Linux runner, x64 and ARM; Windows; wasm | `-gline-tables-only` in RelWithDebInfo |
| gcc | none of the runners | `-g1`, not built here |
| MSVC | none of the runners | as it was |

Release builds and the sanitizers' tree (Debug, `-g -O2`) are as they were. The test files had the flag since Stage 190.

## Measured

One tree on the Mac, `native/build-core`, built from nothing three times at 09:28 to 10:13 UTC:

| | MB |
|---|---|
| before | 2,318 |
| (a) | 1,577 |
| (a) and (b) | 868 |

The kit each gate packs for its shards on GitHub (`kit-core-commit`), as uploaded: 437 MB before (run 51756223702), 220 MB
after (run 51769002343).

## What a crash shows

`bash tools/lines_shown.sh` after `make core`: a crash, an abort and an ASan report, by the platform's own tools.

| | the Mac | Linux (run 51769053339) |
|---|---|---|
| a run ended by SIGSEGV | the system's report: `chem::check_P3 ... invariants.cpp 2186` | gdb: `volume_of_kept () at ./../core/src/excess_pitzer.cpp:723` |
| a run ended by SIGABRT | `chem::Simulation::react(bool) sim.cpp 903` | `activities () at ./../core/src/thermo.cpp:1065` |
| ASan, a planted overflow | `planted.cpp:3`, the same with either flag | `planted.cpp:3:9`, the same with either flag |

What is lost without `DEBUG_INFO=full`: variables' values, arguments and types in a debugger.

## Cost

Every compile line changes, so each tree's next build compiles once, shared through the compiler cache. A tree's space comes
back when it is built again.
