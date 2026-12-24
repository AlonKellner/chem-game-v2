# TDD 1154: a test's measured seconds are its case's, never its number's

Tooling only: no behaviour of the lab, no limit loosened, no record moves.

A test entry is named by its case's place in its file (`lab_tests.column_lab.2`), so a case put in moves the names after it. The
gates keep each entry's seconds by its case's own label (`case:HASH`, Stage 118), but laid ctest's own file, by name, under them:
a case never measured took the seconds of the one that held its name before.

Found by Watch, 2026-12-24: main's whole sanitizer run at fcdecab54 (51530841917) cut `lab_tests.column_lab.2` at 300 s. That is Stage
909's new case, an hour simulated; the short case that had the number before gave it the least limit, where one never measured
has the sanitizers' most, 7200 s. Its stack at 271 s was stepping as it should.

| Phase | What | Test |
|---|---|---|
| 1 | `gate_cache.py by_name`: of ctest's file, the entries that are a case are left out; a script's entry has its name alone, and keeps its seconds | `gate_cache_fingerprint` (`tools/test_gate_cache.py`, two checks) |

A case with no seconds of its own is not measured: the tree's most as its limit, the seed's or its binary's median in a plan. An
entry that hangs is still cut, at the tree's most.
