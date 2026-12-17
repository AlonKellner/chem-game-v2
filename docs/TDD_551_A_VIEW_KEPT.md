# TDD 551: a test reads a view it keeps

Main's verification failed at 696a53338 (its sanitizers, run 49871825859): `lab_tests.pour.6`, a heap use after free at
`test_pour.cpp:289`.

## The cause and the fix

`Lab::view()` gives a view by value. The test (Stage 475: a vessel poured by hand, its liquid first, then its bed) kept a
reference to an item of it, `const ItemView &v = item(l->view(), "muddy")`, past the end of the line the view lives to, and
read what had been freed. It takes a copy now. No other test keeps such a reference (searched: `native/tests`). The game is
as it was: no source but the test's changes, no digest, no record.

## Phases

| Phase | What | State |
|---|---|---|
| 0 | The cause | done |
| 1 | The fix; the file under ASan and UBSan | done (`test_pour.cpp` whole, Linux, run 49914978261) |
| 2 | Land (no look: no behaviour changes) | signed off by the user, 2026-12-17 |
