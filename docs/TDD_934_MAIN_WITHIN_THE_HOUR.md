# TDD 934: main's gate ends within the hour

Tooling only: no behaviour of the lab, no limit and no record moves; the same tests run, for the same runner-minutes.

A train leaves the long entries past its 1,200 s to main's gate, which runs after every land. On 2026-12-23
`lab_tests.freezing_lab.4` (37 to 108 s) broke with Stage 764, was left out of its gate and its train as meant, and main's
gate did not say so: none had finished since 06:57. How many shards of a gate run at once is told once, when its build ends,
by what is free beside a train (Stage 408); main's of 06:56 (run 51270785648) was told one of 12, and every later land's run
waited behind it or was replaced there.

Of 31 finished runs of main's gate from 12-22 06:58, those of 10 to 12 shards told six at once took 12 to 55 minutes from
their first shard to their last; the two told one took 67 and 170.

| Phase | What | Test |
|---|---|---|
| 1 | `ci.py parallel_of`: main's gate at least `MAIN_LEAST` (4) at once, a train's gate running or not | `ci.py --self-test` |

Four: three waves of shards of 8 to 15 minutes, 24 to 45 minutes. A newer land still replaces the run that waits, never the
one that runs, so while stages land one ends about every hour. What it costs is up to three more of the 20 runners while a
train runs.
