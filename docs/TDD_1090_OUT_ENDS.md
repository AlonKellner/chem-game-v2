# TDD 1090: a train one of whose branches was taken out ends at the conductor's next look

Tooling only: no behaviour of the lab and no record moves. Made on Stage 1089 (its early run's watch).

## Why (Watch, 2026-12-23 23:50)

Stage 1035 ends a train whose every branch was taken out of the queue while it rode, before its push to main. One with some branches out ran on. The game train was made again at 23:48 as 4733d31cc, still carrying 951 (out at 23:41) and 1061 (out at 23:42). Its records, 102 files over 33 minutes, were made for it, and it was pushed to CI for a round whose verdict could not be used. Flow cancelled run 51466966345 by hand at 23:52; settle then made the train again without the two.

| Phase | What | Test |
|---|---|---|
| 1 | train early_fatal_watch: at each look while the train's records are made, a branch of it taken out stops them (land.STOPS, Stage 1089). | train self_test_1090 |
| 3 | train prepare: a branch taken out while its train was made keeps its "stopped". Before, the end of prepare wrote "on its way" over it: at 23:48, over 951's and 1061's. That hid them from settle's take-out (Stage 1035), and 4733d31cc, cancelled at 23:50, was "failed: halved" instead. | train self_test_1090 |
| 4 | train remade_from: a failed train made again (halved, or its culprit left out) takes only the branches still queued at the tip that rode. One taken out or queued again at another tip meanwhile waits for its own round (Watch, 23:55: the halved train merged 951 again, which had left the queue, without its mended tip 2fa4d66a9). | train self_test_1090 |
| 5 | train conduct_once: a stacked train being made on a train that failed is let go when that train's verdict comes. Its records stop (Stage 1089's STOPS for its scratch), and once made its branches are queued again as they were and its early run cancelled (unmade), on a thread. The failed train still settles at once (Stage 630). Before, it was let go only after the failed train was made again in full, halved or bisected: 6e503b0b6 (1054), stacked on 4733d31cc at 23:53 after that train had ended at 23:50, failed phase_family.1 by 951's fault from below (Watch, 00:05). | train self-test 630 |
| 2 | train gates: CI's wait (and its push, Stage 1076) stops where any branch was taken out, not only all. settle makes the rest a train again without it (Stage 1035) and cancels the run. LAND_OUT_ENDS=0: only where every branch is out, as before. | train self_test_1090 |
