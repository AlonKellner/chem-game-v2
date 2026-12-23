# TDD 1067: a failed train's CI run ends once it is made again

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 20:58)

Train 01533319c was judged failed at its first failed job (Stage 499), bisected, and made again without 780 at 20:43. Its CI run 51428736552 went on: 14 jobs in progress and one waiting at 20:58, while game-2's train d9689d2a5 had jobs waiting for runners. Nothing reads that run after the train is made again: the new tip's run is its own. Flow cancelled it by hand at 21:00.

| Phase | What | Test |
|---|---|---|
| 1 | train settle: once a failed train is made again without its culprit, or halved, its CI run is cancelled there and then (where CI judged it), said in the log, as a moved tip's early run is (Stage 1012). LAND_FAILED_RUN_ENDS=0: left to run out, as before. | train self_test_1067 |
| 2 | Self-tests 337 and 415, which settle failed trains, fake cancel_run: no self-test asks GitHub to cancel a run. | train self-test, with a gh that logs its calls: none |
