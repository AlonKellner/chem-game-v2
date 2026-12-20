# TDD 638: every generated function's frame held under ASan, before a land (Stage 638)

**In short:** a new ctest entry, `asan_frames`, compiles the units that hold generated functions the way the asan tree
does. It holds each generated function's stack frame to 32 KB, and every other function in those units to 384 KB. It
runs in the train's gate, so it catches Stage 606's class of failure before a land, not in main's sanitizer run after.
Glassware's generated `built_shapes`, the one generated function past the bound today, is split so it passes.

No behaviour of the lab changes, and no record does. The glassware table is the same shapes in the same order.

The Inbox's answer to question 59 (2026-12-20): option A, with the 384 KB cap; and shrinking `flame_field::at` and
`at_point` as the next stage, with the cap lowered to match.

## 1. What was measured

**Main's failure (TDD 606):** a function the build writes from a table, one block per rung, kept a stack slot per
block under ASan, where an optimised build shares them. Its frame grew with the table until main's sanitizer run
overflowed a thread's stack: `built_kinds` at bb8bc1baa, 178 entries.

**Under ASan on this Mac** (`-O2 -fsanitize=address,undefined`, the asan tree's flags, the five units, 110 s on 4
slots):

| Function | Frame | Kind |
|---|---|---|
| chem_flamegen's `generate()` | 360 KB | the generator, run once at build |
| `flame_field::at` | 259 KB | hand-written |
| `table()`'s per-kind lambda | 173 KB | hand-written |
| `at_point` | 172 KB | hand-written |
| `glass::built_shapes` (`glassware_built.inc`) | 161 KB | **generated**: grows with the table |
| `look`'s lambda, `soot_under` | 87 KB each | hand-written |
| `built_kinds` | small since 606 | generated |
| `builtin_*.cpp` tables | under 8 KB | generated |

**On the runners**, the whole asan tree with `-Wframe-larger-than=32768` (run 50640393133) built 173 of 595 objects
before its 3-hour job limit: no compiler cache in a shard. It found four more over 32 KB outside these units: a
`std::thread` proxy at 89 KB, `read_media` at 71 KB, a test at 135 KB, and `generate()`.

## 2. What changes

- **`tools/asan_frames.py run BUILD`.**
  - It takes the release tree's compile commands (`compile_commands.json`, also in CI's kit) for the units that hold
    generated functions: `generated/builtin_*.cpp`, and `flame_field.cpp` and `glassware.cpp`, which include the
    `*_built.inc` tables.
  - It makes those commands the asan tree's: `-O2`, the sanitizers, `CHEM_SANITIZED`, no `NDEBUG`. It adds clang's
    `-fstack-usage` (each function's frame, `file:line:function bytes`), compiles them in parallel, and judges each
    function.
  - **The bounds.** A generated function (one defined in `generated/` or in a `*_built.inc`) at most 32 KB
    (`ASAN_FRAMES_GENERATED`). Every other function of those units at most 384 KB (`ASAN_FRAMES_OTHER`: a macOS
    worker thread has 512 KB).
  - **It proves itself in every run.** A planted generated function with an 80 KB frame is compiled with the first
    unit's command, and must be named, or the run fails: a compiler that wrote no frames would otherwise pass.
- **ctest `asan_frames`.** It is in a release tree built by clang, 2 processors, about 19 s here. It is keyed
  (`reads:` labels) by the script, `native/datagen` (every generator), `data`, `flame_field.cpp`, `glassware.cpp`, and
  the headers of the tables' types. So it runs in a train's gate only when one of them changes; main's weekly uncached
  run is the backstop for anything else.
- **ctest `asan_frames_self_test`.** It covers `.su` lines read, bounds judged, a command made ASan's (its
  optimisation, object and depfile replaced; the plant's borrowed command keeps no source of its own), and the units
  chosen (glassgen's copy of `glassware.cpp` left out).
- **`chem_glassgen` writes each shape as a function of its own** (`[[gnu::noinline]] void shape_N(out)`), and
  `built_shapes` calls each in turn. Each frame holds one shape: 160 to 200 bytes under ASan.
  - The values are written exactly as before, and the order of the shapes is the same.
  - The generated file is one of the renderer key's (Stage 86): pictures built ahead are captured again once.

## 3. What was checked

- `asan_frames.py --self-test`.
- **A real run** (`asan_frames.py run native/build-core`, this worktree): 5 units, 2,404 functions, 18 s. The planted
  function was named. The largest generated function is `builtin_def` at 3 KB (`builtin_optics.cpp`); the largest
  otherwise, `flame_field::at` at 253 KB.
- **It fires on the old table.** With main's `glassware_built.inc` (one `built_shapes` function) put back in the tree:
  `FAILED: 95 KB > 32 KB glassware_built.inc:15 ... built_shapes`. It counts 95 KB where `-Wframe-larger-than` in the
  asan tree said 161 KB: the release tree's flags made ASan's, not the asan tree's whole configuration. Both are far
  past 32 KB.
- `ctest -R asan_frames` in the release tree: both pass, 18.9 s.
- CI's shards have clang and libc++ (setup-linux), the sources, and the kit's `compile_commands.json` and `generated/`.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 638.1 | `tools/asan_frames.py`: the units compiled as the asan tree's, frames judged, its own proof | done |
| 638.2 | ctest `asan_frames` (reach-keyed) and its self-test | done |
| 638.3 | `chem_glassgen`: each shape a function of its own | done |
| next | `flame_field::at`, `at_point`, `table()`'s lambda, `look`, `soot_under` under 128 KB; the 384 KB cap lowered | open (Stage 639) |
