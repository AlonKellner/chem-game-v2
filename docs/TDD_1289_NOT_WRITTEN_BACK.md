# TDD 1289: main's known failures are not written back from an older main, and a very untidy repository is tidied sooner

Two faults of the tooling, both of the night of 2026-12-24.

**A mended failure of main came back.** Main's own run on dfa5b6445 passed whole at 00:12 on 2026-12-25, `lab_tests.kept.1` with it, and its alarm
closed. At 00:15 it rang anew, without an owner. The conductor asks for main's known failures at the main a train was made on (`tools/train.py`
`main_known(main_tip)`), which is right for that train; but each answer was also written to `land/main_known.json`, which `tools/alarms.py`
and `tools/errors.py` read as main's of now. Here it was the answer for 8647a90ef, the main before the mend. Now `note_known` leaves the file
alone where the answer is of an older commit of main than the file's (`older_main`). The train is judged as before. A read that names no tip notes
the tip it read, so that the file's is always known.

**The shared repository waited for its time.** `tools/git_upkeep.py` runs at most once in 3 hours. On the evening of 2026-12-24 20,373 loose objects
gathered in 2.4 h, against git's own bound of 6,700, and `repo_upkeep` rang for a run by hand. Past twice the bound (`VERY_LOOSE`) it is now
due 30 min after the last (`VERY_EVERY_S`): not at once, as a run may leave many that are too young to pack.

Self-tests: `tools/alarms.py --self-test` (`self_test_1289`), `tools/git_upkeep.py --self-test`, `tools/train.py --self-test`; and the night's own two
commits: 8647a90ef is older than 7d224e6a8, not the other way.
