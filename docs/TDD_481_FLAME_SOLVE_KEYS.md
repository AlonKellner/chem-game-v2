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
3. **The cache is of rungs.** `chem_flamegen OUT --cache DIR --data data/flame.json`: each rung taken from `DIR` where
   its key is there, else solved (side by side, as before) and kept (written beside, renamed). The directory is
   `chem-gen/flame-rungs/` in Stage 354's (so CI's generators' cache, Stage 365, carries it: `tools/gen_cache.py`
   lists subdirectories now), the newest 600 entries kept, never one the run used. `cmake/cached_gen.cmake` is no
   longer the flame's rule; it stays, with its self-test, for a generator to come.
4. **Shared by machines, since the bits agree.** The key holds no system or compiler, so a runner's rung serves this
   Mac: the same inputs solve to the same bits on both (the lab's portable math, Stage 257; no fused multiply-add,
   Stage 0; phase 0 measured it). `CHEM_GEN_CACHE=check` (the weekly uncached run) solves every rung
   and holds each kept one to it, so a key that misses an input, or a platform that differs, stops the build.
5. **A miss too long for this machine is solved on the runners**: `make flame-fields` lists the rungs the cache
   lacks, solves them on the runners (`tools/remote.py cmd`, an item a burner's parameter: its free rung then its
   floors), and puts what comes back into the cache; the build then takes them. A build that would solve past the
   five minutes says so and names `make flame-fields`. (Built: the build says how many rungs it solves itself and
   names `make flame-fields`; it does not refuse, since today's whole solve is 4 minutes here. A refusal by the
   rungs' cost is T-BURN-1's, where it matters.)

## 2. Tests

- ctest `flamegen_self_test` (`chem_flamegen --self-test`: a small ladder of its own data, two cells a radius, 8 ms of
  solve a rung; under a second):
  - a cold cache solves every rung and keeps it; a warm one solves none and writes the same bytes;
  - a change to one rung's inputs (one burner's data) solves that rung and its floors alone;
  - a change to the look's data (`emitters`, `match`) solves nothing;
  - `check` stops where a kept rung differs from its solve; `off` keeps nothing;
  - a rung's output read from the cache is the same bits as solved;
  - a change to the solver's source solves every rung again;
  - the missing columns, a column solved alone, then the whole ladder from the two the same bytes;
  - the oldest pruned past `keep`, never one the run used;
  - each of the key's sources includes nothing of the repository the list leaves out.
- `tools/flame_fields.py --self-test`, `tools/gen_cache.py --self-test` (a subdirectory's entries listed).
- The real ladder through the cache: the same bytes as Stage 354's (`0861f61c…`), here and on a runner.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 0 | Linux's solve against this Mac's, the same commit (`remote.py cmd`): the same bytes? | done: the same |
| 1 | The solver apart (`flame_solve.cpp`, `Data` given); the same bytes | done: `0861f61c…` |
| 2 | Keys by rung, the rung cache in `chem_flamegen`, the CMake rule; ctest `flamegen_self_test` | done |
| 3 | `make flame-fields` on the runners (`tools/flame_fields.py`); the build says when it solves rungs itself | done |
| 4 | Docs (WORKFLOW, ARCHITECTURE, CLAUDE.md, CHANGELOG); the commit gate (the land's); the user's sign-off | signed off by the user 2026-12-14 |

## 4. Findings

- **Linux solves the same bytes as this Mac** (phase 0; main at 49e05382, `remote.py cmd`, run 49357459727): the
  runner's `flame_field_built.inc` is `0861f61c6bd3a378…`, the hash of every entry of this machine's cache. So a key
  without the system or the compiler serves both.
- **A runner's solve**: 12 min 21 s of wall time on its 4 cores, 2,589 CPU-seconds (some 2.1 times this Mac's 21
  CPU-minutes), 250 MB at most. With its build and its queue the run took 27.6 minutes.

- **The solver apart changed no bit**: the split generator's whole ladder, solved here without the cache, is
  `0861f61c…` (gravity and the air's oxygen given in place of read: the same doubles).
- **A runner's rungs serve this Mac** (`make flame-fields`, run 49366392156): 12 columns a shard each, each 6 to 304
  s (the open Bunsen's column the longest), all 44 rungs back and kept; the build here then took every rung from the
  cache in 0.1 s and wrote `0861f61c…`. The run took 51.9 minutes, most of it waiting for runners behind the land
  trains: today a cold cache is quicker solved here (4 minutes); `make flame-fields` is for T-BURN-1's solve.
- **A change the solver does not read solves nothing**, on the real ladder: `match`'s `inner_light`, an emitter,
  a sodium line and a new key of `spirit` changed, every rung from the cache, the same bytes.
- **The self-test** (24 checks) runs in under a second.

## Open

- **A data change solves every rung**: each key holds every value the solver read, not only those its own rung
  reads, so a change to the spirit burner's fuel solves the Bunsen's rungs too, and a new burner's block solves
  every rung once. Its rungs' own inputs (their `Stream`) would be keys of their own where the solver's other numbers
  are apart from a burner's: a refactor of `Data` for when the burners grow (T-BURN-8, T-BURN-9).
- **Any edit of the solver's sources solves every rung**, a comment's too: the key is their text. The commit gate's
  `one_gravity` moved a default in `flame_solve.hpp` (gravity written once, Stage 420) and the next build solved all
  44 again here. Hashing the sources without their comments would spare a comment's edit.
- **A remote run waits for runners**: 52 minutes in all for 10 minutes of shards, behind the trains.
- **No refusal by cost yet**: the build solves what it lacks, however long; T-BURN-1 adds one where its solve passes
  five minutes.
- Stage 354's whole-output entries (`chem-gen/*-flame_field_built.inc`, some 8 MB each) are left in the caches here
  and on CI; nothing reads them now.
