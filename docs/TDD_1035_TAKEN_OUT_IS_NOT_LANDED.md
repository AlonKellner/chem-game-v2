# TDD 1035: a branch taken out is not landed by the train still carrying it

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 18:41)

Sep took 909 out of the queue for a known fault (Stage 987's make land-out). Its train 03f463834, carrying 909 alone, ran on on CI, as Stage 987 had it ("that train still carries it"). Two gaps:

- **Safety:** a stage is taken out because someone knows it is wrong, often by a test the train leaves to main (924's two faults were found only by a whole run). Had CI passed, the train would have landed it anyway.
- **Runners:** a train all of whose branches were taken out has nothing left to land, yet holds its lane and runners to its end.

| Phase | What | Test |
|---|---|---|
| 1 | train settle: a carried branch taken out of the queue since it boarded (its state "stopped", taken_out's hint) is not landed. Before anything is pushed to main, the train ends; its run is cancelled where still going; the rest are queued again and made a train again without it. | train self_test_1035 |
| 2 | train gates: a train whose every branch was taken out stops waiting for CI (the stop its wait already polls), so settle ends it at once and cancels its run. LAND_OUT_LEAVES=0: as Stage 987 had it. | train self_test_1035 (carried_out) |
