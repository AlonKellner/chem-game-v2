# Stage 1407: no train held for a set nobody makes

Tooling; no behaviour, no record moves. Found by Watch, 2026-12-25 15:10 UTC; caused by Stage 1392's hand-over.

At 14:51:49 a conductor handing over held its passed game train (1389, 1307, 1371) for the game-2 lane's set of nine, to be
made again (Stage 892). Handing over, it made no new train. The next conductor has one game lane (Stage 1392), so the nine
had to board the game lane, which the first still held. Each waited for the other: no game train from 14:52 to 15:11:51,
when the set's record was taken out by hand. The hold would have ended by itself after 90 minutes (`PROTECT_MOST_S`).

## The change

`protected_wait` asks at each look, a minute apart, whether a conductor runs the lane it waits for (the lane's lock,
`lane_elsewhere`; this process's own lanes too). At the third look in a row with none (`NOBODY_LOOKS`) the train lands, or is made
again on the main of now, as after any hold. A lane idle between two of its trains is seldom free that long; where it is,
the set is made again once more, and nothing is lost but that.

One game lane alone could meet it too, by a record left from two: the rule asks nothing about a hand-over.

## Test

`self_test_1407`: held while the lane runs; let go at the third look with nobody; a lane idle for two looks holds on; the real
lock tells a lane run by this process from a free one. Without the rule it fails.
