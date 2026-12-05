# TDD 209: CI's cancelled runs and main's wait for the pre-land (Stage 209)

A fix to Stage 192 (`docs/TDD_192_CI_SHADOW.md`, the redesign's T-DEV-8), from its first hours in shadow. **No
behaviour changes**: nothing the game does, nothing a land passes; CI's verdicts only.

## What was wrong

- **A cancelled pre-land run's verdict said failure.** A second `make pre-land` (main moved) pushes `land/<branch>`
  again, and the first run is cancelled (`cancel-in-progress`). Its verdict job ran `if: always()`, found the build
  cancelled and failed. The fe session saw two (stage-203's 82e6941fa, stage-205's d527df537) and asked; `make
  ci-compare` counted them as disagreements.
- **Main's run did not wait for the pre-land.** `tools/ci.py landed` looked for the pre-land's check
  `gate (full) / verdict`, which GitHub makes only when that job starts. At Stage 192's land the pre-land had just
  been pushed (main had moved: the land made it again), main's run found no check and ran every entry (1,688, 24
  minutes) where the pre-land's would have left it what the version changed.

## The fix

- `gate.yml`'s verdict, and `main.yml`'s sanitizers' job after the full gate, run `if: !cancelled()`: a failed shard
  still fails the verdict; a cancelled run has none.
- `tools/ci.py`: `preland_run(sha)`, the newest `preland` workflow run on a commit (there from the push on).
  `landed` waits for it (40 minutes at most, as before) and returns its id; `compare` reads it for a pre-land's entry,
  so a cancelled run is `cancelled` (no verdict, not a disagreement), and a failure logged before this fix is read
  again.

## Tests

- `tools/ci.py --self-test` (ctest `ci_self_test`): a run queued, then passed, waited for and taken; a cancelled run's
  state; a cancelled run agrees with nothing and disagrees with nothing.
- `make ci-compare` on the machine's log: the two failures read again as cancelled; 4 with both verdicts, 0 disagree.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The verdict not for a cancelled run; `preland_run`, `landed`'s wait, `compare` | done |
| 2 | On the runners: a pre-land pushed twice (the first cancelled: no verdict); main's run at this stage's land taking the pre-land's state | in progress |
