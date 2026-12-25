# TDD 1446: `chem_tool run` reports a bench with a balance

The headless host alone: no behaviour of the lab and no record moves. Critic found it (2026-12-25; the findings ledger's
Q-9): `chem_tool run SESSION`, not quiet, and `bench SESSION --record F` printed the closing results by each item's
`"submitted"` (`native/hosts/headless/run.cpp`), which the report leaves out of a kind reported by its components
(`lab_report.cpp`, Stage 182: a balance, a viewer, a spectrophotometer). On a bench with one it threw nlohmann's
out_of_range, uncaught, after "measured after 2 s", and no record was written. 27 of `data/benches` hold a balance.

| What | Where |
|---|---|
| An item with no "submitted" is not submitted | `native/hosts/headless/run.cpp` |
| A session of one wait over the antacid bench (it holds an analytical balance), run not quiet: it aborted with exit 134 (SIGABRT) on main at da959a7ec, and ends now | `native/tests/data/sessions/balance.json`, ctest `chem_tool_run_balance` |
