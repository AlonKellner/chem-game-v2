# TDD 1443: the docs cite only tests that exist, and the map names every header

Docs and tooling only: no behaviour of the lab, no limit and no record moves. QA's first pass (2026-12-25; the findings
ledger's Q-6 and Q-7): a TEST_CASE renamed or removed left the living docs naming it, and three public headers in use
were missing from ARCHITECTURE.md's map.

| What | Where |
|---|---|
| A test cited in backticks in a living doc starts a TEST_CASE's name (a citation may end in "…" or its "(Stage N)"; a field, `debug: false`, is under three words and not read) | `tools/check_doc_tests.py`, ctest `doc_test_names` |
| "The map" names each public header (`native/*/include/`, `native/hosts/*/`) | the same, by file name |
| Its self-test: a renamed test, a test that never was, a form (`level: {...}`), a fenced block, a header not named | ctest `doc_test_names_self_test` |
| The eight citations of no test, mended to the tests that hold them now | GAME_SPEC.md (§4, §17), docs/WORKFLOW.md, docs/DATA_SOURCES.md (four) |
| `chem/error.hpp`, `chem/fp_check.hpp`, `lab/prism_demo.hpp`, `lab/bent_demo.hpp`, the Godot host's four headers named in the map | docs/ARCHITECTURE.md |

## What it found on main (da959a7ec)

| Doc | Cited | The test now |
|---|---|---|
| GAME_SPEC.md §4 | `kinetics: halving the step halves the error` | `kinetics: halving the step at least halves the error, ...` (renamed in Stage 615) |
| GAME_SPEC.md §17 | `lab: the demo session reproduces its golden record, ...` | `demo: the session reproduces its golden record, ...` (moved in Stage 68) |
| docs/WORKFLOW.md | `lab: the demo session reproduces…` | the same |
| docs/DATA_SOURCES.md | `sources: the solutes' apparent molar volumes` | `sources: the 10 % solutions of copper sulfate and sulfuric acid are as dense at 20 C as measured` (Stage 427: a salt's volume is its ions' and Pitzer's; the text said the volumes were fitted to the densities, which they no longer are) |
| docs/DATA_SOURCES.md, twice | `flame moves: a Bunsen's puffs are its cycle ...`, `flame moves: a flame puffs where its solved fluctuation is near ...` | `flame moves: a flame puffs where its first harmonics hold ...` (Stage 488) |
| docs/DATA_SOURCES.md | `flame: no flame lives within a cold floor's quench layer: ...` | `flame: no flame lives at a cold floor: ...` |
| docs/DATA_SOURCES.md | `flame: what stands over a burner on the bench is a 250 mL beaker's bottom ...` | `flame: what stands over a burner on the bench is a 250 mL beaker on its gauze ...` |

The TDDs are each a stage's record of its day and are not read; data/sources.json's named tests were already held by
`data_sources`. Its cost: under a second (3346 test names, six docs, 149 headers), a Python entry beside `references`.
