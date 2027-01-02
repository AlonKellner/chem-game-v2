# TDD 1947: what a gate left out is run by name before the ask

**Seen.** A gate has a limit of time, and leaves out some 600 tests beyond it. Three times on 2027-01-02 a stage broke, or brought, a test
that its own gate had left out, and it showed on main or in the next train:

- Stage 1897 broke `lab_tests.stream.9`. Its own gate (run 53256393724) left that test out, with nine cases of `test_sm1_rows.cpp`,
  the file of its own new test. So did its train's (run 53279550261).
- Stage 1875 and `structure_cards.3`; Stage 1850 and its own file.

**Now.** `make ask` reads what the gate it found left out for its time (`tools/ci.py left`), and names those of them the stage is about
(`tools/left_tests.py`). Until they have passed by name, it does not ask, or asks with INCOMPLETE and its reason. It prints the one
command that runs exactly those.

A test is the stage's own where:

- its file is changed, or includes a changed header of the tests;
- a line the branch adds to a document names its file;
- its title ends in a stage that the code names within three lines of a change. 1897's change stands beside "Stage 1354: its stream
  on its glass's own layer", and `stream.9` is Stage 1354's test.

A branch that changes tools and documents alone has none: no test of the game reads them. (Asked of this stage itself, the tool had named nine, for
this document tells of `test_sm1_rows.cpp`.)

A header read by more than 40 test files names none of them by itself, and the ask says so.

**What counts as run.** A run on the runners by file, title or pattern, where nothing under `native/`, `data/` or `engines/` differs from
the commit asked: a document changed afterwards asks for no second run. A run that failed is named with its number.

**Measured** on main's last stages and the gates they had. 1897: 16 tests of 612, `stream.9` among them. The twelve before it: 0 to 23,
half of them 5 or fewer.

**Beside it: a commit of digits alone** (Sep, run 53279693423). `tools/ask_gate.py` read a commit cut to nine letters as one only where a
letter a to f stood in it; once in 70 none does, and a true "The gate passed on 554088094" was called a false claim, in asks and in its
own self-test. A word of digits that git knows as a commit is one now.

**Not done.** A broken test that no changed line, document or header points at is still found by main. The other half, a run of them by
itself for each stage, waits for a week's count: `python3 -I tools/left_tests.py --week` says how often an ask waited, and which tests
failed. To the Judge a week after the land.

Tests: `left_tests_self_test`; `ask_gate_self_test` (the commit of digits); `inbox_self_test` (the ask refused, and asked with INCOMPLETE).
