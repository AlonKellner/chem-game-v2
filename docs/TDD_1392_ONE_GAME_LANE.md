# Stage 1392: one game lane

Tooling; no behaviour, no record moves. Asked for by the inbox (2026-12-25 13:34 UTC, no game stage landed in an hour;
the yes to build it, 13:45).

## Measured

`train.log`, the game trains from 12-24 00:00 to 12-25 13:35 UTC, by how each ended:

| End | Trains | Stage rides | Minutes |
|---|---|---|---|
| landed | 56 | 170 | 1709 |
| main moved past it before its verdict | 29 | 128 | 879 |
| passed, then main had moved | 10 | 21 | 505 |
| a stage taken out while it rode | 13 | 78 | 322 |
| failed | 5 | 28 | 129 |
| cancelled | 1 | 4 | 63 |

Where a train of one game lane landed while the other lane's was under way, that other never landed as it was: 39 of 39.
Both are made on main, and a game stage's change is one that nearly every other's gate reads (a header, `data/`, the
schema), so the verdict does not carry over. What the second lane gated beside the first, it gated for nothing, on the
same 40 runners. (Trains with no stage list in the log, 13, are not counted.)

## The change

`GAME_LANES` (1): the conductor gives no train to a game lane past it (`lane_off`). The first lane's next train is stacked
on the one under way (Stage 309), as before: made on its tip, gated with its change, landed over it.

- **Most a train carries**: `TRAIN_MOST`, 10, unchanged. With the stacked train, 20 branches ride at most.
- **The first train fails**: the stacked train was gated with the culprit's change, so it cannot land as it is: its run is
  cancelled and its branches ride the next train, with the first's others, the culprit left out alone. No branch leaves
  the queue for another's failure.
- **The tooling lanes** stay two: their verdicts hold over each other's lands (Stage 656).
- **At the handover** a game-2 train an older conductor still runs is left to it, its branches not boarded twice. A set
  game-2 was to make again boards the game lane, its record going along (Stage 1194).
- `LAND_GAME_LANES=2`: as before.

## Tests

`self_test_1392` runs the conductor itself (`conduct`): the stacked train lands after the first; the first failed, the
next train is the first's other and the stacked train's, and they land; 20 more queued, no train over `TRAIN_MOST` and
none on game-2's refs over four whole rounds of the conductor beside the first gate; with two lanes, game-2 does take one
in the same rounds. `self_test_506` (the handover)
runs for one game lane too: the train an older conductor still runs keeps the lane, and the next follows it. With `lane_off` ignored, or the bound taken out of `lane`, it fails.

## To be reported, a day after its land

Game landings an hour before and after, rides lost to main moving (149 in the 37.6 h above), runner-minutes. If landings
have not risen in a day: `LAND_GAME_LANES=2`, and the inbox told.
