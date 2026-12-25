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
