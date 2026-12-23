# TDD 796: a queued branch's bases take its place and priority

Tooling only: no behaviour of the lab and no record moves.

## Why (the inbox, 2026-12-22 19:10)

A branch made on stages not landed waits for them (Stage 687). Where they were queued behind it, it held a high place
while they waited at the back.

At 19:10, 5 of the 26 queued branches were held this way:
- 734 (4th) and 739 (7th) behind 717 and 718 (22nd and 23rd);
- 693 and 692 behind 675 (11th);
- 745 behind 733 (12th).

A train takes 6 at most (Stage 774), so the bases often missed it.

| Phase | What | Test |
|---|---|---|
| 1 | `inherited`: a base takes the highest priority and the earliest place of the branches made on it, half a place before each, to a fixed point (a base of a base too). `lane` orders by it. `LAND_INHERIT=0`: the queue's order alone. | `self_test_796`; on the live queue at 19:12, 717 and 718 come just before 734, 675 before 693 and 692, 733 before 745 |
