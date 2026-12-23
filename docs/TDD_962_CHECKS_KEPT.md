# Stage 962: a case that needs the lab's invariant checks keeps them under the sanitizers

Watch, 2026-12-23: main's ASan run ended whole (verify-main 51267091807 at 7a458103b) with one failed entry,
`lab_tests.failure_named.1` (Stage 822): `REQUIRE(ui->lab().failed())` false after its 300 frames, AddressSanitizer
silent, the same case green in the release tree.

## Which of the two

Watch asked: does the lab make no step there (the test's wait), or does it step and T3 go unchecked? The second, and
by design: the sanitizer runs set `LAB_CHECK=0` (Makefile `ASAN_LAB_CHECK`, Stage 68), under which no lab checks an
invariant (`checks_allowed`, `lab_impl.hpp`): the release tree checks every one on the same steps, and a lab's state is
the same checked or not (D1), so the sanitizers are spared the cost. A case whose subject is the check itself cannot
pass there. Reproduced on the release build: `LAB_CHECK=0 lab_tests -tc="failure named*"` gives 6 assertions, 5 passed,
1 failed, exactly the ASan run's; `LAB_CHECK=1`, 30 of 30.

So no real failure passes unseen under ASan that the release tree does not see: every invariant is held there on the
same steps. What was lost is the code that names a failure, run under the sanitizers.

## What

- `chem_add_cases` (`native/CMakeLists.txt`): a mark `// ctest: checks` before a case gives its entries `LAB_CHECK=1`
  in every tree. ctest's own environment for the entry is over what the run inherits, so the sanitizers' `LAB_CHECK=0`
  stays for every other case.
- `test_failure_named.cpp`'s case is marked. An ASan tree configured: `lab_tests.failure_named.1` has
  `LAB_THREADS=1;LAB_CHECK=1`, nothing else does.

The case is not left out of ASan; nothing is loosened. No behaviour of the lab changes and no record moves. Main's next
ASan run is the proof.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The cause, reproduced; `// ctest: checks`; the case marked | done |
| 2 | Sign-off (the inbox), land PRIORITY=1 | |
| 3 | Main's next ASan run: `lab_tests.failure_named.1` passes | |
