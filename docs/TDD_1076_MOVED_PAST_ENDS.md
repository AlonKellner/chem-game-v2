# TDD 1076: a train main has moved past is made again before CI's run, not after it

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 21:55)

Train 87b195dad carried 827, 998, 939, 999, 909, 941, 973 and 985. The timeline:

- 20:43: the train was made on main b89d817fb.
- 20:50: main took 1025, 1024, 1016 and 992, which changed records the train also changed (battery, boyle, density_column).
- 20:43 to 21:12: the train's records were made.
- 21:12: the train was pushed to CI.
- 21:50: CI passed, after 37 min, 28 jobs and 227 runner-minutes.
- At settle, the train was made again: "main and the train both changed bench/verify/battery...".

The verdict was worthless before its CI run began. The eight stages, and the nine queued behind them, waited another round.

| Phase | What | Test |
|---|---|---|
| 1 | train doomed: settle's own test (carried_over), asked over main as it is now, once a main tip: why the train would be made again, or None. None where main has not moved, where the verdict carries over, or where the train's branches landed meanwhile (landed_meanwhile, settled as they are). RECHECK is left as it was. | train self_test_1076 |
| 2 | train gates: the test is part of CI's stop. It is asked before the push (ci_gate: not pushed) and at each poll while CI runs. Where it says "made again", the gate's verdict is "moved"; the local tier is not waited for. | train self_test_1076 |
| 3 | train settle "moved": its run is cancelled and its set is kept for the lane's next train (protect, proven_kept), as settle keeps one main moved past at the end. LAND_MOVED_ENDS=0: settled at CI's end, as before. | train self_test_1076 |
| 4 | Gating passes the test to a gates that asks it; the self-tests' fake gates take none. | train self-test |

Not built here: the second half of Watch's rule, where a second game lane's train that changed the same records waits while the first is at its records or CI. That has a price (a green train may wait) and is ranked separately.
