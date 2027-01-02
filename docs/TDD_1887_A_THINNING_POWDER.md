# TDD Stage 1887: a powder's last grains clear as they thin

GAME_SPEC §12.3 "Drawn as it was until it moves visibly"; O43, O12.

## What the user saw

Play of 2026-12-31 (13:01Z), puzzle "13 Full, but not for that": "when stirring and waiting for both salts to dissolve, the
transition from 99% dissolved to 100% dissolved looks strage, as if suddenly only a bottom layer is fully clear and above it's
not, and then the top gets clear, all looks like sudden non-smooth visual changes. Investigate".

## Reproduced

Sodium chloride (6 g) and potassium nitrate (4 g) tipped into `cup_1` of `data/puzzles/two_small_cups.json` and stirred; one
column of the cup read row by row, 60 frames a second, from 0.05 mL of solid left. The rows over the liquid's surface stood at
green 239 of 255 where the truth of the same scene was 214 to 219, until the last grain went; then they came to the truth at once.

## The cause

A powder stirred up through a liquid is a uniform haze: one number a vessel, not a number a row. A pixel is traced again when
its key changes, and its key took the haze on the pixel's own row. A pixel over the liquid's surface looks down through the
surface into the liquid, so it shows the haze, but there is none on its own row: its key did not change as the haze thinned.
When the last grain went the vessel's other signatures changed, and every such pixel was traced in the same frame.

Ruled out: eight variants of the pass with a shortcut off in each (samples in turns, idle steps, the kept beams, shared corners,
tiles at rest, the lay, the ratio) all showed the same stale rows. It is the key, not a shortcut past it.

## What changed

- `optics_pixel.glsl` `bubbles_told`: where a vessel bends a pixel's view, its key holds each vessel's uniform haze as it holds
  its bubbles (Stage 1293, the same fault with bubbles).
- `optics_scene.cpp` `optics_compose`: a uniform haze is drawn as it was until the light through it moves visibly, by the limit
  the other held colours have. Without this every such pixel would be traced at every frame of a dissolving.
- The same haze is in the signature of what stands behind a vessel.
- `check_O43` holds the drawn haze to the haze that is there.

## Tests

`native/tests/game/test_thinning_powder.cpp`: the play above. Limits set before the numbers were read: a row at most 8 levels of
255 from the truth, and at most 4 levels of change in a frame; the haze drawn anew in more than 10 frames and fewer than half.
Self-test: O43 fires on a haze drawn a tenth thicker than it is.

## Measured

One column of the cup, 20 rows, every frame, 60 frames a second (a throwaway probe, one run each, 2027-01-02; main at fabaea6d6).
Levels of 255. From frame 396 of 556 on, what is left is drawn as single grains (49 a mL, falling to 3).

| | main | this stage |
|---|---|---|
| before single grains: furthest from the truth | 17.7 | 4.2 |
| before single grains: most change in a frame | 3.7 | 3.1 |
| single grains: furthest from the truth | 26.7 | 10.5 |
| single grains: most change in a frame (the truth's own: 9) | 23.3 | 16.2 |
| as the last grain goes, and after: most change in a frame | 23.3 | 2.8 |
| the haze drawn anew for a change under its limit, frames | 46 of 335 | 0 of 283 |

The test fails on main (`run/stage-1887-fail-first/4d7ba8f9c`). With the change it fails too, by the limits set before the
numbers (`run/stage-1887/7f057d05e`): 8.4 from the truth (8), 16.2 in a frame (4), the haze drawn anew in 435 of 556 frames
(under half). Whether its limits are split where single grains begin is asked (question 2317); they stand until the answer.

## Not mended here: the cup's foot

While single grains drift past, a pixel of the foot's rows is drawn up to 10 levels brighter than the truth for a frame (row 16:
219, 235, 224, the truth 219, 225, 221), and row 17 stands some 9 from the truth, after the last grain too. Both are on main as
they are here. The cause is not known.
