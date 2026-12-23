# TDD 932: an entry said to be main's by hand counts as main's known failure

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23)

The train cf07b7132 (785) failed on lab_tests.freezing_lab.4 alone. The entry fails on main's own 3abc4bf63 too: Watch ran it on this Mac from the train worktrees' builds. Screen has the fix as urgent.

Main's verification had not run the entry yet, so Stage 337's known failures (read only from main's own runs) did not name it. The conductor would put 785 out, then the next train's branch after it, for a failure that is main's.

| Phase | What | Test |
|---|---|---|
| 1 | `python3 -I tools/train.py known ENTRY MAIN_SHA WHO 'why'` writes train.known_by_hand.json; `known --drop ENTRY` removes one. main_known merges these into main's known failures: shown with who and why, and seen by the alarms (Stage 628) and the ledger as any other. LAND_KNOWN_MOST_H (24 h) holds them from when said. | train self_test_932 |
| 2 | Watch's guards: one entry by its full name, never a pattern; MAIN_SHA must be on origin/main; the train still runs the entry and says it is main's, by hand; the entry is dropped by itself when the newest of main's own verifications on a main at or past MAIN_SHA ran it and passed it (as ci.py's Stage 699 clears a remote run's). | train self_test_932 |

Not done: the command does not run the entry itself at MAIN_SHA. Whoever says it has run it there, as Watch did.
