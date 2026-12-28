# TDD 1497: doc_test_names says a doc or folder it lists is gone, by name

QA, after Stage 1443 (Watch's note at its pre-check). Tooling: `tools/check_doc_tests.py`. No game change, no record.

## What was wrong

ctest `doc_test_names` reads the docs of its `DOCS` list, the test folders of `TESTS` and the header folders of
`HEADERS`. A doc renamed or a folder moved made it end in a Python traceback (`FileNotFoundError`): it failed, so
nothing passed wrongly, but its last line named neither the list nor the fix, and its owner had to open the script.

## What is held now

| What | Where |
|---|---|
| Before it reads anything, each doc and folder of its lists that is not there is said, one line each: "!! docs/X.md is gone: tools/check_doc_tests.py's DOCS names it; name it as it is now, or take it off that list"; the check fails, judging nothing else | `gone`, `main` |
| Self-test: a doc missing, a test folder missing and a header folder missing are each named with their list; all present says nothing | ctest `doc_test_names_self_test` |

Measured: with docs/NOPE.md and native/nope/include added to its lists, it names both and exits 1; on main as it is,
3409 tests, 6 docs, 149 headers, 0 failures.

## And the docs behind the code (ledger Q-17, Q-18)

| What was said | What is so | Now |
|---|---|---|
| WORKFLOW.md (three places): `chem_tests` a ctest entry a source file (`chem_tests.<file>`) | since Stage 68 an entry a test case (`chem_add_cases`), as `lab_tests` | said so; `chem_add_tests`, the per-file function no line called, taken out of `native/CMakeLists.txt` (CLAUDE.md says the same and is the Inbox's) |
| ARCHITECTURE.md's map: no `native/tests/` (but `headless/`), `native/cmake/`, `native/tools/`, `native/godot-api/`, `native/extern/`, `tools/` | each there | one line naming them |
| REQUIREMENTS.md: R-MISHAP-1 "open: a boil-over"; R-LIQ-5 "awaiting the user's look"; R-HEAD-1 "in progress"; R-LESSON-1 "Open"; R-UI-4 "Open"; R-Y1-1 "51 shipped, 3 missing" | Stage 768 built the boil-over; Stage 233 signed off 2026-12-06; T-HEAD-2..7 done (711-809), publishing waiting; puzzles played since 1174/1218; Stage 1227 the lab's progress; Stage 843 shipped 31 | each status after its stages; ROADMAP's T-LESSON-2 "No owner yet. Open." likewise |
| REQUIREMENTS.md: R-GPU-3 "Met": every probe and instrument at OFF reads as at HIGH | one test compares one probe, the spectral viewer (`test_flat.cpp`); TDD 244's Open: the thermal camera and sensor screens dark at OFF | "Met for the spectral probe; left: the thermal camera and the sensor screens" |
