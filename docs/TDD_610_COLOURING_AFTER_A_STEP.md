# Stage 610: a player's frames after a step (T-REN-ZOOM-18)

Stage 590 left fizz at 6x with its lean pass at 7 to 10 ms a governed frame for the eight frames after each step of
the lab, however few of its pixels were coloured (TDD 590 §7). Findings first (the Inbox, on the user's behalf,
2026-12-20): what those frames spend, judged by governed frames (`make pass-times ... GOVERNED=1`, three turns about).
Every time here is on the M3 Pro, a mark's mean over 96 frames (TDD 449), the play `census_close_fizz` cut to 20 s steps.

| Phase | What | Status |
|---|---|---|
| 610.1 | What the lean pass steps after a step (`LAB_LEAN_COUNT`) | Done (§1) |
| 610.2 | The bubbles shown again as their phase moves | Done (§2): not the cost |
| 610.3 | A changed pixel's second colour | Done (§3): the cost |

## 1. What the lean pass steps

`LAB_LEAN_COUNT=1` (a study's knob, for timing alone: its counts in the totals' 13 to 15, said each frame as `PL`):
the pixels the lean pass stepped, those coloured again, those whose step missed. Governed, each pass waited for, held at
6x: after a step the lean pass colours 45,000 to 51,000 pixels a frame for eight frames (the stride's), 9 to 15 ms
each; the pixels listed as changed and waiting their turn (up to 400,000) cost a millisecond at most (a frame of 48,000
listed and coloured 9.6 ms, one of 252,000 listed and 50,000 coloured 10.7). Fitted over the mark's frames, 170 ns a
pixel coloured. The hypothesis this stage was asked to test (each changed pixel listed again at every frame of the
stride) does not hold: the cost is the colouring itself. A step colours some 400,000 pixels, some 76 ms of the GPU
over the step's sixteen frames: 4.75 ms a frame on a floor of some 5.

## 2. The bubbles shown again

In the frames with nothing coloured, the lean pass reads 6 and 0.7 ms in turn: a pixel that looks through bubbles is
shown again as their phase moves (`bubbles_shown`), and the phase follows the lab's clock. With the bubbles still
(`LAB_BUBBLES_STILL=1`), governed, three turns: held 6x 9.61 to 9.62 ms, every mark within the turns' spread. Not a
player's cost.

## 3. A changed pixel's second colour

Where a pixel's content changed and its light passes a bubbly body, its step reads the fixed estimate a second time with
that body's bubbles left out (Stage 233, GAME_SPEC §12.2: the second of its two colours; `step_pixel`'s part 1). With
`LAB_SECOND_COLOUR=0` (for timing alone: no second colour, the bubbles not drawn as they are), governed, three turns:

| Mark | The tree | No second colour | |
|---|---|---|---|
| held fit | 7.41 (7.03..7.87) | 6.63 (5.97..6.97) | -0.78 ms, apart |
| arrive 2.4x | 10.55 (10.49..10.83) | 7.84 (7.81..9.31) | -2.71 ms, apart |
| settle 2.4x | 6.85 (6.79..6.85) | 6.29 (6.12..7.21) | overlap |
| held 2.4x | 6.81 (6.70..6.95) | 6.34 (6.08..6.41) | -0.47 ms, apart |
| arrive 6x | 15.92 (15.83..16.16) | 12.28 (12.24..14.94) | -3.64 ms, apart |
| settle 6x | 10.64 (10.46..10.88) | 8.29 (7.90..9.79) | -2.35 ms, apart |
| held 6x | 9.80 (9.67..10.11) | 7.75 (7.57..9.03) | -2.05 ms, apart |
| restart | 78.88 | 43.56 | -35 ms |

The second colour is a fifth of fizz's frame seen close, and its gain is significant at every close mark (a tenth of
the mean, 1 ms over 8.33): held at 6x it brings fizz under 8.33 ms.
