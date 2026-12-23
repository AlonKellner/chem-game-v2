# Stage 762: main's red is main's in a branch's first run

The Inbox, 2026-12-22: a tooling gap found when the chemsim chain (717, 718) was held. Tooling only: no behaviour of the
lab and no record moves.

## Why

A branch's commit gate runs first, in its build job, the entries its last gate failed on (Stage 410, `ci.py
branch-failures`); one that fails again fails the job, before a shard. `lab_tests.ghost.1` fails in main's own
verification (since Stage 591's merge; Stage 683 its fix), and `ci.py known` lists it. Once a branch's gate had failed
on it, every gate after ran it first and failed in the build job. The train forgives main's known failures in a
branch's own gate only where the gate failed on entries alone (`run_failures`' `only_tests`); a build job's failure is
"more than entries", not forgiven. 717 and 718 left the train on main's fault.

## What

`tools/ci.py`: `branch_failures(..., known=None)` leaves out the entries main's verifications fail now (`mains_own`:
`known_failures` on `main_tip_sha`, origin/main or GitHub's), and says how many in its reason (the step's log). Where
main's cannot be read (offline), none is left out, as before. `run_failures` and `only_tests` are unchanged (Flow's 757
reads them). A shard that runs such an entry fails on an entry, which the train forgives as main's; main's own
verification runs it as ever: nothing is excused there.

## Checks

`ci.py --self-test` (ctest `ci_self_test`): an entry of main's left out and said; all of them left out; main's unread,
every one runs.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `mains_own`, `branch_failures` | done |
| 2 | Self-test, docs | done |
| 3 | Sign-off (the inbox), land PRIORITY=1 | |
