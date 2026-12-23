# TDD 1065: test lines alone in native/CMakeLists.txt hold no pace

Tooling only: no behaviour of the lab and no record moves.

## Why (Gate, 2026-12-23)

Over the 48 h to 20:40, 103 of 308 landed stages touched a file that holds the pace at their land (Stage 676; on every game branch since Stage 1023). For 22 of them the only such file was native/CMakeLists.txt. In 8 of those, every changed line was an add_test, a comment or a blank. A test's registration builds nothing chem_tool runs, yet each of those lands waited for a chem_tool build and a pace hold on this Mac.

| Phase | What | Test |
|---|---|---|
| 1 | land.py pace_moved: native/CMakeLists.txt is not pace-moving where the branch's lines there (main...HEAD) are added test lines alone: add_test, set_tests_properties, set_property(TEST, comments and blanks. Any other line, or a removed one, holds as before. LAND_PACE_TESTS_STILL=0: held, as before. | land self-test (pace_moved) |
