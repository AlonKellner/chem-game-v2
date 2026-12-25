# TDD 1271: each test that fails on main has a row of its own

On 2026-12-24 main's sanitizer run 51643791716 failed `lab_tests.kept.1` and `recorder.1.0`, both known, and `lab_tests.text_player.13`: AddressSanitizer,
a heap-use-after-free. The ledger had one row for the run (`main_red:verify-main`), it was noted as "kept.1 only", and the new failure had no owner
until 22:05, when it was seen by chance in the trains' list of what they excuse.

- `tools/errors.py`: a row for each test of `land/main_known.json` (`main_entry`), its shards together, since the commit it first failed on, with the
  builds it fails in. A row goes when the conductor's reading of main no longer has it. An old or broken file is a source not read, and closes nothing.
- A red run of main's that failed by known tests alone keeps the note its row has. Before, each land's run asked for the same look again (four
  times on 2026-12-24 between 21:15 and 22:20, by known tests alone each time). Any other test, a build or a run not read is a new cause, as before.
- `native/tests/game/test_text_player.cpp`: the test of Stage 1151 took a pointer into the person's list of elements, then asked `held`, which makes the
  list again, and read through the pointer. The two lines change places. The fault is the test's: the lab and the text player do not keep such a
  pointer.

Self-test: `tools/errors.py --self-test`. The test's own proof is main's next sanitizer run after the land.
