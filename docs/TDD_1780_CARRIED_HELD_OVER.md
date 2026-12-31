# TDD 1780: the carried play's graphics-card record held over every kept reading

Stage 1765 lowered 24 rows of `bench/carry/carried_gpu.json` to the worst of three readings on the Mac. After it, main's
carry hold failed on 384501324 (Stages 1765 and 1776) on one row: set down's worst share read 17.14 % (frame 535). 1765
had recorded 14.53 %, which allows up to 16.71 with the tolerance (15 %, at least 1.5). The hold on 3f8e8fcb4 (1765 alone)
had passed 20 minutes earlier, reading 14.3. 1776 changes only what the hover card writes. A fix forward (the Judge,
2026-12-31).

## The cause: frame 535 reads 14.3 or 17.1 on the same code

Every carried_gpu reading of main's holds is kept in `verify/holds.log`: 179 readings. A reading's commit is the hold
named on the next `main_holds: SHA: carry` line, which the holds write after their runs. Since 1739 landed, set down's
worst share read:

| Hold | Worst share | Frame |
|---|---|---|
| fae7b8c19 (two holds) | 14.3, 14.3 | 535 |
| 74650f344 | 17.1 | 535 |
| 4d4237ace | 17.1 | 535 |
| bc9436ef0 | 14.5 | 603 |
| d6ef44fc1 | 14.5 | 603 |
| c68a1c4be (Stage 1769) | 14.3 | 535 |
| 4e5ae08c2 | 14.3 | 535 |
| cc8d7c679 (Stage 1759) | 14.3 | 535 |
| 3f8e8fcb4 (Stage 1765) | 14.3 | 535 |
| 384501324 (Stage 1776) | 17.1 | 535 |

1765's three readings read 14.29, 14.53 (frame 603) and 14.29. All three fell on the low values, so the worst of three was
too few to see the spread. Before 1739, on other code, frame 535 also read 16.7 (7 times) and 13.9 (twice). The tally
over all 179 readings: 14.3 on frame 535 in 54, 13.9 on 603 in 42, 14.8 on 603 in 30, 14.5 on 603 in 19, 17.1 on 535 in 11,
13.9 on 538 in 8, 16.7 on 535 in 7, 15.2 on 538 in 3, 14.4 on 602 in 2, 13.9 on 535 in 2, 13.4 on 583 in 1.

Why the frame has two values goes to row 1304 (the unsteady carry hold), with the O42 study.

## What changes

- set down `share_worst`: 15.65, main's value before 1765 (allows 18.0), from 14.53. It raises a limit over the record
  that stood, so it was put to the user (question 2110, the other way being to keep 14.53 and mend frame 535 under row
  1304). The user, 2026-12-31T12:14:13Z: "Yes to A: put the two limits of 1780 back to their values before 1765." The
  question was asked when this stage also put to pour's over share back to 1.78. After the review that row stays at 1.77
  (every reading of the same code holds it, below): the user's yes allows 1.78 but does not ask for it.
- Nothing is set above its value before 1765, and no code changes.

## The other 23 rows

Each other row 1765 lowered was held against every kept reading of the same code: since 1739 landed (fae7b8c19, 11
readings), and for upright, pour and the whole play (all) only since 1759 landed (cc8d7c679, 3 readings), because those
figures carry 1759's slip. Every one holds every such reading (`tools/carry_record.py`'s own limits). The highest kept
readings, against the limits now:

- across: share 2.6 (2.84), jump share 4.0 (4.49).
- before another: worst 10.8 (11.13).
- set down: hole most 5 (8).
- to pour: over share 1.8 in every reading since Stage 1769 (2.27). Before 1769, on other code, it read 2.1 to 2.3.
- all: share 3.5 (3.77), worst 17.9 (20.64), O50 frames 1 (1), over share 7.6 (8.36), jump share 4.9 (5.44).
- upright: share 3.4 (3.77), worst 12.5 (14.38), jump share 4.5 (4.98), over share 1.9 (2.37), O50 frames 0.
- pour: share 4.6 (5.04), worst 13.8 (15.86), over share 13.0 (14.33), O50 frames 0.

Upright, pour and all rest on six readings in all: the three holds since 1759 and 1765's three. Their figures read close
together (1765's three: upright 3.43, 3.36, 3.37, pour 4.5, 4.51, 4.58), so no new reading was taken. If one breaks on
main, it gets the same treatment.

## Checks

- 1765's three readings hold the record (`carry_record.worse`). So does main's failed hold: 17.1 is within 15.65's limit
  of 18.0.
- `tools/carry_record.py --self-test` passes.
- No graphics-card reading was taken for this stage.
