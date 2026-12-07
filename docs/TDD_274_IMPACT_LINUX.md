# TDD 274: the impact map on Linux's runners, nightly again

Stage 263 took macOS off CI (the user's rule, 2026-12-06: macOS only as main's smoke), and with it `impact.yml`'s
nightly map: the map of what each ctest entry reaches (`tools/impact.py`: the result cache's keys by reach, the
sanitizers' cover) was made on macOS runners, its reads traced through dyld's interposing. Without it the map ages,
and an entry whose test file changed is keyed by its whole binary (it reruns at every change). The user chose this
stage next (2026-12-07).

## The change

- **The reads' tracer on Linux** (`tests/support/trace_reads.c`): the preloaded library's own `open`, `open64`,
  `openat`, `__open_2` (glibc's fortified open), `fopen` and `fopen64` stand before libc's and pass on to them
  (`dlsym(RTLD_NEXT)`), noting each path opened for reading; fortification off in it (glibc's fortified `open` is an
  inline wrapper). macOS keeps dyld's interposing. `tools/cov_launcher.sh` inserts it by `LD_PRELOAD` there.
- **llvm's tools of clang's version** (`tools/impact.py`'s `llvm_tool`): Xcode's on macOS, `llvm-cov-N` and
  `llvm-profdata-N` for clang N on Linux (a profile is read only by its own version's tools); the tree's libraries by
  the platform's suffix (`LIB_SUFFIX`).
- **A shard's map checked whole** (`impact.py check-map FILE`): entries mapped, at least four in five with the
  sources they ran and one in ten with the files they read (this machine's map: 1594 and 547 of 1656). A tracer not
  inserted, or profiles not written, would give a map that keys a data change as no change; the shard fails instead.
- **`impact.yml`**: Linux x64 (`setup-linux`: clang with libc++, as the gates), its own compiler cache
  (`ccache-cov-linux`), 8 shards of 4 cores, `CHEM_PACE_CPU=off`; nightly at 02:17 when main moved, or by hand; the
  checkout is the run's ref (`tools/impact.py fetch` reads main's runs alone).
- Nothing of the game's: tooling alone. No digest, record or session is read or moved.

## What was measured

| Check | Result |
|---|---|
| The first run (47775176180) | the tracer did not compile: a function pointer's type before its name in a macro; typedefs |
| `impact.yml` on the branch (47775418015) | ok: the build, 8 shards of 230 to 259 entries, 5 to 19 min each; every shard's `check-map` whole |
| The map | 1849 entries; 1784 with the sources they ran, 674 (36 %) with the files they read (this machine's: 33 %) |
| Against this machine's map (made 2026-12-05) | 1653 entries in both: the same data read by 1618; sources: Linux's reach the files landed since (`unknowns.cpp` 643 entries, `limits.hpp` 456, `themes.cpp` 406, the author mode's screens about 400), this machine's map older than them |
| `clang -shared` of the tracer on macOS | builds as before |

## What was done

| Phase | Work | State |
|-------|------|-------|
| 274.1 | The tracer's Linux half, the launcher, llvm's tools, `check-map`, `impact.yml` on Linux | done |
| 274.2 | The commit gate; the pre-land; the land | done: signed off by the user, 2026-12-07 |
