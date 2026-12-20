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
| 610.4 | One walk of the kept beams for both colours (option (b) of the Inbox's question 17) | Done (§4): its ceiling short of 8.33 ms; not built |

## 1. What the lean pass steps

`LAB_LEAN_COUNT=1` (a study's knob, for timing alone, said each frame as `PL`; at a47b2e398, not landed: Stage 583 has since taken the totals it counted in):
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

## 4. What one walk for both colours could save

The Inbox's answer to question 17 (on the user's behalf, 2026-12-20): first (b), the second colour read in the same walk
of the pixel's kept beams as the first, the same picture bit for bit; (a), the second colour taken from the first by
the pixel's own ratio, only if (b) does not bring fizz's marks under 8.33 ms. Before building (b), its ceiling:
each band's light carries the bubbles' haze (`bubbles_seen`, read by `beam_spots` and `beam_band_by` within
`beam_read`), and the body to leave out is known only once the first read has passed it, so one walk still reads every
band's light twice. It shares only the walk: each kept beam's loads, its cuts, the loop. `LAB_SECOND_COLOUR=2` (for
timing alone, as `=0`: `OPTICS_SECOND_COLOUR`, 1 unasked, the one knob of this stage that lands) keeps the second walk and reads none of its bands' light (`beam_read` returns nothing for it): the frame
(b) cannot go under. Governed, three turns about:

| Mark | The tree | Second walk, no light (`=2`) | No second colour (`=0`) | The walk alone |
|---|---|---|---|---|
| held fit | 6.81 (6.16..6.88) | 6.38 (5.90..6.51) | 6.21 (5.64..6.76) | 0.17 |
| arrive 2.4x | 10.71 (10.56..11.97) | 8.89 (8.38..8.92) | 7.67 (7.12..7.84) | 1.22 |
| settle 2.4x | 6.93 (6.61..7.16) | 5.95 (5.63..6.86) | 6.44 (4.86..6.81) | within spread |
| held 2.4x | 6.90 (6.56..7.14) | 5.67 (5.66..6.57) | 6.21 (4.86..6.30) | within spread |
| arrive 6x | 16.31 (15.55..16.54) | 13.24 (12.65..14.99) | 11.98 (11.76..12.62) | 1.26 |
| settle 6x | 10.59 (10.30..10.87) | 8.55 (8.31..8.92) | 8.08 (7.93..8.33) | 0.47 |
| held 6x | 9.53 (9.47..10.25) | 7.71 (7.51..8.04) | 7.56 (7.31..7.76) | 0.15 |
| restart | 82.56 | 49.31 | 41.46 | 7.85 |

The second colour's cost is its bands' light, not its walk: held at 6x the walk is 0.15 ms of its 1.97, settling
0.47 of 2.51. (b) would take fizz held at 6x from 9.53 to some 9.4 ms, settling from 10.6 to some 10.1: short of 8.33,
as the Inbox's answer foresaw it might be. Not built. What would reach 8.33 does not read the second colour's light
band by band: (a), the second colour from the first, approximate, and so the user's to judge by eye at fizz's bubbles
seen close, proposed as its own stage with its invariant.

(The rule this stage's status to the Inbox gave before the run read the other way round, "if the walk-only version
lands close to no second read, build (b)"; it was written wrongly: the version close to no second read is the one whose
saving (b) cannot share.)
