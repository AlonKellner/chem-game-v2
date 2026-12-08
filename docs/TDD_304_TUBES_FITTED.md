# TDD 304: the stood tubes seen close, slower since Stage 290 — a closer view, not a slower pass

The roadmap's T-GPU-4. Findings only: no code changes; every digest, record, session and budget as it was. Stage 303
left it open (TDD 303 §5): on main the tubes play's close mark (`data/plays/tubes.json`) took 82 to 90 ms a frame
governed, every other frame 135 to 165 ms, where Stage 293's branch had measured 36 to 37.

All measured on the M3 Pro, the plays in a window through `tools/pass_times.py` (`LAB_PLAY_SERIES=1`), each tree's
own build: main before Stage 290 (102fcc65), at 290's merge (343ca339), at 270's (04efeb57), at 294's (9e24014a), and
main at 303 (the current tree).

## 1. Which merge

The tubes play governed (the frame a player has), each mark's mean frame (ms):

| Mark | before 290 | 290 | 270 | 294 |
|---|---|---|---|---|
| close | 74.4 | 93.7 | 90.5 | 87.0 |
| whole | 14.8 | 25.1 | 22.4 | 21.4 |
| carried | 14.2 | 21.7 | 22.1 | 21.8 |
| set down | 12.9 | 22.5 | 17.2 | 17.0 |

(Before 290 the governor is Stage 216's: Stage 293's took this close mark from 73 to 37.) Stage 290 is the step. With
each pass ended and waited for, the pixels the passes listed tell why: at 290 the "whole" mark lists 12,441 pixels
where it listed 4,330, "carried" 37,308 where 13,132, "set down" 10,117 where 2,639.

## 2. The play's views moved, not the pass's cost

Since Stage 290 every play opens fitted (`view_fit`: the placed items with a quarter's margin, at most 4x; TDD 290
§7 noted that every play's frames differ from its first mark). The tubes play zooms by 1.25 eight times from where
it opens: before 290, 1x to 6x; since, from Le Chatelier's fit to six times that. Its "whole" mark, after zooming back
by 0.8 eight times, is the fit again, not 1x.

The same play with the view's "whole" pressed first (a scratch copy: `{"to": "view:whole", "button": "click"}` after
the tutorial opens) plays the views it played before Stage 290. On the current tree:

| Mark | before 290 (its play) | the current tree, "whole" pressed first |
|---|---|---|
| pixels listed: whole, carried, set down | 4,330, 13,132, 2,639 | 4,347, 13,134, 2,636 |
| governor off, unwaited: whole, carried, set down (ms) | 14.7, 14.3, 12.8 | 15.1, 14.8, 13.1 |
| governed: close (ms) | 74.4 (Stage 216's governor); 36 to 37 at Stage 293 | 27.7 |
| the CPU's pass, single precision (`chem_tool study pass`): work at whole, carried, set down (instructions) | 1.45, 2.29, 7.00 billion | 1.19, 2.29, 7.10 billion |

At the views it played before, every mark's frame is as it was, and the close-up is faster (Stage 290 clips the
bench's bodies at the view: 16,224 pixels listed against 17,543).

**What a player has now:** Le Chatelier's bench opens at its fit, where its frames are 21 to 25 ms a frame governed,
against 14 at 1x: the tubes fill more of the screen, three times the pixels to trace. That is Stage 290's design (the
user's), and Stage 311's census counts what the fitted views cost across every experiment.

## 3. Ruled out

- **Stage 294's screen wall:** at 294's merge as at 290's (§1), and the whole-pressed play the same at both (waited:
  whole 38.5 against 38.6 ms).
- **Stage 290's per-pixel source** (`beyond_view`, `depths_at`, `of_view` in `ray_met`'s loops): the current source
  with `beyond_view` returning at once (`make pass-times STUB=beyond_view`, two turns each, the play unzoomed, where it
  is false at every pixel) times the same at every mark (restart 93.4 against 93.3 ms, all "overlap").
- **A view not quite whole after zooming in and out:** 1.25 eight times then 0.8 eight times comes to 1.0 exactly in
  single precision, and `view_within` puts the view at the room's corner.

## 4. Open: the waited mode reads high after heavy frames

With each pass ended and waited for (`make pass-times`'s default), the current tree's passes take up to three times
their unwaited share after the close mark's 360 heavy frames, at the same pixels and jobs, the trivial passes too (the
meter 0.43 → 0.81 ms): whole 38.9 against 11.7, carried 52.3 against 14.5, set down 31.7 against 10.1. With the close-up
held 10 frames, they are as before (whole 10.7, carried 14.8). The host's restart (`tools/play.gd`'s, every pixel's
history starting again) reads 108 ms waited against 36 before Stage 290 in every run, zoomed or not; unwaited it is
38 against 34. The frames a player has (unwaited, governed) are as they were, so this is the instrument's: on the
newer trees a wait after heavy work costs more. Not explained (the device's clocks under a long heavy load are the
likeliest; a Metal System Trace would tell). Until then a waited comparison is made turn about on one play's history,
as Stage 272 asked, and a frame by the unwaited modes (`PLAIN=1`, `GOVERNED=1`).

## 5. Phases

| Phase | What | State |
|---|---|---|
| 304.1 | The tubes play governed and unwaited at four merges: Stage 290 the step | measured (§1) |
| 304.2 | The same views at the current tree ("whole" pressed first), the CPU's work, the per-pixel source stubbed | measured (§2, §3): no regression at the same views |
| 304.3 | The user's sign-off | signed off by the user (2026-12-08, "Sign off and land 304") |

## 6. Tests

None added: no code changed. The plays as they are measure what a player opens (fitted); `data/plays/tubes.json` is
left as it is, and its marks after Stage 290 are not compared with those before it.
