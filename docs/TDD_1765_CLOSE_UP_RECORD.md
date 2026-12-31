# TDD 1765: the close-up carry record (poured's near marks)

Stage 1737 measured `data/plays/poured.json`'s close-up marks (tilt near, held near, upright near: the same bottle at
twice the scale) and printed them for its TDD, not recording them: eleven of their frames broke O50 on main, and none is
known wrong without the user's word (q1984 B). A look at them was owed by 2027-01-15. This stage records them, on 1739's
let-go with 1759's slip, so that nothing new slips into a close-up again.

## What changes

- `bench/carry/poured_near.json`: the close-up marks' record, a record of its own (poured's far marks keep
  `bench/carry/poured.json` and its "all" as they stand): every row as `tools/carry_record.py` holds any record's.
- ctest `carry_record_poured_near`: `chem_tool study carry --play data/plays/poured.json --marks 'tilt near,held near,upright
  near' --step 6`, checked against it. O50 (at most 20 % of a frame's changed pixels torn) holds in every close-up frame
  but the known ones: 734 (15.97 %) and 855 (19.78 %) included.
- `make carry-check` / `carry-record`: `MARKS=` the marks measured, `RECORD=` the record they are held to.
- `KNOWN_WRONG`: `tilt_near_732` (22.22 %) and `tilt_near_733` (21.43 %), the user's 22:49:37Z word (below); `upright_near_854` (`carry_upright_near_854_o50`), the share clause alone, at most 47.37 %: the user's
  2026-12-30 21:24:40Z "the close-up frame 854 as they are" (its cause: `docs/TDD_1759_SLIPPED.md`, "Frame 854").

## The close-up frames over 15 % (the merge, CPU, step 6)

| frame | changed | torn | share | main |
|---|---|---|---|---|
| tilt near 732 | 54 | 12 | 22.22 % | 20.41 % |
| tilt near 733 | 98 | 21 | 21.43 % | 20.95 % |
| tilt near 734 | 144 | 23 | 15.97 % | |
| upright near 854 | 57 | 27 | 47.37 % (known) | |
| upright near 855 | 91 | 18 | 19.78 % | |

Main's nine upright near frames over O50 (866 to 877, up to 25.77 %) are gone with the let-go and the slip.

## 732 and 733 known

Tilt near 732 and 733 break O50 by a little more than on main (22.22 against 20.41, 21.43 against 20.95). The Judge put
them before the user; the user's word, 2026-12-30 22:49:37Z: "Yes to A: the close-up frames 732 at 22.2 % and 733 at
21.4 % as they are". So the close-up record has three known rows, each at its own share and no more (`tilt_near_732`,
`tilt_near_733`, `upright_near_854`), and every other close-up frame is held to 20 %.

## The record (a runner, 2026-12-30, run 52854737102; CPU, step 6)

| mark | judged | share | worst | ghost most | hole most | over share | O50 frames |
|---|---|---|---|---|---|---|---|
| tilt near | 40 | 7.36 | 22.22 | 0 | 7 | 2.57 | 732 (22.22), 733 (21.43) |
| held near | 79 | 6.72 | 13.11 | 6 | 11 | 19.09 | none |
| upright near | 60 | 6.31 | 47.37 | 12 | 20 | 16.14 | 854 (47.37) |
| all | 179 | 6.73 | 47.37 | 12 | 20 | 13.54 | the three |

The three known frames are at exactly the shares the user took, and no other close-up frame breaks O50. Shown failing
first: the same run checked with no record ("no record"), and with main's `KNOWN_WRONG` (tilt near: O50 does not hold in
2 frames; upright near: in 1).

## After 1759's train (2026-12-31)

1759's train failed on tear.9 once 1739's let-go made its four-times starts tear 0 frames both ways; the Judge set it to
hold the slip's own promise instead. So the slip's visible gain, fewer torn frames, is held nowhere on the CPU at those
starts, and this record holds it: the Judge told the user it would (frames over 20 % no more than the 3 read with the
slip, where main broke more before the fix).

- `tools/carry_record.py`: a record that names its O50 frames (`o50_frames`) holds their count, known ones counted: a
  known row lets its frames be, but no more of them. The close-up record names 3 (`all`: 732, 733, 854; tilt near 2,
  upright near 1), so a fourth frame over 20 % fails even where a known row's frames would let it be. Poured's far record
  names its own (3) and is held the same. Its self-test: a third tilt near frame let be by `tilt_near_732` fails; fewer
  passes. Records that name none are held by O50 alone, as before.
- `tear: a carried pixel is marked slipped from a quarter pixel behind ... (Stage 1765)` (test_tear.cpp): the slip's rule
  by the pass's own source (`lab::optics_carry_slipped`, the shader's `carry_slipped`), each figure worked by hand just
  under and just past the quarter: a slip of 0.24 in its first frame is not marked, 0.26 is; 0.13 waited one frame is
  (0.26), not waited is not; its body turned once, what it waited before counts nothing (0.13), twice 0.18, three times
  0.27; a neighbour's state (slip 0) never. 1759's final review asked for it (tear.9 reads `CARRY_SLIP_MOST`'s text,
  which holds the number, not the rule).
- 1759's reviews' words mended here (left to this stage by the Judge's word): tear.9's comment says the close righting
  is also left out for O42 (a pixel waits 18 frames at four times the frame, 9 at the play's pace, as many with the slip
  as without: main's, to be studied by 2027-01-05), limits "no righting tears" to the four-times start and names frame
  854; tear.10's name, `optics_scene.hpp`'s `slipped_a_frame` and TDD_1759 say the far righting does not reach 4096 and
  the close-up does (8,630 slipped in a frame; 14,864 marked at frame 854). No known_wrongs row for the O42 wait: a row
  is the user's word on a test's limit, and the close righting runs in no test.

passes on base: tear: past their bound a frame, the slipped pixels wait their turns by a count of their own, none in the urgent ones', and O42 holds the frame to the bound: the far righting at four times the frame does not reach 4096 (the close-up does), so the bound is set lower for the case (Stage 1759): Stage 1759's own case, on main since its land; this stage only rewords its name (the far righting does not reach 4096, the close-up does), as 1759's final review asked. It judges nothing new.

## The slip's gain held on the graphics card (the Judge, 2026-12-31)

`bench/carry/carried_gpu.json` (the carried play on the Mac's graphics card, `make carry-gpu`) was recorded at Stage 1737
(12-29), before 1739's let-go ease and 1759's slip; its upright mark held the jump share to 7.0 where main read 4.5 (Watch,
c68a1c4be), so a rise back would have passed. Read three times on this tree (1759 in; no game open, `tools/slots.py free`
asked before each), each reading holding the record as it stood. Each figure is recorded at the worst of the three, and only
downward: upright's mean, worst, frames O50 breaks in and jump share, and pour's mean, worst and O50 frames, as the Judge
asked; any other figure only where all three readings are under the record. No figure's three readings differ by more than
the record's own tolerance, so none is left out for that.

| figure | main before 1759 (Stage 1769's tip, 01:33) | recorded (Stage 1737) | three readings | recorded now |
|---|---|---|---|---|
| upright, torn in the mean | 7.1 % | 14.85 % | 3.43, 3.36, 3.37 | 3.43 % |
| upright, the worst frame | 23.61 % | 50.0 % | 12.5, 12.5, 12.5 | 12.5 % |
| upright, frames O50 breaks in | 4 | 24 | 0, 0, 0 | 0 |
| upright, jump share | 6.92 % | 7.0 % | 4.48, 4.45, 4.48 | 4.48 % |
| pour, torn in the mean | 6.31 % | 8.62 % | 4.5, 4.51, 4.58 | 4.58 % |
| pour, the worst frame | 33.33 % | 31.25 % | 12.07, 13.79, 12.74 | 13.79 % |
| pour, frames O50 breaks in | 0 | 13 | 0, 0, 0 | 0 |
| all, torn in the mean | 4.2 % | 5.4 % | 3.41, 3.43, 3.43 | 3.43 % |

Lower in all three, and so recorded at their worst: upright over another body 1.87 % (12.5), its worst 8.11 (43.48), the
most ghosts 1 (2); pour over another body 13.03 (14.51), its worst 43.75 (50.0), the most holes 3 (8); across 2.54 (2.56) and
its jump share 3.99 (4.01); before another's worst 9.63 (10.45); set down's worst 14.53 (15.65) and most holes 5 (6); to
pour over another body 1.77 (1.78); all: the worst frame 17.95 (50.0), O50's frames 1 (37: across's frame 308, known), its
jump share 4.94 (5.18), over another body 7.6 (10.39); two figures the tool reports but does not hold, before another's and
to pour's worst jump share, 19.32 and 13.1. Every other figure stays as recorded (a reading at or above it in one run or
more: before another's share over another body, for one, reads 4.9, 5.12 and 5.22 against 5.01, within its tolerance).

With none of their frames let be by a known row, any frame O50 breaks in, in the upright or the pour, fails the check
(`held`), and their rows now say 0. The record is the Mac's: no runner reads it (`make carry-gpu` on main, Watch's).
