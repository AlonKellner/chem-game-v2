# TDD 1732: a test's pointer does not outlive its view

Main was red under the sanitizers: `lab_tests.puzzle_fit_1725.3`, on 8add83ee0 (run 52465466400, 2026-12-29), a heap
use-after-free. The fault is the test's own (Stage 1725). The game is as it was.

**What happened.** `Lab::view()` returns a copy. The test's `grams` kept what `item_of(ui->lab().view(), id)` points at, and the
copy was gone at the end of that line; the next line read freed memory. Without the sanitizers the memory still held the old
values, so the case passed.

| Phase | What | Test |
|---|---|---|
| 1 | `grams` holds the view as long as the pointer into it | the same case under ASan: `make remote-check LSF=test_puzzle_fit_1725.cpp ASAN=1` |

No check, limit or wait of the case has moved.

**Looked for elsewhere.** The rest of the file, Stage 1727's cases among it: every other use of a view there is a loop over the
view itself or an argument, both of which hold it. In all of `native/` no other line keeps a pointer from `item_of` on a view
made in the same line.
