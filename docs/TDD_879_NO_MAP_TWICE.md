# TDD 879: an entry that gives no map is not run for it every three hours

Tooling only: no behaviour of the lab and no record moves. A fix of Stage 772.

Stage 772's refresh runs, every three hours, the entries with no map or an old one. The first on main (run 51196294195,
2026-12-22 23:20) took 182 runner-minutes: the build 20, two shards 9, and the third 151, of which 25 entries took under a
minute and `carry_record` 150, to the run's stop. It gave no map, so it was stale still: each refresh, seven a day, would
have run it to its stop again, some 17 runner-hours a day.

| Phase | What | Test |
|---|---|---|
| 1 | An entry that ran 15 minutes or more under coverage and gave no map is written into the map as such (`stopped-1`): `impact.load` leaves it out, so every reader has it as one with no map, and it is not stale until its test file changes or a week passes | `tools/test_impact.py` |
| 2 | A refresh's shard stops at an hour, not two and a half; what had not begun is the next one's | `impact.yml` |

The nightly whole map still runs it, once.
