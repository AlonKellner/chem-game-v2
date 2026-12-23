# TDD 1090: a train one of whose branches was taken out ends at the conductor's next look

Tooling only: no behaviour of the lab and no record moves. Made on Stage 1089 (its early run's watch).

## Why (Watch, 2026-12-23 23:50)

Stage 1035 ends a train whose every branch was taken out of the queue while it rode, before its push to main. One with some branches out ran on. The game train was made again at 23:48 as 4733d31cc, still carrying 951 (out at 23:41) and 1061 (out at 23:42). Its records, 102 files over 33 minutes, were made for it, and it was pushed to CI for a round whose verdict could not be used. Flow cancelled run 51466966345 by hand at 23:52; settle then made the train again without the two.

| Phase | What | Test |
|---|---|---|
| 1 | train early_fatal_watch: at each look while the train's records are made, a branch of it taken out stops them (land.STOPS, Stage 1089). | train self_test_1090 |
| 2 | train gates: CI's wait (and its push, Stage 1076) stops where any branch was taken out, not only all. settle makes the rest a train again without it (Stage 1035) and cancels the run. LAND_OUT_ENDS=0: only where every branch is out, as before. | train self_test_1090 |
