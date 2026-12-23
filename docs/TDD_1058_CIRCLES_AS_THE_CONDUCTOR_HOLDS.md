# TDD 1058: a circle in the queue is told as the conductor holds it now

Tooling only: no behaviour of the lab and no record moves.

Stage 1044's alarm fired on 2026-12-23 at 19:57 for 780, 827, 880 and 939. 780 and 880 did hold each other (each queued
behind the other: 880 had left the queue and come back). 827 and 939 did not: 827 was behind 880, which is made on 827, and
since Stage 1043 the conductor drops such a hold at its next round.

| Phase | What | Test |
|---|---|---|
| 1 | `hold_cycles` leaves out "behind" a branch made on the one held | `errors.py --self-test`: the four as they stood give 780 and 880 alone; 827 and 880 alone: none |
| 2 | `gate_failed` is not said of a branch queued at another tip than the one that failed (909, 955 and 779 were said again after they were mended and queued) | the same: another tip, none; the failed tip itself, or not queued: said |

A gate that fails on the very tip that is queued is said as before.
