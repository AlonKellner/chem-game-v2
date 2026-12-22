# TDD 736: an idle lane boards the oldest branch held for its own gate

Tooling only: no behaviour of the lab and no record moves. Flow's bottleneck list, item (1) (the Inbox's yes, 2026-12-22;
Dev told: train.py is Flow's now).

## Why

Sign-off to merge took 144 minutes at the median in the 36 hours to 2026-12-22 11:00 (p90 477). A branch's own gate is
asked when it is queued (Stage 477) and the conductor holds it until that gate passes, up to `OWN_GATE_WAIT_S` (90
minutes); a branch that would ride alone boards at once (Stage 489). With two or more queued and every one held, the lane
had no train at all: the train log of 12-21/22 shows up to 31 branches held at once, while 62 of 80 trains carried one
branch.

## What

| Phase | What | Test |
|---|---|---|
| 1 | `boarding(..., idle=True)`: where nothing boards and some are held, the oldest queued (by `at`; GitHub silent for its gate aside) boards alone, said once a tip; the rest stay held | `train.py --self-test` (`self_test_447`): idle, the older boards; a train running (not idle), both held |
| 2 | The conductor's lanes ask it idle where the lane is free (`boarded(entries, idle=True)`); a stacked train (`aboard`) never | the same |

A branch so boarded is judged by its train's full gate, as one riding alone is: a red own gate found later fails that
train alone, one train's cost, against the lane's idle wait.
