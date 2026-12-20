# TDD 604: a session's record held where it is checked (Stage 604)

**In short:** a session that moved from its record now fails the check that is about the record (`pressure_session`,
`make sessions-check`), not the self-test of the tool that compares records. No behaviour of the lab changes, and no
record does.

## 1. What was found

Torch's session (T-BURN) saw stage-565 and stage-587 fail their gates on 2026-12-20 (runs 50567220455, 50567437939):
"train_shape: session_record failed (1) as core full on land/train's gate checks it out". It took the failure to be
main's: a pressure record gone stale after Stage 585's kernel change.

Main was not stale. On main's build (284a4d538), both sessions reproduce their records digest for digest, and
`session_record` passes. The branches had drifted:
- stage-565 re-recorded the sessions at cb9719c71;
- it then merged main, which brought Stage 585's nuclei trapezoid;
- the merged build moves pressure's digests, every reading within its resolution ("0 moved").

`train_shape` runs a branch's self-tests with the branch's build against the branch's checkout. "As asan full on
main's gate" names the shape of checkout it imitates, not main's tree.

Two faults made this read as a tooling failure on main:
- `tools/test_session_record.py` (Stage 147) used `bench/sessions/pressure` as its fixture. Its first case asserts
  "digest for digest", so a session that moved failed the test of the tool, under a self-test's name.
- `make sessions-check` piped `chem_tool run … --check` into `tail -1 || exit 1`. The exit was `tail`'s, so no session
  that moved ever failed it. `docs/WORKFLOW.md` ("a stage that changes no behaviour holds the digests: `make
  sessions-check`") relied on it. The gates' `pressure_session` and `lab_tests.demo_record` held the digests all
  along, so nothing got past the gate; only the command a session runs by hand said yes to anything.

## 2. The fix

- **`test_session_record.py` makes its own record.** As it begins, `chem_tool bench pressure.json --record`
  writes it (0.4 s), and every case is made from it. `bench/sessions` is no longer read, and its ctest label
  `reads:bench/sessions` is gone. Whether a session holds its record is checked by `pressure_session` and
  `lab_tests.demo_record`, and by `make sessions-check`.
- **`make sessions-check` fails when a session is not digest for digest.** It prints the readings that moved and
  says `make sessions`, which re-makes a record whose readings all stay within their resolution.

## 3. What was checked

- `test_session_record.py native/build-core/chem_tool` passes on main's build. Its five cases (same, digest, within,
  beyond, alone) are unchanged and still fire.
- `make sessions-check` on main's build: both sessions reproduce their records, exit 0.
- With one pressure digest zeroed by hand, `make sessions-check` prints the session's difference and
  "!! pressure: not its record digest for digest (3): make sessions", and exits 1. The record was restored from git.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 604.1 | The self-test makes its own record | done |
| 604.2 | `sessions-check` fails on a moved session | done |
