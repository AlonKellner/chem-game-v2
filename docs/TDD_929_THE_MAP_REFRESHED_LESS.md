# TDD 929: a case's map kept when its file changed and it did not

Tooling only: no behaviour of the lab, no limit and no record moves. After Stage 919 (docs/TDD_919_A_TESTS_OWN_TEXT.md).

Stage 919 taught the gates to know a test case by its own text, not its file's. The map's refresh (`impact.yml`, every three
hours) and the cover still went by the file: one case added to a file had every case of it run again under coverage, and until
then none of them could be spared by the cover. The refresh of 2026-12-23 05:48 ran 1,040 entries: 192 runner-minutes.

| Phase | What | Test |
|---|---|---|
| 1 | `impact.carried`: a case as it was when it was mapped keeps its map and its lines, at its name now | `test_impact.py` ("Stage 929") |
| 2 | the refresh (`map --only-stale`) carries first and runs what is left | the same: they are not stale, the new case is |
| 3 | a gate's cover chooses among them too | `test_gate_cache.py`; the next gates |

**What it would have saved of that refresh: 46 of 1,040 entries.** Stage 679 had added a header to 65 test files, and a
file's headers and helpers are part of each of its cases. Over 75 lands 62 % of the cases in changed files were unchanged
without 679's, 39 % with it (TDD 919): that is what later refreshes have to gain, not yet measured on one.

**What a kept map can miss.** Of those 46 the refresh found 36 to reach more than the kept map said (`shock.cpp`,
`lab_strain.cpp`: code that what they call had come to call). An entry of a file that did not change has always had the same
gap, until the nightly run maps every entry. A kept map widens it to no more than that: it says when it was measured
(`mapped`), the map's age is told by that, and after two days (`MAP_OLD_S`) the case is measured again whatever the nightly
run did.
