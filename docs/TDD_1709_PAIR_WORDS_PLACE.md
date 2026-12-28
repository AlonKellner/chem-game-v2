# Stage 1709: the target's words read in the unit of the place they stand in

GAME_SPEC §13.26 (the stacked bars). Judge's sign-off words on Stage 1685 (picture 5): with the pointer on the layers' side but beyond the
pair's height, the pair's words stood beside the layers' column yet read in mL ("0 mL left").

## After

- `paint_bar`: the words are a share ("N% of the layer / the bed / the air") once they have eased to the layers' column's side (half way),
  mL before it, for a driven bar; the unit follows the place, in a crossing too (the text changes as the words pass half way). It no longer
  follows the pointer's height alone (`right`), which a pour's pair does not use to place its words.
- `veil_goal`'s comment moved off `bars_easing`'s, which it had displaced.

| Phase | What | Test (`test_bar_boundaries.cpp`, at a person's pace) |
|---|---|---|
| 1 | words right of the layers' column are never mL, words left of it never a share, the pointer over the pair's top, in it, under its foot | "the target's words stand where their unit says, on the layers' side beyond the pair's height too" (fails before the mend: 9 mL words right of the column) |

passes on base: no, it fails there.

Stage 1678's "the words are mL when the pointer is on the layers' column's x but off the bar's height" is changed to state the share there (its mL words stood beside the layers' column): passes on base: no (its expectation moved).

## The pour bars' line is monotone (the user, 2026-12-28: "full monotonicity guaranteed")

On main the target line turned back as the cursor went one way (60 to 127 turns per sweep). Now one function, `Ui::Impl::bar_target`, gives the
line for a pour's two pairs (a tap's fill and a standing vessel's go through `tap_bar_target` and `bar_line`, still on the old third-of-the-way rule: left to
the range stage, which moves every bar onto one function, and said so here, not claimed):

- `h` is the cursor's height within the bar's limits; the stops are the column's marks, bar ends and layers' boundaries in one sorted list
  (a mark within 6 px of a boundary dropped once, one within a pixel of another stop one with it).
- Each stop has one window: 6 px for a mark, **15 px** for a boundary (the user: 14; Stage 1232's aim 14 px off the line failed at 14 by the
  float's rounding, so the least whole number with a pixel to spare). Outside every window the line is at `h` and the volume follows from the
  height. The press's gap between the pairs is no longer a place of its own: it answers "all", as the foot does.
- The law (Judge's, 2026-12-28): the pointer's height is first held to the bar's ends, then the stops are read. Each stop's window is
  `min(its own, gap × own / (own + the neighbour's own))`, own = 15 px for a boundary, 6 px for a mark or an end; but a mark against a mark (or an
  end) a third of the way, as on main. No stop keeps a window whole against another. 1232's boundary then has 14.28 px against marks 20 px away and
  15 px against an end 27 px away, so the oil case's 14 px aim holds (it passes unchanged). The foot always reads "all", a thin bottom layer or not.
- **A thin layer** (a slot under 45 px): its boundaries' windows are what the gaps leave; the line still lands on the boundary when the cursor is
  within the window it has. The loss of room between close marks is said in GAME_SPEC §13 (two marks under 18 px apart leave a third of the gap each).
- A side crossing's ease runs in the height of the column the pointer is on, toward the pointer and never past it or away; the line behind the
  pointer closes its gap over time from the moment the hold ends (a third of the gap per `CROSS_EASE_S/3`), never the whole rest in one frame (a case moves
  for more than 0.25 s and stops: the biggest frame's move of the active line 7.5 px and 15 px, under 30).

Invariant **BM1** (GAME_SPEC §18, `lab/bar_monotone.hpp`) with its self-test.

| Phase | What | Test | passes on base |
|---|---|---|---|
| 2 | no line of the pair turns back at 1, 0.5 and 0.25 px a frame, both sides | "bar target monotone: ... never turns a line of either pair back ..." | no |
| 3 | the same crossing sides every 40, 97, 150 frames | "... crossing the press's side every so often ..." | no |
| 4 | seeded hands, six legs each, steps of 0.25 to 2 px | "... seeded random hands ..." | no |
| 5 | BM1 fires on a turned line, a target line going up and a crossing's line 40 px from the pointer | "BM1 fires on ..." | no (BM1 is new) |
| 6 | a hand that crosses sides, keeps moving for more than the ease's length and stops: no frame closes the whole of the rest | "... keeps moving for more than the ease's length and then stops ..." | no |
| 7 | a full bottle over a 50 mL-class beaker, both bars swept down and up: monotone but for one leap where the pointer passes the target pair's top | "ui: the pour bar's target line never turns back ... overflows too (Stage 1709)" | no |
| 8 | a press held in the gap pours all after the bar's wait; the pouring pair's foot itself pours (main's check kept) | the Stage 1685 case, in place | no |

What a frame is judged by: a frame is not judged when the vessel's own `pours_ml_s`/`drips_ml_s`/`pours_solid_ml_s` read above 0 (and for three
frames after), or when the holding changed. A level the liquid itself drifts by (evaporation, a drip too small for a stream) moves a held line by
up to 0.14 px a frame without the pointer: BM1's step in these sweeps is `kLevelDrift` = 0.2 px, measured (0.14 px the most), not a sign step.
Judged frames and turns (BM1 at `kLevelDrift`, the same reading on both trees; the run of `bar target monotone*`, 8 cases, 76 sweeps):
**this branch: 0 turns in every sweep**; **main** (origin/main's `ui_controls.cpp`, `ui_paint.cpp`, `ui_impl.hpp` put on this tree, the same tests): 0 to 60
turns a sweep (4 to 35 in most: 16 turns in each of the 704-frame sweeps, 60 in the worst, 0 in 7 of 76), 7 of 8 cases failing. Judged frames: sweeps
above the press's centre 704 of 704, 1408 of 1408 and 2816 of 2816 on both trees, and 2597 to 2804 of 2816 (92 to 99 %) where a pour runs for a few frames;
sweeps into the target pair 81 to 314 of 236 to 472 (34 % to 67 %). **Judge's 90 % does not hold there** (said to him with these counts): a press
whose aim is "all" (the foot, the gap, the pair's top) dwells and pours in the fixture, and a pause leaves a planned pour's `pours_ml_s` as read, so
only a third to two thirds of those frames are ones the liquid is still. The share required there is 10 % (and 2 % for a seeded hand's leg, which
spends its time in the pair); above the centre 90 %. Frames that pour are judged by nothing else: a turn of a line at a frame with a pour is not read.

Narrowest windows over `bar target*` (px): boundary 15 against 1232's 14.28 at the narrowest in the bench's vessels; marks and ends 6 down to
1.5 where two close marks share a third; main's third rule: 0.34. A stop with none: a bar end within 6 px of a boundary (the boundary keeps the
gap).

`tools/pass_budget.json`: main's is put back; the gate decides whether it holds (see the gate's line below).

Left over from the review (ffc04516a), said not hidden:
- The gap answers "all" (0 left); the target pair's top, with a pour that would overflow the target, reads what is left over its brim, so the line
  leaps by that amount where the gap meets the top, the pointer's own way (a leap, not a turn). The range stage (the user, 2026-12-28 18:24Z) bounds
  the pouring pair's own foot by the room, ends the leap and paints it red.
- The tap's fill and a standing vessel's bar are not through `bar_target`: left for the range stage.
