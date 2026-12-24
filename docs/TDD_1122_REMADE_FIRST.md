# TDD 1122: while a remade set is made again, no other lane boards a branch over it

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch's rule; the inbox's yes on q1025, 2026-12-24)

Trains made again because main moved under them: 33 on 12-22 and 45 on 12-23. 1066's train (seven stages) was undone three times on 12-24 before it landed at 05:00. Stage 892 already protects a remade set, but only at the other lane's land. By then that lane's train had boarded, gated and passed. It then waited, or, past the hold, voided the remade set again.

| Phase | What | Test |
|---|---|---|
| 1 | While a lane's remade set (its Stage 892 record: all of it queued, PROTECT_MOST_S at most) is made again, every other lane boards only the branches apart from it, the direct lands included. Apart is judged by `apart`, as a second game lane's is: no file both change but documents, and no entry both reach. A reach not known, or a branch that can't be read, counts as not apart. The set's own branches board as before. LAND_REMADE_FIRST=0: as before. | train self_test_1122 |

To be reported to the inbox after a day: trains made again per day, before (12-22: 33, 12-23: 45) and after.
