# TDD 254: The web build's determinism, checked (Stage 254)

R-CORE-3 ("the same bits on arm64, x86-64 and wasm, on one thread and on several"), after the web build (Stage 251).
The user's choice (2026-12-06): check the page's numbers against the Mac's records before anyone outside uses it.
Then, once the check had found the cause: **land the check alone, and take the lab off libm in a stage of its own**.

**No behaviour of the game moves**: every digest, record and session is as it was. What is new is a probe on CI, an
option of `chem_tool run`, and a tool.

## The design

- **The page's arithmetic, without the page**: `chem_tool` built for wasm32 by the same Emscripten (4.0.20) with the
  same flags as the page's extension (threads, wasm's exceptions, `-O3`, no fused multiply-add) and its libc (musl's
  libm). It is run by Node (`native/CMakeLists.txt`, `if(EMSCRIPTEN)` after `chem_tool`: `NODERAWFS` for the
  repository's files, `PROXY_TO_PTHREAD` so that its main thread may wait on others, an 8 MB stack as a native
  thread's). Node's environment is passed in (`hosts/headless/node_env.js`: Emscripten's `getenv` reads an
  environment of its own), so `LAB_THREADS` holds as on a native build. Under Node the binary has no path of its own
  (`/proc/self/exe` is Node's): `repo_root.cpp` falls back to `CHEM_REPO_ROOT` or the working folder.
- **`determinism.yml`'s `wasm` job**, beside the Linux probe: the generators built natively on the runner (as
  `release.yml`'s `web` job builds them for the page), `chem_tool.js` built, every session against its record with
  one thread and four. Never a gate (`continue-on-error`), as the Linux probe. Both jobs run one script,
  `tools/ci/sessions_vs_records.sh`, which also keeps each session's lab as opened (its save) and each command's
  digest (a record), in the job's artifact.
- **`chem_tool run SESSION --save-at N FILE`**: the lab's save after command N (`-1`: as opened). A save keeps every
  double's bits (`f<16 hex>`), so two builds' saves compare exactly.
- **`tools/save_diff.py A B`**: two saves compared field by field, grouped by the field's path (indices as `*`): how
  many differ, the first, and the most a float moved in units in the last place.

## What it found (determinism.yml runs 47687683888, 47688846354, 47689754461; branch stage-254)

| | demo | pressure |
|---|---|---|
| wasm against the Mac's record | drift from command 0: 364 readings moved, the most by 0.0002 of a resolution | drift from command 0: 22 moved, the most by 6.1e-08 |
| Linux against the Mac's record | drift from command 0: 367 moved, the most by 0.0004 | drift from command 0: 96 moved, the most by 2.4e-05 |
| wasm against Linux, command by command | different from command 0 | the same through command 1, different from command 2 (the first `wait_until`) |
| one thread against four | the same (wasm and Linux) | the same (wasm and Linux) |

**The page can be trusted to its instruments' resolution, not to the bit.** Every reading on wasm is within its
instrument's resolution of the Mac's, and threads change nothing. Its bits are the Mac's nowhere.

**The cause is libm.** The saves as opened (`--save-at -1`), against the Mac's:

| build | session | fields that differ |
|---|---|---|
| Linux | demo | `cells[*].column_shape[*]`: 3, at most 2 ulp; `edges[5].conductance`: 38 ulp |
| Linux | pressure | `cells[*].column_shape[*]`: 1, 1 ulp; `edges[5].conductance`: 38 ulp |
| wasm | demo | `cells[*].column_shape[*]`: 1, 1 ulp; `edges[5].conductance`: 38 ulp |
| wasm | pressure | `cells[*].column_shape[*]`: 1, 1 ulp; `edges[5].conductance`: 38 ulp |

- The conductance is a wall's natural convection (`walls.cpp`'s `into_air`, `into_water`: `std::pow`, `std::cbrt`,
  `std::log` in the Churchill-Chu and Raithby-Hollands correlations). glibc's and musl's `pow` agree with each other
  (both are Arm's optimized-routines) and not with Apple's.
- A column's shape comes from the glassware's volumes, and **the glassware table itself differs**:
  `chem_glassgen` computes every shape with libm on the machine that builds. Its output on Linux (`95af77318eedc66f`,
  the page's) differs from the Mac's (`726837e772a2c434`) in 27,794 of 41,862 numbers, each in its last bits.
- After the opening, the three libms part further (wasm and Linux differ from each other from the first steps): the
  lab's simulation calls the C library's transcendental functions about 150 times across about 20 files
  (`contents.cpp`, `glassware.cpp`, `stream.cpp`, `walls.cpp`, `surface.cpp`, `bubbles.cpp`, `flame.cpp`,
  `lab_pouring.cpp`, `instruments.cpp`, `drops.cpp`, `control.cpp`, `tubing.cpp`, `thermal.cpp`, `lab_vessels.cpp`,
  `lab_circuit.cpp` among them). The core has none (ctest `core_no_libm`): its `chem::exp`, `log`, `cbrt`, `pow`,
  `sin`, `cos`, `atan`, `atan2` are the same everywhere. `sqrt`, `floor`, `round`, `fmod` are exact in every libm and
  need nothing.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `chem_tool` for wasm32 under Node; `determinism.yml`'s `wasm` job; the probe's loop one script | done |
| 2 | `run --save-at`, `tools/save_diff.py`; the probe keeps saves and records | done |
| 3 | the findings above | done |

## Tests

- ctest `chem_tool_save_at`: the pressure session saved after its first command; the save loads, saves again the
  same, and its digest is the one the same run records for that command (this build's own: the Mac's record would
  fail it on Linux, which is what the probe reports; CI's first pre-land found that).
- ctest `save_diff_self_test`: a float one ulp apart found and grouped, a list's length, two equal saves equal.
- CI: `determinism.yml` on the branch, both jobs green (never a gate).

## Open

- **The lab off libm** (the next stage, the user's choice): the simulation's transcendental calls through the core's
  math (`chem/math.hpp`, which lacks `hypot`, `acos`, `asin`, `tan`, `log10`, `expm1` and `tanh`), the glassware
  generator's too, and a ctest holding the simulation's files to it. That moves every digest on the Mac as well:
  every session and golden record re-made, with the readings that moved. Then the probe can hold wasm and Linux to the
  Mac's records digest for digest.
- The libc++ of each build is another: `std::sort` of equal keys, a hash table's order. The probes have not shown one
  yet (every field that differs at opening is a libm result); the next stage's probe would.
- The page itself is not run against the records: `chem_tool.js` has its compiler, flags and libc, and its glassware
  table (both generated on Linux). The page's smoke opens a lab; it plays no session.
