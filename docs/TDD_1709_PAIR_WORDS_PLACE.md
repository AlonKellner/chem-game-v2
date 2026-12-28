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
line for every pointer-driven bar:

- `h` is the cursor's height within the bar's limits; the stops are the column's marks, bar ends and layers' boundaries in one sorted list
  (a mark within 6 px of a boundary dropped once, one within a pixel of another stop one with it).
- Each stop has one window: 6 px for a mark, **15 px** for a boundary (the user: 14; Stage 1232's aim 14 px off the line failed at 14 by the
  float's rounding, so the least whole number with a pixel to spare). Outside every window the line is at `h` and the volume follows from the
  height. The press's gap between the pairs is no longer a place of its own: it answers "all", as the foot does.
- The windows never overlap. Judge's "a third of the way to a neighbour" gave 1232's boundary 13.4 px (the vessel's marks 20 px away, the bar's end
  27 px), so the share is by rank: a boundary keeps its window whole against a bar end, which yields; a mark and a boundary share their gap in
  the proportion of their own windows (so a mark 7 px from a boundary keeps 2 px); stops of one rank share in proportion. A bar end has a mark's 6 px window (not a boundary's 15: a target 11 px off the foot, Stage 475's, is a target), and a boundary within 6 px of it yields it whole; a bar end within a boundary's 15 px keeps only what the gap leaves, none when it is within 6 px (the one stop with none, named: such an end). No mark has none that survives the 6 px drop.
- **A thin layer** (a slot under 45 px): its boundaries' windows are what the gaps leave, as Judge asked; 1232's oil aim 14 px off the line holds
  because that bed is 20 px or more from the marks; in a thinner one the aim would be inside a shared window, and the line still lands on the boundary
  when the cursor is within the window it has.
- A side crossing's ease runs in the height of the column the pointer is on, toward the pointer and never past it or away (it held the line
  where it was ahead of the pointer; on main it ran in volume, and the two scales put the same volume at different heights, so the line jumped
  back across the crossing).

Invariant **BM1** (GAME_SPEC §18, `lab/bar_monotone.hpp`) with its self-test.

| Phase | What | Test | passes on base |
|---|---|---|---|
| 2 | no line of the pair turns back at 1, 0.5 and 0.25 px a frame, both sides, five runs | "bar target monotone: at a person's pace, a pointer sweeping ... never turns a line of either pair back" | no (60-127 turns) |
| 3 | the same crossing sides every 40, 97, 150 frames | "... crossing the press's side every so often ..." | no |
| 4 | twelve seeded hands, six legs each, steps of 0.25 to 2 px | "... seeded random hands ..." | no |
| 5 | BM1 fires on a turned line, a target line going up and a crossing's line 40 px from the pointer | "BM1 fires on ..." | no (BM1 is new) |
| 6 | a press held in the gap pours all after the bar's wait (replaces "nothing pours with the pointer in the gap", Stage 1685; the user, 2026-12-08 23:21Z) | the Stage 1685 case, in place | no |

The liquid's own motion (a frame where any vessel's holding changed, and three after) is told apart from the aim's, to 1e-10 of a holding; the
tolerance is 1e-4 px (a step's sign), none chosen after the numbers. Stage 1232's oil case, unchanged: passes on base: yes, and now.
Narrowest windows over `bar target*`: boundary 15 px; marks and ends shared as above (main's one-third rule: 0.34 px).
