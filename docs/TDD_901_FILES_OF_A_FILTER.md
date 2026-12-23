# TDD 901: a remote check of a few tests compiles their files alone

Tooling only: no behaviour of the lab, no limit and no record moves.

`make remote-check TC=... | LTC=... | LSF=...` builds the filter's test binary, all of it. Where a header most sources
include was changed, the compiler's cache holds none of it: `lab_tests` is 251 files, for a filter that names tests of a few.

| Phase | What | Test |
|---|---|---|
| 1 | `CHEM_TEST_FILES`: the test sources to build alone (CMake; empty: every one, as every other build has it) | the builds below |
| 2 | `files_of_filter`: the files with a case the filter names (doctest's match), doctest's main, and any file with a case whose name cannot be read; every file where none matches | `remote.py --self-test` |
| 3 | Where they do not build without the rest, every file is built | |

## Measured

The same change to `chem/world.hpp` (a declaration), `LTC='salt family:*'`, 2026-12-23, side by side:

| | Files of `lab_tests` | Its files' share of the build | Runner-minutes | Asked to answered | Tests |
|---|---|---|---|---|---|
| before (run 51250007129) | 251 | about 140 of 486 s | 10 | 11.3 min | 6 passed |
| this stage (run 51250006730) | 2 | about 15 of 213 s | 5 | 6.2 min | 6 passed |

The runner before was the slower too (what both compile took it some 340 s, the other 200), so not all of the difference is
this stage's. The files' own share is: 29 % of that build, and 49 % of Stage 882's (375 of 763 s, run 51239655779).
