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
- Each stop has one window: 6 px for a mark, **15 px** for a boundary (Judge's 15 for the user's 14: Stage 1232's aim 14 px off the line failed at 14 by the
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

What a frame is judged by: every sweep and every hand's leg runs with the lab's clock held (`Pouring p(true, true)`, asserted paused): nothing
pours, nothing evaporates, no frame is skipped, and each run must judge at least 90 % of its frames (it judges all). BM1's step is 1e-4 px, strict.
One sweep up and one down above the press's centre run with the clock running (`kLevelDrift` = 0.2 px, set after the numbers: evaporation moves a
held line by 0.14 px a frame the most; a frame is not judged while the vessel's own `pours_ml_s`/`drips_ml_s`/`pours_solid_ml_s` read above 0, or
holds changed); it judges 704 of 704 with 0 turns at 0.2 px and at 1e-4.

Judged frames and turns, same nine cases, same reading (held clock, 1e-4): **this branch 0 turns**; **main** (origin/main's `ui_controls.cpp`,
`ui_paint.cpp`, `ui_impl.hpp` on this tree): 54 sweeps and legs judged, all frames judged, 1161 turns, 4 to 60 a sweep, 8 of 9 cases failing.

What turned under the strict reading, mended in the code (paint_bar): a pour's pair read its side by the pointer's height as well as its x, so a
pointer entering or leaving the pair's height began an ease with no crossing (now the x alone, as the words and `bar_target`); the ease's hold
looked at the target's motion, not the pointer's (now: it closes while the pointer stands still or goes the way the target lies, and a pour's pair
only goes up as the pointer goes away from the press's centre, the target pair's down); its tail was a fifth of the gap for ever (now the larger of
a fifth and 0.5 px a 1/60 s frame, never past the target, then it ends). BM1's one allowance: a crossing's line that goes toward the pointer by no
more than a window + 1 px + a step and ends no farther from it is the user's own rounding (the target snapping onto a boundary as the pointer
enters its 15 px window), not a fault; the self-test still fires on a line that goes away.

Main's test lines changed: the Stage 1685 gap case (replaced in place: the gap pours all after the wait); Stage 1678's off-bar-height case (states
the share); Stage 345's line case (looks after 60 frames, not 20: the ease closes over time); test_ui's `bar_lock` oracle is main's. Stage 1232's stay.

Narrowest windows over `bar target*` (px): boundary 15 against 1232's 14.28 at the narrowest in the bench's vessels; marks and ends 6 down to
1.5 where two close marks share a third; main's third rule: 0.34. No stop has none: a bar end within 6 px of a boundary shares the gap in proportion (the end's window is the part its own 6 px leave).

`tools/pass_budget.json`: main's is put back; the gate decides whether it holds (see the gate's line below).

Left over from the review (ffc04516a), said not hidden:
- The gap answers "all" (0 left); the target pair's top, with a pour that would overflow the target, reads what is left over its brim, so the line
  leaps by that amount where the gap meets the top, the pointer's own way (a leap, not a turn). The range stage (the user, 2026-12-28 18:24Z) bounds
  the pouring pair's own foot by the room, ends the leap and paints it red.
- The tap's fill and a standing vessel's bar are not through `bar_target`: left for the range stage.
