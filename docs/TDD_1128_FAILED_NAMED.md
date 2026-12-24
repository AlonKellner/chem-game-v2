# TDD 1128: a recheck's failure names the entries that failed, not the first four run

Tooling only: no behaviour of the lab and no record moves.

Watch, 2026-12-24 05:20: "failed here on main's b0936d739" named the first four of the 25 entries rechecked, not split_build_self_test, the one that failed.

| Phase | What | Test |
|---|---|---|
| 1 | `failed_in` reads ctest's own "The following tests FAILED:" list from the recheck's log. The recheck's line and a direct land's "failed here" name those entries; where none can be read, the direct land names the first four as before. | train self_test_1128 (@beside) |
