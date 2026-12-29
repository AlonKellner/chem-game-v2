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
  pointer closes its gap in main's time: from the frame it may begin to close it notes the gap in px (g0) and each frame closes g0 x dt / 0.25 s plus what the target
  itself moved that frame (no more than the pointer's step), never past the target; a hold clears the count, and after a hold the gap it then has is the new g0
  (0.25 s: 20 px a frame at most on a 300 px bar at 60 frames a second); a hold clears the count, an ease's end and each crossing too.
  The ease is now one pure function, `lab::ease_bar` (`lab/bar_ease.hpp`; `paint_bar` only calls it), and the stops one, `lab::read_bar_stops`
  (`lab/bar_stops.hpp`: the two ends are pushed first and never dropped, whatever the vessel holds), each under a seeded property (3000 runs).

Invariant **BM1** (GAME_SPEC §18, `lab/bar_monotone.hpp`) with its self-test.

| Phase | What | Test | passes on base |
|---|---|---|---|
| 2 | no line of the pair turns back at 1, 0.5 and 0.25 px a frame, both sides | "bar target monotone: ... never turns a line of either pair back ..." | no |
| 3 | the same crossing sides every 40, 97, 150 frames | "... crossing the press's side every so often ..." | no |
| 4 | seeded hands, six legs each, steps of 0.25 to 2 px | "... seeded random hands ..." | no |
| 5 | BM1 fires on a turned line, a target line going up and a crossing's line 40 px from the pointer | "BM1 fires on ..." | no (BM1 is new) |
| 6 | a hand that crosses sides, keeps moving for more than the ease's length and stops: no frame closes the whole of the rest | "... keeps moving for more than the ease's length and then stops ..." | no |
| 7 | (sweeps begin after the hand has taken its aim, a move of more than a shake from where it pressed: the first aim from the press's "all" is Stage 381's, not a turn) a full bottle over the 50 mL beaker (it overflows, required), both bars swept down and up, no leap allowed: BM1 holds | "ui: the pour bar's target line never turns back ... overflows too (Stage 1709)" | no |
| 9 | a 1 mL film on top of the 250 mL beaker, the pointer above the liquid on either side: nothing pours, the end is not dropped | "... a film of 1 mL on top ..." | no |
| 10 | a hand crosses sides and keeps moving: the passive pair's line reaches its target | "... passive pair's line reach its target ..." | no |
| 11 | the ease, 3000 seeded runs (targets moving either way, holds, crossings in a row and in mid-ease, dt 1/144 to 0.1 s, gaps 0.5 to 300 px): never past the target, never away on its own, no faster than g0 x dt / 0.25 s plus the target's move, no g0 from an earlier crossing | "bar ease: a few thousand seeded runs ..." | no (new) |
| 12 | a still target the pointer goes toward: arrived within 0.25 s of closing, from every gap and frame time | "bar ease: a still target ..." | no (new) |
| 13 | the self-check: the crossing's state kept (round 1's fault) or the step let pass the target (round 3's) fails the property | "bar ease: the self-check ..." | no (new) |
| 14 | the stops over random holdings (empty to full, films from 0.01 mL, bars under a pixel tall): both ends and the top of what is held reachable, the line monotone over the bar and 28 px beyond each end | "bar stops: over random holdings ..." | no (new) |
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
g0 x dt / 0.25 s, never past the target, then it ends); the passive pair of a pour closes on the pointer's going away from the centre alone, as the active. BM1's
active clause: no more than a fifteenth of the ease's greatest gap plus the pointer's step a frame; one allowance: a snap of no more than a window + 1 px + a step
in the pointer's own way (the target taking a boundary as the pointer enters its 15 px window), not a fault; the self-test still fires on a line that goes away.
A bar's end is never dropped for a boundary within a pixel of it (a thin top layer's): within a pixel of an end the boundary goes.

Main's test lines changed: the Stage 1685 gap case (replaced in place: the gap pours all after the wait); Stage 1678's off-bar-height case (states
the share); Stage 345's line case keeps main's 20 frames; test_ui's `bar_lock` oracle is main's. Stage 1232's stay.

Narrowest windows over `bar target*` (px): boundary 15 against 1232's 14.28 at the narrowest in the bench's vessels; marks and ends 6 down to
1.5 where two close marks share a third; main's third rule: 0.34. No stop has none: a bar end within 6 px of a boundary shares the gap in proportion (the end's window is the part its own 6 px leave).

`tools/pass_budget.json`: main's is put back; the gate decides whether it holds (see the gate's line below).

Left over from the review (ffc04516a), said not hidden:
- The gap answers "all" (0 left); the target pair's top, with a pour that would overflow the target, reads what is left over its brim; the law
  allows that leap by itself (BM1 has no allowance for it; tap's fill and a standing vessel's bar read the same 15 px window). The range stage (the user, 2026-12-28 18:24Z) bounds
  the pouring pair's own foot by the room, ends the leap and paints it red.
- The tap's fill and a standing vessel's bar are not through `bar_target`: left for the range stage; they read the layers' lock's 15 px (it was 24)
  through `layers_ml_at`, the one function, which this stage narrows (said, not hidden).

**Each mend of review rounds 1 to 3, taken out and its test seen to fail**: (3d, an end dropped by the other end) with the exemption taken out of
`lab/bar_stops.hpp` "bar stops" fails ("the top is not reachable", seed 3), with it passes; (3a, g0 kept across crossings; 3c, the step let pass the target)
"bar ease: the self-check" runs the property on the ease with each fault put back and it fires ("closes a gap it never had", "passed its target"): the
property is on the function as a model of the fault, the real function passes it; (3b, the passive pair) the drawn case REQUIRE-s that the into_*
lines move from where the crossing found them and settle. (3b, run on the runners, run 52437300016) with the ease never allowed to close (`may_close` false) the passive-pair case fails, with the code as it is it passes. Rounds 1 and 2 (the thin top layer's end; the overflow case's target) were taken out in the
round they were mended (the film case and the overflow case's REQUIRE fail without them); **not re-run in this round**.
Not taken out: the overflow case's target (its own REQUIRE that the pour overflows is the check, and stays), the words' place and unit (no mend of these rounds touches them).
The overflow sweep runs from 28 px over the pouring pair's top to 28 px under the target pair's foot (the inbox's ruling); its run-in and 40 frames at rest begin outside that range and are not judged.
Merged with Stage 1724 (the bed's drop on the pour's line): its case passes. On the layers' column the bed's drop alone was a step above the line only where the pointer lay exactly on the bed's top; a film of 0.01 to 0.15 mL over the bed let the line turn back just above it. Now `lab::bed_top_target` (`lab/bar_stops.hpp`): at or above the bed's top the line is no less than the bed plus the drop, above that the pointer's own; "bar stops: a pour's line over a bed ..." (3000 runs) holds it. The old rule (the drop only on the exact edge) was not put back to see it fail: **not run**.
