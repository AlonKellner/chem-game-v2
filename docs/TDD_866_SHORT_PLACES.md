# TDD 866: short runs' own places beside the slots

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow's measure, 2026-12-23 00:42)

Short small runs (2 slots or fewer, 30 s or less) waited:
- 195 s at p90 in the 4 h before Stage 825;
- 35 s in the hour after it;
- 139 s in the hour from 23:42 (97 runs).

The 17 that waited over a minute came in bursts: 4 to 6 at once at 00:14 and 00:25. They waited behind the 2 quick places while records' runs held the slots: s720-copper_cycle (4 slots, 442 s), times-record (5 slots, 318 s), pace-parts, alum-pace.

| Phase | What | Test |
|---|---|---|
| 1 | SHORT_PLACES (2; SLOTS_SHORT_PLACES=0: none): a short small run takes a place of its own when the slots and the quick places are full, as a quick place is taken (no game window open, the GPU free). At most 2 cores over the machine's 12 for 30 s each. | slots self-test: with every slot and quick place held, a short run runs (75 without the places), a 40 s one waits |
