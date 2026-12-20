# Stage 634: the freezing mixture seen close, measured two ways (T-REN-ZOOM-20)

Since Stage 586 the freezing mixture's close view had been read at 22 to 24 ms a frame held at 6x, where Stage 573 had
15.0: 7 to 9 ms seemingly added since. Findings first (the Inbox, on the user's behalf, 2026-12-20, question 54): pin it to
the stage that added it, then mend it or give it to that stage's owner. Every time here is on the M3 Pro, governed
(`make pass-times ... GOVERNED=1`), a mark's mean over 96 frames (TDD 449).

| Phase | What | Status |
|---|---|---|
| 634.1 | Where 22 to 24 ms and 15.0 come from | Done (§1): two plays, not two builds |
| 634.2 | Both plays on main | Done (§2): 15.7 and 21.0, as before |
| 634.3 | Findings only | Signed off by the inbox, on the user's behalf (2026-12-20; inbox request 55) |

## 1. Two plays

Stage 625 (`docs/TDD_625_SOOT_FRAME_COST.md` §1) built Stage 568's tree whole and timed it by its own census: the freezing
mixture held at 6x 26.1 and 22.1 ms, the same as Stage 586's 22.2 to 24.0. So the code did not slow it. Stage 573's 15.0
(on Stage 568 too) was timed with `census_close_freezing_point_20s.json` (`pass_times.py --seconds 20`, as Stages 590
and 610 time theirs), where the census (`make census CLOSE=1`) plays `census_close.json` as it is. The two plays differ
in one number: the person plays 20 s before the close views, not 60 (`CLOSE_SECONDS`). The bath seen close is then a
different bath: 40 s further on.

## 2. Both on main

Stage 622 (698d484d5), one turn each, the census's play written by `census.play_of`:

| Mark | person 20 s (Stage 573's way) | person 60 s (the census's) | Stage 573, 20 s, on 568 |
|---|---|---|---|
| held 2.4x | 5.09 | 8.20 | 6.31 |
| arrive 6x | 15.02 | 20.41 | 14.76 |
| settle 6x | 15.48 | 22.97 | |
| held 6x | 15.74 | 20.97 | 14.96 |

The 20 s play gives today what it gave Stage 573 (0.8 ms more held at 6x, under the significance rule's 1 ms for one turn
each). Nothing to bisect.

## 3. Open

The freezing mixture a minute in is 5 to 7 ms slower seen close than at 20 s, and over 8.33 ms either way. Why the later
bath costs more (its ice, its vortex, the clock it is waited on at) is not measured here. A record of the bodies a beam
met (TDD 573 §3) would spare 15 to 25 % of what its rays retrace; the Inbox holds it until the numbers above are seen
(question 54). The slurry that would slow the vortex stays out (the user, 2026-12-18, TDD 573 §6).

Every close view timed from here should name its play's seconds: a census's 60 s and a study's 20 s are not one view.
