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

## Found on the way: the gates' ctest ran nothing past 1,500 entries

The first whole run of this stage's test binaries (`gates.sh` at the merge level, every entry's key new) reported its
release half ok in 28 s for 1,681 entries. Its log: `RegularExpression::compile(): Expression too big. No tests were
found!!!`. `tools/gate_cache.py` gave ctest the entries to run as one regular expression of their names (`-R
'^(a|b|...)$'`); past about 1,500 names (some 40,000 characters) ctest cannot compile it, runs no test, and returns 0;
the junit file it then wrote held no case, so nothing was recorded passed, but the gate passed.

- **Since when**: main's verification's release half took 1,000 to 4,000 s through 2026-12-03 10:35 (1,474 entries);
  from 11:28 (1,568) every one took 11 to 45 s, "ran" 1,568 to 1,680 and summed nothing (`gate_history.jsonl`): about
  twenty verifications of main, every one "ok", ran no release entry. The long tier (every entry over 10 s, about
  13,000 s: `pace_*`, the experiments, alum's, the column's), which a land leaves to main's verification (Stage 118),
  ran nowhere for about twenty lands. The sanitizers' half was not touched (its lists were shorter: the cover, the
  limits). Commit gates and pre-lands were not (their fast tier: under 1,000 entries).
- **`tools/impact.py`**: the coverage runs alike (`-R` of every name): the week's whole map and the stale entries'
  remaps ran nothing past the same size; the cover map's holes (484 entries it did not hold, 2026-12-04) are likely
  this.
- **The fix**: both take their entries from a file of names (`--tests-from-file`, ctest 3.29 on; here 4.0.3), and
  `gate_cache.py` fails a run in which an entry it asked for did not run (`!! gate_cache: N of M entries did not run`):
  a name ctest does not know is skipped silently by a file too (measured).
- **Then**: every release entry run at main (e7b27a54c) plus this stage: 1,677 entries, all passed, 8,109 s summed (the
  quiet costs' 8,150: the tests at -O1 run as at -O3), 742 s wall. The twenty lands' long tier hid no failure.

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
  entry runs on the new test binaries (their keys changed): 1,677 passed (the first try, at the merge level, ran none:
  the bug above; the sanitizers' 1,043 passed).
- `renderer_key_moves` (the key a function of the files alone) and `test_supplies.cpp`'s key checks, as they were.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The compile and the tests' cost measured, -O3, -O1, -O0 | done |
| 2 | `chem_test_flags`; the renderer's key in one unit, written on change; single-target builds and filters | done |
| 3 | The whole release suite on the new test binaries: 1,677 of 1,677 passed | done |
