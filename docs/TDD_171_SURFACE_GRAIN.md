# TDD 171: A liquid's surface row drawn to a grain (Stage 171)

GAME_SPEC §12.2, §12.3. The roadmap's T-REN-3, its Phase 3 (a history starts again only where geometry changed);
R-GPU-5. Found while timing Phase 2 (`docs/TDD_170_ROUTES.md`, §5): the user, 2026-12-04, "Do 171 first".

## 1. What was wrong

A vessel's surface row (`FORM` z: where its liquid's core begins, row by row, from its condensed volume; Stage 65) is
what `trace_core` tells a ray's medium by, so it is in the content tag, and a kept beam whose rays pass near the rows it
moved between is traced again and its history starts again (Stage 77's rule, `beam_means`). What lies in a vessel is
drawn to a sixty-fourth of a pixel (Stage 33: its level, vortex, surface and pile, "a pixel's rays are followed again
whenever what it looks through has moved at all"); the surface row was not. A liquid warming, dissolving or stirred
moves its condensed volume at every step of the lab, and its surface row crept with it:

- **The steaming bath** (Le Chatelier's tubes, its settled mark): the bath's row 655.6241 to 655.6393 over 330 frames
  (some 5e-5 of a row a frame), the tubes' as their contents move; the level the rays meet (`lie[15]`, drawn) moved twice.
  The content tag changed at 180 of 359 frames, and some 900 histories a frame of 5,100 read started again
  (`LAB_RECOLOUR_FRAMES`, every 8th pixel, scaled to the screen); a key-change tally put 22,900 of the play's refusals
  of a kept beam on that (against 105 settled pixels refused for colour).
- **The stir**: the malachite dissolving moves the flask's condensed volume as its colour changes.

## 2. The fix

`optics_compose` draws the surface row to a sixty-fourth of a pixel, as Stage 33 draws what lies in a vessel. A creep
of 5e-5 of a row a frame crosses a grain some every 300 frames.

## 3. What it changes

The picture: a liquid's core begins at its row to within 1/128 of a pixel (a ray's medium is told by it only in its
sliver). Its pixels keep their histories (their corrections) through a liquid's slow change of volume.

CPU, `LAB_RECOLOUR_FRAMES` (every 8th pixel; a frame's rays scaled to the screen), main against Stage 171:

| Play, mark | main | Stage 171 | Histories started again a frame |
|---|---|---|---|
| the cost play, stir | 27,592 | 10,136 | 399 to 120 |
| fast | 32,933 | 6,161 | 333 to 51 |
| infrared | 15,544 | 8,906 | 135 to 81 |
| the tubes, settled | 60,838 | 6,068 | 899 to 46 |
| whole | 90,923 | 45,369 | 1,447 to 320 |
| set down | 113,299 | 16,511 | 2,244 to 195 |
| close (zoomed) | 133,318 | 166,974 | 13,234 to 8,861 |
| the titration, running | 838 | 361 | 0 |

Every other mark as it was. **The zoomed bath spends more**: its pixels are large and their colour changes every
other frame; they started again every other frame before (each its beam's reading alone, never corrected) and are now
kept by the drift rule and take their corrections (under the frame's budget).

GPU (M3 Pro, `make pass-cost` in a window, ms a frame; two rounds each, main and Stage 171 alternating, each run
started at a load under 24; main is Stage 180's, the pass as Stage 176 left it):

| Play, mark | main | Stage 171 |
|---|---|---|
| the cost play, stir | 28.3, 36.2 | **11.3, 12.6** |
| fast | 21.2, 18.3 | **8.8, 9.6** |
| pour | 14.6, 19.2 | 12.5, 13.3 |
| infrared | 9.0, 7.4 | 8.3, 7.4 |
| settled, carry, rest | 5.8 to 9.1 | 6.8 to 8.4 |
| restart | 20.0, 15.2 | 14.6, 15.9 |
| the tubes, settled | 34.2, 39.4 | **14.2, 13.0** |
| whole | 30.6, 31.3 | 28.3, 28.0 |
| carried | 12.1, 13.4 | 12.2, 11.8 |
| set down | 37.0, 46.2 | **25.3, 24.6** |
| close (zoomed) | 113, 122 | **185, 178** |
| restart | 44.6, 48.3 | **76.1, 80.3** |

O4 on the GPU (`make screenshots`): Stage 169's at all 15 moments, pixel for pixel of what is visibly off (3_pour_panel
8, 14_held 5, 4_boiling 4, …; the worst 14), in O4's open range as before.

Stage 170's routes on top of this (the same runs): within a millisecond of Stage 171 alone everywhere but the tubes'
whole view (28 to 3 ms, a run at a load of 40; to be timed again with Stage 170).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 171.1 | The cause, measured (the content tag's fields frame by frame, a key-change tally) | done |
| 171.2 | The surface row drawn; `test_layers`' floor held to a grain | done |
| 171.3 | The frames' cost, CPU and GPU; O4 | done (§3) |
| 171.4 | The docs; the gate; the pre-land; the user's sign-off | Done: "Land the grain fix alone first, then proceed" (2026-12-04) |

## Verified

- The optics entries (`kept`, `layers`, `rays`, `reflection`, `optics`, `recolour`, `ghost`, `mirror`, …).
- `test_layers.cpp`: a floor lifts the surface row by its height, to a grain (it was held to 1e-5).

## Open

- **The zoomed bath and the tubes' restart** (above): both are frames where the bath's pixels, which before started
  again every other frame and so showed their beam's reading alone (no corrections: cheap, and grainy), now keep their
  histories and take corrections. On the GPU the zoomed close-up goes from some 118 to 180 ms a frame and the
  restart's ten frames from 46 to 78. The frame's budget of rays (Stage 33) is not what bounds them here; to be found
  next (the user, 2026-12-04: "Land the grain fix alone first, then proceed").
- The rest of Phase 3 (T-REN-3): `plain`, Stage 137's hold and T-GPU-4's throttle, where Stage 170's routes reach.
