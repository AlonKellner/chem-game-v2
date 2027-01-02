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

`native/tests/game/test_thinning_powder.cpp`: the play above. Levels of 255; what each reads with this stage in brackets
(`run/stage-1887-proposed/9db12d8ed`).

- No row changes by more than 4 in a frame before single grains are drawn (3.1), nor as the last of them goes and after (2.8).
- Every row stands within 8 of the truth (6.6), each tenth frame, and every frame from the single grains on; but for two rows at the
  cup's foot, held at 12 while grains drift and 9 after: row 16 while they drift (10.5, one frame past 8; 0.05 after the last), and
  row 17 from the first of them on (9.5, then 8.4).
- The haze is never drawn anew for less than its limit (0 of 304), and is drawn anew in more than 10 frames.
- Self-test: O43 fires on a haze drawn a tenth thicker than it is.

The limits of 8 and 4 were set before the numbers were read, and held on every row and frame, with the haze drawn anew in fewer than
half the frames. So held the test fails with the change too. They were split where single grains begin after the numbers were read: the
user's yes, 2027-01-02T09:20:14Z (question 2317).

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

The test as first written fails on main (`run/stage-1887-fail-first/4d7ba8f9c`). With the change it failed by its first limits
(`run/stage-1887/7f057d05e`): 8.4 from the truth (8), 16.2 in a frame (4), the haze drawn anew in 435 of 556 frames (under half).

### The pass size record, and the GPU's time

`tools/pass_budget.json` rises by 41 instructions in each pass that reads the haze: 0.06 to 0.09 %, RESAMPLE 0.28 %. `shader_budget.json`
stands as it was. The user lets the record rise where drawing is measured no slower (2027-01-02T09:20:14Z).

`make pass-times PLAY=data/plays/cost.json SECONDS=2 TURNS=3 BASE=cab219a37`, this Mac (M3 Pro), main's shader and this stage's in this
stage's build, turn about; all passes, milliseconds a frame, the three turns' median and range:

| mark | main's shader | this stage's |
|---|---|---|
| settled | 4.86 (4.79 to 4.90) | 4.79 (4.73 to 4.84) |
| carry | 7.85 (7.78 to 8.09) | 7.73 (7.46 to 8.13) |
| pour | 8.96 (8.73 to 8.99) | 8.67 (8.48 to 9.15) |
| rest | 7.95 (7.80 to 8.24) | 7.72 (7.45 to 8.28) |
| stir | 7.25 (6.86 to 7.42) | 6.89 (6.83 to 6.95) |
| fast | 4.96 (4.95 to 5.13) | 4.90 (4.86 to 4.94) |
| infrared | 4.34 (4.31 to 4.38) | 4.26 (4.26 to 4.35) |

No slower. The play stirs and pours, but dissolves no powder to its last grain: that moment's own time is not measured.

## Not mended here: the cup's foot

Two open items, both by 2027-01-14, on main as here; the cause of neither is known.

- `reported:1798862809`: while single grains drift past, a pixel of row 16 is drawn up to 10 levels brighter than the truth for a
  frame (219, 235, 224, the truth 219, 225, 221). Its change in a frame, 16.2, is held by no test.
- `reported:1798862810`: row 17 stands 8.4 from the truth after the last grain too (main about 9).
