# TDD 354: the flame fields solved once, not at every build (Stage 354)

The user, 2026-12-09: "After cutting the compile costs, what would be the next best win for making dev processes
faster? I want to land features faster."

**In short:** tooling only. Every digest, record, session and golden stays as it was, and the flame fields are the
same bytes. What changes is how often they are solved.

## 1. What was found

Stage 348's cost report showed CI's build had become a train's longest step: 14 minutes at the median since 2026-12-08
(5 to 9 before), 28 minutes on 2026-12-09's 08:29 train. Its compiler cache was not missing: of the build's 430 steps,
all but one took 12 s or less. The one exception was "Solving every burner's ladder of flame fields":

| CI run | Build | The flame step | The Godot job's build | Its flame step |
|---|---|---|---|---|
| 48261279354 (the 346 + 265 train) | 25.5 min | 12.0 min | 15.0 min | 10.1 min |
| 48264298416 | 24.1 min | 13.5 min | 17.8 min | 11.9 min |
| 48268410245 | 18.3 min | 12.5 min | | |
| 48272092362 | 15.8 min | 10.1 min | | |
| 48267701744 | 10.6 min | 10.0 min | | |

- **The solve is not a compile, so ccache cannot keep it.** `chem_flamegen` solves each burner's ladder of flame
  fields at build time (Stages 313, 314, 320, 336) and writes `flame_field_built.inc` (7.9 MB).
- **Every CI build starts from a clean tree**, so every train, every pre-land and every branch's commit gate solved
  it again, in the build and again in the Godot job (`make native`), with 4 cores each. That came to some 20
  runner-minutes a run.
- **The rest of the lab waits for it:** `chem_lab`'s objects depend on the generated header.
- **Locally**, a new worktree's build solved it in 4 minutes of wall time and 21 CPU-minutes, and `make native`'s tree
  solved it again.

It grew with the burners: Stage 320's floors and Stage 336's Bunsen rungs. This is the build growth Stage 348 listed
as Open.

## 2. The design

- **The output is kept by a key of the generator's objects** (`native/cmake/cached_gen.cmake`, run by the custom
  command in place of `chem_flamegen`):
  - The key is the SHA-256 of each object of `chem_flamegen` (`$<TARGET_OBJECTS>`), the system, the processor, the
    compiler's name and version, and the output's name.
  - The objects already hold everything the solve is a function of: its three sources, every header they include,
    `data/flame.json`'s text (embedded through `flame_data.hpp`), the flags and the compiler.
  - The project's ccache leaves no worktree's path in an object (`base_dir`, `-fdebug-compilation-dir=.`, Stage 68),
    so the same source makes the same objects in every worktree. Measured: stage-349's, stage-352's and stage-354's
    `chem_flamegen` objects are the same bytes.
  - The binary is not the key: macOS's debug map names each object by its whole path, so the same source links to
    different bytes in two worktrees.
- **Where it is kept:** `chem-gen/` in the compiler cache's directory (`CHEM_GEN_CACHE_DIR`). ccache manages only its
  own hex subdirectories, so it does not touch these files. CI's compiler caches (`ccache-linux-`,
  `ccache-asan-linux-`, `ccache-ext-linux-`) are of that directory, so they carry the outputs: once main saves its
  cache (every four hours, Stage 308), every build after it takes them. The newest six outputs are kept, and the one
  just kept is never removed.
- **How an output is read and written:**
  - A hit copies the output beside its place and renames it over (`.part`), then touches the entry.
  - A miss runs the generator, then keeps a copy the same way (written beside the entry, then renamed).
  - A failed run keeps nothing and leaves no output.
- **`CHEM_GEN_CACHE`:**
  - `on` (the default) reads and keeps as above.
  - `off` always runs the generator and keeps nothing.
  - `check` always runs it. Where the cache holds the key, the output must be the same bytes, or the build stops:
    the key would be missing an input.
  - `gate.yml` sets `check` on the run without the result cache (`verify-main.yml`'s weekly one), so that run is the
    backstop.
- **Under Emscripten** `chem_flamegen` is an imported host tool with no objects, so the web build runs it as before.

## 3. What was measured

- **Locally:** a miss is 4 min 5 s (21 CPU-minutes, six slots). A hit is 0.08 s. The output is the same bytes as
  stage-352's tree's, which was solved without the cache (`7829d465…`).
- **On CI (expected):** 10 to 13 minutes off the build's critical path and off the Godot job, once main's cache holds
  the output. From Stage 348's medians, a train goes from about 30 minutes to about 18 to 20, and about 20
  runner-minutes are saved on every CI run. MEASURED_CI

## 4. Phases

| Phase | What | State |
|---|---|---|
| 354.1 | `cmake/cached_gen.cmake`, the flame fields' rule through it, `CHEM_GEN_CACHE_DIR`; `cached_gen_test.cmake` (ctest `cached_gen_self_test`) | built |
| 354.2 | `gate.yml`'s `CHEM_GEN_CACHE` (`check` without the result cache); docs | built |
| 354.3 | Measured on CI | after the land (main's compiler cache saved with the fields) |
| 354.4 | The user's sign-off | signed off by the user on 2026-12-09 ("Approved, land and proceed") |

## 5. Tests

- ctest `cached_gen_self_test` (`cmake/cached_gen_test.cmake`, with a made-up generator that counts its runs):
  - a miss runs it and keeps the output;
  - a hit does not run it and writes the kept bytes, even where the generator would now write others;
  - `check` stops on a kept output that differs from the generated one (given or from the environment), and passes
    where they agree;
  - a changed object misses, and so does a changed salt;
  - `off` runs every time and keeps nothing;
  - a failed run fails the build, leaves no output and keeps nothing;
  - entries past `KEEP` are removed, never the newest;
  - a mode other than on, off or check stops.
- By hand: the real solve through the cache (a miss, then a hit, the same bytes as a tree solved without it), and the
  objects compared across three worktrees.

## 6. Open

- **The glassware table** (`chem_glassgen`, about 10 s on a runner) could use the same rule; too small to matter yet.
- **Other workflows** (`smoke.yml`, `release.yml`, `determinism.yml`) restore no compiler cache, so they still solve
  the fields: they run seldom.
- **The runners' waits** (16 % of the trains' time, Stage 348's report) are the next item. This stage takes about 20
  runner-minutes off each run, so measure them again before deciding on trains first.
