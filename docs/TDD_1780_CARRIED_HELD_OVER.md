# TDD 1780: the carried play's graphics-card record held over every kept reading

Stage 1765 lowered 24 rows of `bench/carry/carried_gpu.json` to the worst of three readings on the Mac. After it, main's
carry hold failed on 384501324 (Stages 1765 and 1776) on one row: set down's worst share read 17.14 % (frame 535). 1765
had recorded 14.53 %, which allows up to 16.71 with the tolerance (15 %, at least 1.5). The hold on 3f8e8fcb4 (1765 alone)
had passed 20 minutes earlier. 1776 changes only what the hover card writes. A fix forward (the Judge, 2026-12-31).

## The cause: one frame with two readings

Set down's frame 535 reads 14.3 % or 17.1 %, back and forth, on the same code. The tally of every carried_gpu reading in
main's holds (`verify/holds.log`, 179 readings) for set down's worst share:

| Worst share | Frame | Readings |
|---|---|---|
| 14.3 | 535 | 54 |
| 13.9 | 603 | 42 |
| 14.8 | 603 | 30 |
| 14.5 | 603 | 19 |
| 17.1 | 535 | 11 |
| 13.9 | 538 | 8 |
| 16.7 | 535 | 7 |
| 15.2 | 538 | 3 |
| 14.4 | 602 | 2 |
| 13.9 | 535 | 2 |
| 13.4 | 583 | 1 |

Since 1739 landed: 17.1 (535) on 4c512aa2c and 74650f344, 14.5 (603) on 4d4237ace and bc9436ef0, 14.3 (535) on
d6ef44fc1, c68a1c4be, 4e5ae08c2 and cc8d7c679, and 17.1 (535) on main's failed hold. 1765's three readings read 14.29,
14.53 (frame 603) and 14.29: all three fell on the low values, so the worst of three was too few to see the spread. Why the
frame has two values goes to row 1304 (the unsteady carry hold), with the O42 study.

## What changes

- set down `share_worst`: 15.65, main's value before 1765 (allows 18.0), from 14.53.
- to pour `over_share`: 1.78, main's value before 1765, from 1.77. A kept reading (bc9436ef0) printed 2.3. The log prints
  one decimal, so the reading lies between 2.25 and 2.28 (it held 1.78's limit of 2.28 then), and 1.77's limit of 2.27
  may not hold it.
- Nothing is set above its value before 1765.

## The other 22 rows

Each row 1765 lowered was held against every carried_gpu reading in main's holds of the same code: since 1739 landed
(fae7b8c19), and for upright, pour and the whole play (all) only since 1759 landed (cc8d7c679), because those figures carry
1759's slip. Every one holds every such reading (`tools/carry_record.py`'s own limits). The highest kept readings, against
the limits now:

- across: share 2.6 (2.84), jump share 4.0 (4.49).
- before another: worst 10.8 (11.13).
- set down: hole most 5 (8).
- all: share, worst, O50 frames, over share and jump share within their limits on both readings since 1759.
- upright and pour: two kept readings since 1759, besides 1765's three. Upright's share is 3.4 (3.77), its worst 12.5
  (14.38) and its jump share 4.5 (4.98). Pour's share is 4.6 (5.04) and its worst 13.2 (15.86). O50 broke in no frame of
  either.

The upright and pour rows rest on five readings in all. Their figures read close together (1765's three: upright 3.43,
3.36, 3.37, pour 4.5, 4.51, 4.58), so no new reading was taken. If one breaks on main, it gets the same treatment.

## Checks

- 1765's three readings hold the record (`carry_record.worse`). So does main's failed hold: 17.1 is within 15.65's limit
  of 18.0.
- `tools/carry_record.py --self-test` passes.
- No graphics-card reading was taken for this stage, and no code changes.
