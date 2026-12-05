# TDD 212: The game builds and runs on Windows and Linux, smoke-tested on CI (Stage 212)

The redesign's T-DEV-13 (`docs/roadmap/REDESIGN.md`). The user, 2026-12-05: "the game should work on Linux, Windows
and macOS, so I think a good approach is having Linux/macOS as the default for tests, and a smaller smoke test for each
of the other possible OSs." Stage 210 made Linux and macOS the platforms every check runs on; this stage adds the
smoke for the rest. Windows had never been built (REDESIGN §"Open": "no Windows build has checked it"), and the
Godot host had never been loaded off macOS.

**No behaviour of the game changes on macOS**: every digest, record, picture and session as it was (the renderer's
key the same, `c8bf916d53bb1cd1`); the changes are includes, platform branches the Mac does not compile, and the
build's own commands.

## What failed, and why

The bring-up pushed `.github/workflows/smoke.yml` to `smoke/212` and read each run's errors (`-k 0`: every error at
once).

| Where | What | Why | Fix |
|---|---|---|---|
| Windows | `multiple rules generate chem_capi.lib` | the C API's DLL's import library and its static library share a name | the DLL's import library `chem_capi_dll.lib` (`ARCHIVE_OUTPUT_NAME`) |
| Windows | `STL1000: Unexpected compiler version, expected Clang 22` | Visual Studio 2026's library asks for a clang as new as itself; the image's LLVM is 20 | the newest LLVM (`choco upgrade llvm`: 23); `_ALLOW_COMPILER_AND_STL_VERSION_MISMATCH` only if older |
| Windows, Linux (libstdc++) | glassgen's `sizeof(Vessel) == 496` | a `std::string` is 24 bytes in libc++ and 32 in libstdc++ and MSVC's library: 504 there | the size by the library (`_LIBCPP_VERSION`) |
| Windows, Linux (libstdc++) | `std::all_of`, `std::any_of`, `std::clamp`, `std::back_inserter` not declared | libc++ brings `<algorithm>` and `<iterator>` in through other headers; the others do not | the direct includes (`invariants.cpp`, `sim.cpp`, `bent.cpp`) |
| Windows | `getenv` deprecated (`-Werror`) | MSVC's C library | `_CRT_SECURE_NO_WARNINGS` on Windows |
| Windows | doctest: `basic_ostream<char>` undefined | MSVC's `<string_view>` does not bring `<ostream>` | `DOCTEST_CONFIG_USE_STD_HEADERS` on Windows |
| Windows | `M_PI` undeclared | MSVC's `<cmath>` defines it only when asked | `_USE_MATH_DEFINES` on Windows |
| Windows | `clock_gettime`, `CLOCK_THREAD_CPUTIME_ID` | POSIX | `lab::thread_cpu_ns()` (`lab/work.hpp`): `GetThreadTimes` on Windows (`game/src/os_windows.cpp`), the POSIX clock elsewhere; `pace.cpp` and the signals' test read it |
| Windows | (not an error: read in the code) the stepper's `std::thread` | its stack would be the executable's first thread's reserve, 1 MB; the lab's steps are written for 8 MB (Stage 164) | the stepper started by `_beginthreadex` with an 8 MB reserve (`os::thread_start`) |
| Windows | `renderer_key: a;b;...;z does not exist` | an escaped `;` in a custom command's argument does not survive Windows's batch files | the lists joined by `|`, the command `VERBATIM` (quoted for each platform's shell) |
| Linux | Godot aborted at the import: `corrupted size vs. prev_size` | the extension on libc++ (the determinism probe's) beside Godot's libstdc++ in one process | the extension built on the system's libstdc++ (`setup-linux` `libcxx: false`) |

## The smoke

`smoke.yml`, on every push to main (after each land) and on `smoke/**`, never a gate:

- **Windows x64** (`windows-latest`, LLVM's clang with the Mac's flags, ninja, its own compiler cache): the engine-free
  tree built (the core, the lab, the C API, `chem_tool`, both test binaries); the entries in `tools/ci/smoke.txt` (a
  few of each layer: the C API from C, the core's math, tables, an equilibrium, the conservation sweep, the formats,
  the lab's commands, the journal, the stepper's thread, the screen); the demo against its record (`chem_tool run
  --check`: 0 or 3, within its instruments' resolution, passes).
- **Linux x64** (`ubuntu-latest`, clang on libstdc++): the Godot extension built and the Godot suite run headless
  (its engine-free checks are Stage 210's remote runs and the determinism probe).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Bring-up: what fails to build on Windows and Linux's libstdc++, fixed | in progress |
| 2 | Windows: the smoke's entries and the demo pass | |
| 3 | Linux: the extension loads, the Godot suite passes | |
| 4 | Windows: the extension built, the Godot suite headless | |
| 5 | On main: `smoke.yml` after every land; docs | |

## Open
