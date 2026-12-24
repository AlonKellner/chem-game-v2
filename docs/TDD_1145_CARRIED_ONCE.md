# TDD 1145: a stage carried below is said once a carrier, and one on main already is settled landed, not carried again

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-24 08:10)

BELOW_SAID kept only the last carrier of a stage carried below (Stage 1060). 1106, 980, 959 and 965 are each held whole by several queued branches, which the lanes ask about in turn, so every look differed from the last one said: all 48 log lines of 08:10 were this. And 959 and 965 have been on main since 07:42 (inside 1045), yet still read as "left by a conflict", so they were carried again.

| Phase | What | Test |
|---|---|---|
| 1 | hold_stacked's carried stages go through `carried_once`: each (stage, carrier) pair is said once. A stage on main already (on_main) is not carried again, and its state is settled landed once. | train self_test_1145 (@beside) |
