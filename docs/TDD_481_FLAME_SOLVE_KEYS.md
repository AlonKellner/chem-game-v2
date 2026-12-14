# TDD 481: a flame's rung solved once for what it is made of (Stage 481)

T-BURN-0 (`docs/roadmap/BURNERS.md` §6.2; the user, 2026-12-14: "land it and start T-BURN-0"). Tooling: no flame,
digest, record or session moves; the flame fields are the same bytes.

## 0. What was there

- **Stage 354** keeps `chem_flamegen`'s whole output (`flame_field_built.inc`, 7.9 MB, 44 rungs) under a key of its
  objects (`native/cmake/cached_gen.cmake`), in the compiler cache's directory every worktree shares; CI's compiler
  caches carry it once main saves one (every four hours). A hit is 0.08 s; a miss here is some 4 minutes of six slots
  (21 CPU-minutes), on a runner 10 to 13 minutes a job.
- **The key misses far more often than the flames change.** The cache here holds four entries made since
  2026-12-10, under four keys, and all four are the same bytes (`0861f61c…`): the whole ladder solved four times to
  the same answer. Why:
  - `flame_field.cpp` is both the solver (lines 1 to 905, run at build time) and the lab's reading of the fields in
    play (`table`, `at`, `look`, `luminance`: the optics). Its object changes with either, and with every header it
    includes (`chem/optics.hpp`, `chem/quantity.hpp`).
  - The whole of `data/flame.json` is embedded in the objects (`flame_data.hpp`): the lines, the bands, the emitters
    and the look's calibration (`drawn`, `reference`, `match`), none of which the solve reads.
  - One key for all 44 rungs: a change to the spirit burner's data solves every Bunsen rung again.
- **What is coming** (T-BURN-1): eight cells a radius and a settle of 1.8 s in place of 0.7 make each rung some six
  times the work: some 130 CPU-minutes, some 25 minutes on this machine, past its five minutes (Stage 210). T-BURN-4's
  grid of gas and air is some four times the rungs again.
- **The solve's shape** (each rung's steps, from the built ladder): 12 free rungs (3,501 to 12,586 steps), then 32
  under floors, each needing its free rung's height; each rung one thread. Its longest chain, the open Bunsen's free
  rung then its floor's, is some 2 minutes; the rest is cores.

## 1. The design

1. **The solver apart.** `flame_solve.cpp` holds what `chem_flamegen` runs (the jet, a stream at a burner's
   parameter, `solve`); `flame_field.cpp` keeps the lab's reading. The solver includes no optics and no embedded
   data: it is given its data (`flame_field::Data`, the solver's numbers of `data/flame.json`'s "field" and its
   "spirit"'s wick) by its caller: `chem_flamegen` reads `data/flame.json` when it runs, the lab and the tests from
   the embedded text. Its objects change only where the solver does.
2. **A rung's key is what it is made of**: the SHA-256 of the solver's source text (`flame_solve.cpp`,
   `lab/flame_solve.hpp`, `chem/math.hpp`, `core/src/math.cpp`: what makes its numbers), the cache's format, and the
   rung's own inputs as the solver sees them, each to its last bit: its `Stream`, its parameter, its floor (m), and
   the solver's `Data`. Not its objects: the build carries debug information (a header's line moved is another
   object) and Apple's compiler and Linux's make different objects of one source. A floor rung's floor is its free
   rung's height times its share, so it is keyed once that height is known. A ctest holds the list of sources to what
   the solver's translation unit includes of the repository.
3. **The cache is of rungs.** `chem_flamegen OUT --cache DIR [--data data/flame.json]`: each rung taken from `DIR` where
   its key is there, else solved (side by side, as now) and kept (written beside, renamed); the output written only
   where its bytes change, so nothing that includes it is compiled again. The directory is Stage 354's (`chem-gen/`),
   the newest entries kept (by count, never the newest run's).
4. **Shared by machines, since the bits agree.** The key holds no system or compiler, so a runner's rung serves this
   Mac: the same inputs solve to the same bits on both (the lab's portable math, Stage 257; no fused multiply-add,
   Stage 0; phase 0 measured it). `CHEM_GEN_CACHE=check` (the weekly uncached run) solves every rung
   and holds each kept one to it, so a key that misses an input, or a platform that differs, stops the build.
5. **A miss too long for this machine is solved on the runners**: `make flame-fields` lists the rungs the cache
   lacks, solves them on the runners (`tools/remote.py cmd`, an item a burner's parameter: its free rung then its
   floors), and puts what comes back into the cache; the build then takes them. A build that would solve past the
   five minutes says so and names `make flame-fields`.

## 2. Tests

- ctest `flamegen_cache` (a small ladder of the test's own data, a few steps a rung):
  - a cold cache solves every rung and keeps it; a warm one solves none and writes the same bytes;
  - a change to one rung's inputs (one burner's data) solves that rung and its floors alone;
  - a change to the look's data (`emitters`, `match`) solves nothing;
  - `check` stops where a kept rung differs from its solve;
  - a rung's output read from the cache is the same bits as solved.
- The real ladder through the cache: the same bytes as Stage 354's (`0861f61c…`), here and on a runner.
- `cached_gen_self_test` as it is (the glassware's rule, if it moves to it, keeps it).

## 3. Phases

| Phase | What | State |
|---|---|---|
| 0 | Linux's solve against this Mac's, the same commit (`remote.py cmd`): the same bytes? | done: the same |
| 1 | The solver apart (`flame_solve.cpp`, `Data` given); the same bytes | |
| 2 | Keys by rung, the rung cache in `chem_flamegen`, the CMake rule; `flamegen_cache` | |
| 3 | `make flame-fields` on the runners; the build's refusal past five minutes | |
| 4 | Docs (WORKFLOW, ARCHITECTURE, CHANGELOG); the commit gate; the user's sign-off | |

## 4. Findings

- **Linux solves the same bytes as this Mac** (phase 0; main at 49e05382, `remote.py cmd`, run 49357459727): the
  runner's `flame_field_built.inc` is `0861f61c6bd3a378…`, the hash of every entry of this machine's cache. So a key
  without the system or the compiler serves both.
- **A runner's solve**: 12 min 21 s of wall time on its 4 cores, 2,589 CPU-seconds (some 2.1 times this Mac's 21
  CPU-minutes), 250 MB at most. With its build and its queue the run took 27.6 minutes.

## Open
