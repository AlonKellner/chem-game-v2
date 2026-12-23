# TDD 1036: a branch boarding on its records verdict has them made on the train's tip before CI

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 18:58)

The game train of 973, 999, 998, 985, 914, 959, 978 and 980 (early run 51403997032 on abf72df92) failed on quota, vacuum and vapour's golden records. 998's own gate had failed on exactly those (run 51393235466), and it boarded on Stage 757's verdict 'records'. No merge marked them, so the train's tip did not make them. Its CI would fail on them, Stage 618 would mark and make them, and CI would run again: a whole round lost for eight stages.

| Phase | What | Test |
|---|---|---|
| 1 | train own_gate: a 'records' verdict keeps the experiments it named, by the tip judged (RECORDS_OF). merged_train marks them at the branch's merge, beside a merge's both-sides records and Stage 1008's, and they are made once on the train's tip before its CI. At most RECORDS_MAIN_MOVED_MOST (10); a larger set is left to CI's runners. LAND_RECORDS_BOARD_MARK=0: left to CI, as before. | train self_test_1036 |

Not in this stage: golden records an early run failed on that the tip's own making did not mend, made before the moved tip is pushed (Watch's (b)). It needs the early run's partial failures read mid-run. The case at hand is 998's, which phase 1 covers.
