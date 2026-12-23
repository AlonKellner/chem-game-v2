# TDD 782: the thermal camera's display without stripes (Stage 782)

GAME_SPEC §13 (thermal: its screen), §12.3 (a sensor's display, Stage 48). The user's report (inbox request 169,
2026-12-22): the thermal camera's display shows vertical colour stripes once set down and on (main's too).

## 1. The cause

A sensor's display (Stage 48, `relay_stripes` in `optics_pixel.glsl`) is an LCD whose pixels are the layout's pixels
(`room.pixel` screen pixels each: about 2 at the bench's whole view, 4.8 at 2.4x), each of three subpixels side by side,
0.8 of a third lit across and 0.9 of the pixel down. The pass drew them as they are at every view: an LCD pixel of 2 to
5 screen pixels has subpixels of 0.7 to 1.6, seen as vertical stripes of the primaries (orange, green, violet under the
iron bow's pink), aliased where a pixel holds one and part of the next. The truth (`optics_relay_truth`, O25) calls the
same function, so O25 held: the stripes were the design, not the pass's error. A sample's span was also cut to the LCD
pixel under its centre.

## 2. The change

- `lit_along(u, from, to)`: what of [0, u] lies within [from, to] of each unit, exactly; a sample's coverage of each
  subpixel, and of the lit rows, is its difference across every LCD pixel the sample reaches (no cut).
- Under 8 screen pixels an LCD pixel a sample is widened to the LCD pixel: it shows the subpixels' mean, the pixel's
  colour; from 16 as it is (the subpixels seen: TDD 48's at 14.6x, an LCD pixel 29 screen pixels); between, in
  proportion. Judged by the screen's pixel, not the sample: the pass cuts a pixel into halves and quarters at edges,
  and a quarter resolving the subpixels would alias them again in its pixel's mean. The design numbers (8, 16) are the
  sign-off's to judge.

## 3. Measured

The thermal play (`data/plays/thermal.json`) to its camera warmed, its screen drawn by the CPU's frames (`shown`, 60
frames, settled) over 160 x 120 screen pixels at its centre, main's shader and 782's (`build/s782/`,
`display_{1x,2.4x,14x}_main_left_782_right.png`, 4x enlarged):

| View | LCD pixel | Main | 782 |
|---|---|---|---|
| 1x (whole bench) | ~2 px | stripes of orange, green, violet; the text fringed | the iron bow's pink, its text white |
| 2.4x | 4.8 px | stripes, the cross fringed | pink, the cross white |
| 14.6x | 29 px | the subpixels | the subpixels, as before |

O25 holds at all three (the play's screen, `check_O25` every fourth pixel). The test (`test_lwir.cpp`, Stage 782): the
Camera's display at an LCD pixel of 4.8 and of 24 screen pixels, the most a pixel's primaries part.

## Phases

| Phase | What | State |
|---|---|---|
| 782.1 | The cause found (the subpixels drawn at every view; the span cut) | done |
| 782.2 | `lit_along`; the mean under 8 screen pixels an LCD pixel, the subpixels from 16 | done |
| 782.3 | Pictures before and after (1x, 2.4x, 14.6x); the test | done |
| 782.4 | The ask (request 374: signed provisionally by the inbox, on the user's behalf; the user looks after) | signed |

## Open

- The spectral viewer's screen (Stage 42, `image_row_over`) reads its subpixels exactly over any sample, unwidened: at
  2.4x a regular pattern of its primaries. Not reported; the same widening would serve it.
