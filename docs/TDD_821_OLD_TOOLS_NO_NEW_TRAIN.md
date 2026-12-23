# TDD 821: a conductor on older tools makes no new train

Tooling only: no behaviour of the lab and no record moves.

## Why (the inbox, 2026-12-22 21:35)

The conductor already starts again when main's tools change under it (Stage 334). Where a lane's train is running, it
hands over instead (Stage 506): a new conductor on the newer tools takes the free lanes, and the old one "ends with the
train it has". But the train it has went on making trains:
- a train made again on records that moved (Stage 618);
- the halves of a failed train;
- a stacked train.

So the conductor started at 18:24 held the game lane until about 21:25, three hours on older tools. At 21:25 its train
made again left 665, 698 and 725 out for "an Unreleased entry below a released one", which the tools of Stage 805
version well (0.819.1, checked on main).

| Phase | What | Test |
|---|---|---|
| 1 | `HANDED`, set where the conductor hands over: `conduct_once` makes no train (its branches stay queued, for the new conductor), and no stacked train is started | `train --self-test`: conduct_once with HANDED set returns [] and asks prepare nothing |
