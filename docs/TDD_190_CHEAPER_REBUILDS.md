# TDD 190: Cheaper rebuilds (Stage 190)

The redesign's T-DEV-6 (`docs/roadmap/REDESIGN.md`), the second of the stages that make the cycle fast again
(Stage 189: the long runs yield to the people on the machine). **No behaviour changes**: the libraries and the tools
are built as they were; only the test binaries' own code and the build's bookkeeping change.

## The request

The user, 2026-12-04 (Stage 189's TDD): the cycle slow again; the sessions' builds took 6.8 hours of their foreground
time that day, the slowest tenth over 200 s. Each session's own loop is a build after an edit, then a filter.

## What a build was (2026-12-04, `.ninja_log` and measured compiles)

- Linking costs nothing (0.1 s a binary); compiling is the whole cost. Of a whole tree's compile, the test binaries'
  own translation units were 62 % (`lab_tests` 546 s, `chem_tests` 262 s of about 1,300 s of CPU).
- Every translation unit at -O3 and full debug info, the tests' as the libraries'.
- `ui_impl.hpp` included the generated `lab/renderer_key.hpp`, which `cmake/renderer_key.cmake` wrote at every edit of
  the 30-odd optics files, its content changed or not: 15 screen units and a test rebuilt after any optics edit.
- `make core` built every binary of the tree; `make check TC=` (chem_tests' filter) built the whole tree first, and
  `lab_tests` had no filter target.

## Measured

The compile, by its CPU (the clang driver alone, ccache bypassed; three and six of the heaviest test units, at a load
of 40 to 48, one after another):

| The tests' own units | CPU | |
|---|---|---|
| -O3 -g (as was) | 40.9 s (six units) / 20.3 s (three) | |
| -O1 -gline-tables-only | 30.8 s / 14.7 s | 25-27 % less |
| -O1 -g0 | 13.9 s (three) | 32 % less |
| -O0 -gline-tables-only | 7.6 s (three) | 63 % less |

What the tests then cost to run (the same files' cases, the -O3 binaries of the tree before against this stage's, by
their CPU, one after the other):

| Cases | -O3 | -O0 | -O1 |
|---|---|---|---|
| `test_ui.cpp` | 23.9 s | 40.4 s (x1.69) | 23.8 s (x1.00) |
| `test_state.cpp` | 0.3 s | 1.2 s (x3.97) | 0.3 s (x0.98) |

-O0 makes the tests' own code (checks, loops over a lab's views, JSON) up to four times as slow, and a suite's tests
take ten times the CPU of compiling them: -O0 loses. -O1 runs as -O3 and compiles a quarter cheaper; line tables keep
a crash's and a sanitizer's lines.

## The design

- **The tests' own code lighter** (`cmake/fp.cmake`'s `chem_test_flags`, on `chem_tests` and `lab_tests`):
  `CHEM_TEST_OPT` (-O1) and `CHEM_TEST_DEBUG` (-gline-tables-only), RelWithDebInfo only (the sanitizers' tree keeps
  its own -O2 -g); empty, the libraries' flags. The libraries and `chem_tool` as they were: every digest the same by
  construction; the tests' own arithmetic held by the whole release suite (below).
- **The renderer's key from one unit**: `renderer_key.cpp` (`ui_impl.hpp`'s `renderer_key()`), and the generated
  header written only when the key changes (Ninja restats a custom command's output). An optics edit now rebuilds
  its own unit: measured, touching `optics_scene.cpp` rebuilt it alone (the key made again, the same; no screen unit).
- **One binary at a time**: `make lab-tests`, `make chem-tests`, `make chem-tool`; `make check TC=` builds
  `chem_tests` alone, `make check LTC=`/`LSF=` (new: lab_tests' test-case and source-file filters) `lab_tests` alone.

## Tried in the plan and dropped

- **`make core` configuring only when it must**: a configure of a configured tree takes 0.65 s and rebuilds nothing
  (measured); not worth a rule.
- **The shader's host built three times** (the renderer's session asked): `optics_plain.cpp`, `optics_reference.cpp`
  and `optics_single.cpp` each include `optics_pixel_host.inc` under their own arithmetic (the double's reference, the
  GPU's float, the plain pass), by design; they compile side by side, so a shader edit costs one unit's wall (about
  13 s for the reference's).
- **-O0 for the tests**: above.

## Tests

- The whole release suite at the commit level with no tier or budget (`GATE_FAST_S=0 GATE_TEST_BUDGET_S=0`): every
  entry runs on the new test binaries (their keys changed). Result: below.
- `renderer_key_moves` (the key a function of the files alone) and `test_supplies.cpp`'s key checks, as they were.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The compile and the tests' cost measured, -O3, -O1, -O0 | done |
| 2 | `chem_test_flags`; the renderer's key in one unit, written on change; single-target builds and filters | done |
| 3 | The whole release suite on the new test binaries | see the result |
