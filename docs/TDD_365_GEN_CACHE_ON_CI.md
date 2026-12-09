# TDD 365: the flame fields kept on CI by a branch and a train (Stage 365)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): its "train: CI beyond the floor" and CI's
runner-hours. Tooling alone: every digest, record and session as it was.

## 1. What was found

- **Where a CI build's minutes go.** Stage 364 asked how much of a train's build is compiler-cache misses. Train
  25616a572's build (2026-12-09 12:37 to 12:54, 16.4 minutes) restored main's compiler cache, and its misses did not
  move (9,989 before and after: the statistics were still the cache's history). The time was one step:

  | Run | Its build | The flame fields' solve in it | In its Godot job |
  |---|---|---|---|
  | train 25616a572 (`land/train`, Stage 354 on it) | 16.4 min | 522 s | 601 s |
  | Stage 364's commit gate (main 7a837ee94, no Stage 354) | 7.8 min | 447 s | |

  - That is some 19 runner-minutes a gate, and 8.7 minutes of a train's path to its verdict: the build precedes
    every shard.
- **Why Stage 354's cache did not help.** It keeps `chem_flamegen`'s output in `chem-gen/` in the compiler cache's
  directory. On CI that directory reaches a run only through main's compiler cache, saved once in four hours a tree
  (Stage 308: 1.4 to 2.5 GB a save, the repository's caches 10 GB). A branch's and a train's runs never save it. So
  after a change to the flame data or solver, every build solves again until main's next save, and a branch never
  keeps what its own build solved.

## 2. The design

- **`.github/actions/gen-cache`**, `do: restore` and `do: save`, with `kind` (whose entries: the build's tree, `core` or
  `asan`, or `ext`, the Godot job's extension), in `gate.yml`'s build job (either tree) and its Godot
  job (the extension builds the flame fields too, on libstdc++: its own key):
  - restore, after the compiler cache's restore: `~/.cache/chem-game-v2/ccache/chem-gen` from the newest
    `chem-gen-linux-<kind>-*` the run may read (GitHub: its own branch's, then main's), extracted over what main's compiler
    cache brought; what it then holds listed (`tools/gen_cache.py list`);
  - save, after the build: where the build added an entry, the directory saved as
    `chem-gen-linux-<kind>-<a hash of its entries>` (`tools/gen_cache.py key`); else nothing. A key already there is not
    saved again (`continue-on-error`).
  - Some 8 MB a save (one entry 7.6 MB; the newest six of each output are kept, Stage 354): nothing near the 10 GB
    the repository's caches may hold, so it evicts no branch's gate state.
- **A cache a kind:** the build (on libc++) and the Godot job's extension (on libstdc++) make different entries, and a
  restore by a prefix takes only the newest save under it: under one prefix each job would have restored the other's
  (the first live run saved the two, 52 s apart).
- **What it gives:** a train solves the flame fields once after a change to them, and the trains after it (the same
  `land/train` and `land/train2` branches) take them; a branch solves them once after it changed them or merged a
  change, not at every push; main's saves (its gates' and its compiler cache's) give every branch the newest.
- **Unchanged:** `cached_gen.cmake`'s key and checks; `CHEM_GEN_CACHE=check` on the weekly run without the result
  cache still solves and holds the cache's output to what it solved.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 365.1 | `.github/actions/gen-cache`, `tools/gen_cache.py`, `gate.yml`'s two jobs; ctest `gen_cache_self_test` | built |
| 365.2 | Live: a push's build saves its entry (run 48318410381: both jobs solved and saved, one prefix) | done |
| 365.2b | A cache a kind (`core`, `asan`, `ext`): found on 365.2's run | built |
| 365.2c | Live: the next push's builds take the flame fields from their kind's cache | |
| 365.3 | The user's sign-off ("Approved, proceed, go with your recommendations", 2026-12-09) | |

## 4. Tests

- ctest `gen_cache_self_test`: a half-written entry is no entry; a key only where an entry was added; one dropped
  alone (the oldest past six) saves nothing; the key is what the directory holds, whatever held before.
- Live, run 48318410381 (one prefix): the build solved the flame fields (`made and kept`, f6257e81…) and saved
  `chem-gen-linux-1a5c3a33…`; the Godot job solved its own (f1b7c06c…) and saved `chem-gen-linux-a196ce05…`. A shard
  failed on the runner image alone ("the kit is not the plan's": Stage 364's fix, not on this branch).
- Live on this branch: its first push's build solves the flame fields and saves; the next push's build takes them
  (its log: `cached_gen: flame_field_built.inc from the cache`).

## 5. Open

- The KPI's "train: CI beyond the floor" before and after, once the trains have run with it.
