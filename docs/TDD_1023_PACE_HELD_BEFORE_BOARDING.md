# TDD 1023: a game branch's pace held on the Mac before it boards

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow's scoping of 2026-12-23; the inbox's q852, with Gate's q853)

Today's trains failed on the Mac's instruction counts in verify_golden: kc 1.26x, vapour 1.65x and beer about 1.3x, against the 1.25x limit, found by the train's local tier. No branch gate counts instructions, because Linux has none. Each failure sent the train's other stages round again: 827's two trains, and 921 left out (Stage 1021 now asks main alone before blaming the first merge).

Stage 676 held a branch's pace at its land, and Stage 776 moved that hold to main after the land. This stage holds it at the branch's land again, as a stopgap. Gate's ARM pace job (Stage 997) will replace it once it refuses reliably in the branch gate. The swap is one switch, LAND_PACE_BRANCH=0, and the two never both run on a branch.

| Phase | What | Test |
|---|---|---|
| 1 | land.py pace_held: LAND_PACE defaults to LAND_PACE_BRANCH ("1"). A branch whose files can move an experiment's cost (pace_moved) has its short experiments' instructions held at its land (make pace-hold on its build, about a minute, once a build), before it is queued. | land self_test_1023: held by default; not with LAND_PACE_BRANCH=0 |
| 2 | land.py land: a branch already queued by its sign-off (Stage 1018's queue-signed runs no hold) that then fails the hold at its session's land is taken out of the queue (train.taken_out) until it holds. | py_compile; Stage 987's taken_out |

It holds the branch's own build, not the branch merged with main: a branch that has not merged main lately is held on an older base.
