# Stage 1751: a flame leaves no ghost when the view is zoomed (GAME_SPEC §12.3 "The eye's glare")

**The finding (the user, 2026-12-29T18:36:05Z):** "zooming in and out when a flame is on makes it glitch and leave copies
and ghost images of itself". The user's save: puzzle one_burner ("17. One burner, a little water"), the view at 2.8 times,
the burner low (gas 2 %, air 2 %), its yellow flame under a beaker on a tripod.

## Reproduced
`data/plays/flame_zoom.json` (the bench as in the save, built by the play's own commands): a beaker of water heated by a
burner lit low, the view zoomed in at the burner by the wheel's notches at a person's pace, and out again, then at rest.
On main, at rest after the zoom out, a large orange copy of the flame stands above the real one, at the zoomed-in view's
scale, blurred (`build/flame/ghost-0-out-rest.png` of the first runs; the pictures in the ask). The tear's measure reads 0 %
there: the pixels the passes show are right, so O50 cannot see it.

## The cause
- With the eye's glare off (`LAB_GLARE=0`) the copy is gone, so it is the glare's light, not the picture.
- The glare's light past the display's white is written by the meter's pass and the glare's own step 0 from each pixel's
  state. At rest: the wall's own light where its key is the wall's (`wall_key()`), otherwise its history plus its
  proximate light (`hist + prox`). While the view moves (step 0's `params.listed`): the anchor's `hist + prox` where the
  view carries the pixel from, with no key read at all; the anchor is the last resting frame's state, copied whole.
- A pixel past a flame's shimmer (Stage 319) shows the wall again every frame under its own key: the wall's with w = -3
  ("keyed apart from the wall's own"). Neither reader knew it, so both read its state: what it last held as a body's pixel.
- Zoomed in, the flame covers many pixels; zoomed out, many of those pixels are the wall above the flame, inside its hot
  plume's shimmer. Their states still held the near flame's light, past the white: the glare drew it, the size of the
  flame seen nearer, above the burner.
- Where the wall is written (its own key, or the shimmer's) the screen pass cleared the pixel's `aux` but not its `hist` or
  `prox`: the light it last held as a body's pixel stayed, and the anchor took it along.

## The mend (at the cause, general)
- Where the screen pass writes the wall (its own key, or the shimmer's), it clears the pixel's `hist` and `prox` with its
  `aux`: no light of a body is left in a pixel that shows the wall, so nothing that reads the state, at rest or from the
  anchor while the view moves, finds it. No case for a flame: any pixel the wall is drawn at.
- `shows_wall(k)` (the meter and glare passes): a pixel shows the wall from its table when its key is the wall's own or
  the shimmer's (w = -3). The meter takes the wall's light there, as for the wall's own key (a cleared state would read
  dark and pull the exposure); the glare's step 0 at rest none of its state.
- The first mend was `shows_wall` alone (the review of f967ace0f found the moving view still read the anchor's stale
  light: a pan after the zoom drew the copy again, 16 008 pixels past the white in the play below).

Tried first and dropped: clearing the bubbles' and flame's colours (`anim`, `tap`) where the wall is written (the copy
stayed).

## Held
`make glare-zoom` (folded into `make glare-check`; `tools/glare_check.py --zoom`): the play under `LAB_GLARE_PROBE=20`, the
view zoomed in by 7 notches (2.8 times, the save's) and by 14 (8 times), and out, then panned left and back (the view
moving: the anchor's branch) and at rest. The low flame's core is past the white
itself (every probe finds light past it, before any zoom too), so the probe now prints how many pixels are past the white,
their light summed and the view's scale (`glare held ...; past white N px, light S; the scale V`). Back at the scale before
the zoom, after the view went in, neither count passes twice the most under `before`: the limit written before main's
numbers were read. A probe is judged by its own scale, not by the play's mark: `chem_lab.cpp` sets the mark only on frames
at rest, so a moving view's probes carry the last resting mark (a probe under `zoomed` was still zooming in at 8 times,
17 573 pixels past the white, on main and here alike). The check fails too if the view never went in past 6 times, if no
probe came back to the first scale after the nearest view, if no probe was taken while the view panned (between the shots
`ghost-nearer-out` and `ghost-panned`), or if the GPU's play did not finish (`play.gd: done` after its first probe: the
headless run before it prints the line to the same log). Each held on logs cut short (the pan's shot taken out, the log cut
before the pan): each fails.

| at the scale before the zoom (2) | main | 1751 |
|---|---|---|
| before the zoom, the most (3 probes) | 263 px, light 711 | 263 px, light 711 |
| after 7 notches in and out (9 probes) | 264 px, light 710 | 264 px, light 710 |
| after 14 notches in and out (8 probes) | **9 914 px, light 34 310** | 265 px, light 711 |
| `glare_check.py --zoom` | FAILED | passes |

With the pan after the 14-notch round (25 probes back at the scale 2 after the zoom):

| | `shows_wall` alone (the first mend) | `shows_wall` and the clear |
|---|---|---|
| back at the scale, the most | **16 008 px, light 45 983** (the pan) | 265 px, light 711 |
| `glare_check.py --zoom` | FAILED | passes |

`inbox/pictures/stage1751_panned_first_mend_vs_now.png`: the frame after the pan, the copy over the burner with the first
mend, none with the clear.

After 7 notches (the save's 2.8 times) main left no copy in this play; after 14 it left one, the near flame's light at
37 times the pixels. The pictures (`build/gz_base`, `build/glare`, the ask's
`inbox/pictures/stage1751_ghost_before_main_mend.png`): before the zoom; main after it, the copy standing over the burner;
this stage after it, none.

## Left out
- The O-catalogue has no row for it: the fault is in the host's passes (the GPU's per-pixel state and its shimmer key), which
  no engine-free check reaches. The GPU check above holds it.
- Main's 7-notch zoom left no copy here, while the user saw one at 2.8 times: the copy needs the near flame's pixels to be
  left as the wall's shimmer, which depends on how far the plume reaches at the moment of the zoom. The 14-notch zoom
  showed it on main (9 914 px; the first runs, a shorter play at 8 times, as well).
- `glare-check` is a Mac run (the GPU), not on CI, as since Stage 1332.
- The passes' budget (`tools/pass_budget.json`) rises by `shows_wall`: the glare's pass 59 to 60 functions, 3 864 to 3 881
  instructions; the meter's 22 to 23, 1 353 to 1 370; and by the clear, the screen pass 71 190 to 71 202 instructions.
- The pan's probes are held to the same limit as the resting ones (twice the most before the zoom), not to what the flame
  gives at a moving view's own scale: the pan keeps the scale before the zoom, so the two are the same.
