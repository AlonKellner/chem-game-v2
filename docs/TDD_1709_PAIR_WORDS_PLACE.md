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
- **What is claimed** (Judge's order, 2026-12-29): the *target* (`bar_target`) is monotone everywhere. The *drawn* line is monotone everywhere except
  the 0.25 s after the pointer crosses from one column to the other, counted from the crossing frame, when it glides to the pointer's (main's ease,
  `CROSS_EASE_S`, unchanged: `c.shown = from + (target - from) * u`). BM1 does not judge those frames. A new ease tried in rounds 1 to 4 was cut: no new mechanism.
  What stays of `paint_bar`: a pour's pair reads its side by the pointer's x alone, and the words' unit changes half way across. The stops are one
  pure function, `lab::read_bar_stops` (`lab/bar_stops.hpp`: the two ends are pushed first and never dropped), under a seeded property (3000 runs).

Invariant **BM1** (GAME_SPEC §18, `lab/bar_monotone.hpp`) with its self-test.

| Phase | What | Test | passes on base |
|---|---|---|---|
| 2 | no line of the pair turns back at 1, 0.5 and 0.25 px a frame, both sides | "bar target monotone: ... never turns a line of either pair back ..." | no |
| 3 | the same crossing sides every 40, 97, 150 frames | "... crossing the press's side every so often ..." | no |
| 4 | seeded hands, six legs each, steps of 0.25 to 2 px | "... seeded random hands ..." | no |
| 5 | BM1 fires on a turned line and a target line going up, does not judge the frames of a crossing's glide, and holds a steady trace | "BM1 fires on ..." | no (BM1 is new) |
| 7a | (sweeps begin after the hand has taken its aim, a move of more than a shake from where it pressed: the first aim from the press's "all" is Stage 381's, not a turn) a full bottle over the 50 mL beaker (it overflows, required), both bars swept down and up, no leap allowed: BM1 holds | "ui: the pour bar's target line never turns back ... overflows too (Stage 1709)" | no |
| 9 | a 1 mL film on top of the 250 mL beaker, the pointer above the liquid on either side: nothing pours, the end is not dropped | "... a film of 1 mL on top ..." | no |
| 6 | the review's case, by the painted lines, on the layered bench (two layers, at 8 heights): a hand crosses from the mL column to the layers' column and goes up 100 px at 2 px a frame; inside the 0.25 s the painted lines differ from a control hand's that stood on the layers' side by more than 2 px at some height (the glide is seen: 50 px at 600, 90 px at 900), and from 0.25 s on every painted line of both pairs equals the control's. Self-check: with the ease made 2 s long for the run, the case fires (93 px after the glide) | "bar target monotone: ... a hand that crosses sides and goes on up ..." in test_bar_boundaries.cpp | **fails on 981fa20a3** (a line 17.7 px from the control's after the glide, at 600 px; the limit is 0.05 px): the piled-up gap is real but smaller than the review's 70 px, which is not reproduced; passes on this tip; not run on main (the case is new, `make fail-first` lists it as not compiled there) The earlier case in test_ui.cpp (a 500 mL bottle over the flask) was blind (its columns read the same volume) and is dropped |
| 7 | the stops over random holdings (empty to full, films from 0.01 mL, bars under a pixel tall): both ends reachable (the foot reads 0, the bar's top reads its most; a check that the top of what is held is reachable could not fail within the widest window and was dropped), the line monotone over the bar and 28 px beyond each end | "bar stops: over random holdings ..." | no (new) |
| 8 | a press held in the gap pours all after the bar's wait; the pouring pair's foot itself pours (main's check kept) | the Stage 1685 case, in place | no |

What a frame is judged by: every sweep and every hand's leg runs with the lab's clock held (`Pouring p(true, true)`, asserted paused): nothing
pours, nothing evaporates, no frame is skipped, and each run without crossings must judge at least 90 % of its frames (it judges all); the runs that cross print the share they judge (the 0.25 s after each crossing are not). BM1's step is 1e-4 px, strict.
One sweep up and one down above the press's centre run with the clock running (`kLevelDrift` = 0.2 px, set after the numbers: evaporation moves a
held line by 0.14 px a frame the most; a frame is not judged while the vessel's own `pours_ml_s`/`drips_ml_s`/`pours_solid_ml_s` read above 0 or for 3 frames after); it prints the pairs it judged and the turns at 0.2 px and at 1e-4 (a pair is judged where any of the four lines is found on both frames: a pair that is not drawn has none).

Judged frames and turns: the cases print them (pairs of frames compared: not the liquid's own motion, not a crossing's glide, a line found); sweeps without crossings must judge 90 %, crossing runs a third, a leg under 30 frames none (random hands that cross: the share each leg judges is printed per leg). Counts of turns on main and on this tip are not stated here: they are the prints of the gate's run.

What turned under the strict reading, mended in the code (paint_bar): a pour's pair read its side by the pointer's height as well as its x, so a
pointer entering or leaving the pair's height began an ease with no crossing (now the x alone, as the words and `bar_target`). The ease itself is
main's, so a crossing's 0.25 s is not judged. A bar's end is never dropped for a boundary within a pixel of it (a thin top layer's): within a pixel of an end the boundary goes.

Main's test lines changed: the Stage 1685 gap case (replaced in place: the gap pours all after the wait); Stage 1678's off-bar-height case (states
the share); Stage 345's line case keeps main's 20 frames; test_ui's `bar_lock` oracle is main's. Stage 1232's stay.

Narrowest windows over `bar target*` (px): boundary 15 against 1232's 14.28 at the narrowest in the bench's vessels; marks and ends 6 down to
1.5 where two close marks share a third; main's third rule: 0.34. No stop has none: a bar end within 6 px of a boundary shares the gap in proportion (the end's window is the part its own 6 px leave).

`tools/pass_budget.json`: main's is put back; the gate decides whether it holds.

Left over from the review (ffc04516a), said not hidden:
- The gap answers "all" (0 left); the target pair's top, with a pour that would overflow the target, reads what is left over its brim; the law
  allows that leap by itself (BM1 has no allowance for it; tap's fill and a standing vessel's bar read the same 15 px window). The range stage (the user, 2026-12-28 18:24Z) bounds
  the pouring pair's own foot by the room, ends the leap and paints it red.
- The tap's fill and a standing vessel's bar are not through `bar_target`: left for the range stage; they read the layers' lock's 15 px (it was 24)
  through `layers_ml_at`, the one function, which this stage narrows (said, not hidden).

**Take-outs**: (3d, an end dropped by the other end) with the exemption taken out of `lab/bar_stops.hpp` "bar stops" fails ("the top is not reachable", seed 3), with it passes.
The ease's own take-outs of earlier rounds are moot (the ease is main's again). Rounds 1 and 2 (the thin top layer's end; the overflow case's target) were taken out in the
round they were mended; **not re-run in this round**. Not run: the words' place and unit take-out, the old bed rule's take-out. The passive pair's case of round 3 is dropped (main has none; the review found its expected height read off the drawn line).
The overflow sweep runs from 28 px over the pouring pair's top to 28 px under the target pair's foot (the inbox's ruling); its run-in and 40 frames at rest begin outside that range and are not judged.
Merged with Stage 1724 (the bed's drop on the pour's line): its case passes. On the layers' column the bed's drop alone was a step above the line only where the pointer lay exactly on the bed's top; a film of 0.01 to 0.15 mL over the bed let the line turn back just above it. Now `lab::bed_top_target` (`lab/bar_stops.hpp`): at or above the bed's top the line is no less than the bed plus the drop, above that the pointer's own; "bar stops: a pour's line over a bed ..." (3000 runs) holds it. The old rule (the drop only on the exact edge) was not put back to see it fail: **not run**.
