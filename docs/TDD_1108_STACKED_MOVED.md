# TDD 1108: a stacked train main moved past ends before CI's verdict, as the lane's own train does

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-24 02:56)

The stacked train e96250876 (1066, 944, 880, 978) was gated on cebfd40d3, the train below it, which had landed. 800 then landed on the game-2 lane (e253081c5). Together the two left some 100 records to make again, so the stacked train's run could pass only for a tip that could not land as it was. Stage 1076's check (doomed: main moved past the train, and its verdict would not carry over) was given to the lane's first train alone. The stacked train would have run its full CI, about 40 minutes and 25 jobs, and only then been made again. Flow ended it by hand at 02:56:54: 978 taken out (1035), its run cancelled.

| Phase | What | Test |
|---|---|---|
| 1 | train stacked_doomed: a stacked train's Gating asks doomed too, with the train below as its main, once that train is in main (main at it or past it). While main is at the train below, or the train below has not landed, it says nothing. Once main has moved past, it gives doomed's answer, and gates and settle end the train as 1076 does (moved_ends: its run cancelled, its branches made again). LAND_STACKED_MOVED=0: as before. | train self_test_1108 |
