# Stage 314: a flame moves

GAME_SPEC §12.5 "A flame moves"; the roadmap's T-LIQ-6 part 2, R-LIQ-6, R-LIQ-8. Built on Stage 313's fields and
Stage 233's two colours.

A Bunsen burner's flame puffs, lazily with its air near closed. With its air open it stands as a stiff blue cone. Its
puffing is a closed form of the simulated time and the burner's state, never state. Any speed-up or slow-down draws
the same flame at the same moment, and a frame that stands for a whole cycle or more shows its mean. The lab is as it
was: every digest, record and session.

## 1. The design

### Its cycle, solved ahead (`chem_flamegen`, `flame_field::solve`)
- While the solver averages (0.4 s after settling 0.3 s), it keeps each channel's fields as 2 ms frames, each the
  frame's mean.
- The light's rises through its mean (smoothed over 4 ms, as Stage 313 measured the flicker) mark the cycles. A
  frame's phase is its share of the way from the rise before it to the next, so each cycle runs 0 to 1 however long
  it is.
- Each harmonic n (cosine and sine) is the integral over the whole cycles of the field times cos or sin 2πnφ. Each
  frame is weighted by its share of its cycle, and its own 2 ms averaging is corrected by sinc (capped at a factor
  of 2, so a short noisy cycle cannot blow it up).
- Each harmonic is projected through every line of sight as the mean is, and kept on the same grid
  (`Rung::wave`: 3 harmonics, 6 grids). The inner cone stands still: it has none.
- Phase nought is where the light rises, so every rung's puff leaves at the same phase. The harmonics are
  interpolated between rungs as the mean is, so a valve's turn morphs one cycle into the next.
- **What counts as a cycle**: what the first n harmonics hold of the fluctuation (`Rung::captured`, n up to 8, by the
  cells' rings). A rung whose first three hold less than `cycle_least` (0.8) stands still: its waves are none.

### Its time (`Field::at_phase`, `flicker_hz`)
- φ = f t, with t the pass's phase (the lab's simulated seconds at the frame's clock, wrapped at 64 s, Stage 233) and f
  the burner's frequency: Cetegen and Ahmed's for its bore (1.5 / √D), to a 64th of a hertz. A whole number of cycles
  fits 64 s, so the wrap is no step.
- One frequency for each burner, whatever its flow, so a turn of the valve never shifts the phase. The solver's own
  cycles (11.3 to 12.9 Hz) give the shape, resampled to one cycle.
- **A frame is its mean over its span** (`OpticsScene::phase_span`: the simulated seconds since the frame before, set
  by `compose`). Each harmonic is turned to its phase at the span's middle and multiplied by sinc(π n f Δ), the exact
  mean of a harmonic over a box in time.
  - At 1x and 60 frames a second, the harmonics are damped to 0.90, 0.64 and 0.30.
  - At a speed-up whose frame spans a whole cycle or more, the frame shows the mean, with no strobing.
  - Paused, the span is nought and the flame stands at its phase.
- No column is under nought (the sum is clamped, as the pass clamps a column).

### Drawn (`optics_pixel.glsl`, `optics_scene.cpp`, `ui_compose.cpp`)
- A field's block in the images' buffer is its mean and then its 6 harmonic grids (`FIELD_BLOCKS` 7).
- Each body of a flame carries:
  - `FLAME_CYCLE` (`BUBBLES_DRAWN`'s x, y): its flame's first body and its frequency (none where it stands still);
  - `FLAME_WEIGHTS` (`GAS_DRAWN`): each channel's luminance a unit of its column (`look.light` times its emitter's
    luminance).
- `layer_at` reads the field at the phase where one is drawn (`field_factors` once a layer; `thing_at` adds
  `field_waves`). Where none is drawn, the mean read is unchanged, bit for bit.
- **Cached as two colours** (Stage 233's rule, §12.2). A flame's light is a layer of the pixel's path, read when the
  path is made, not where the beams are read.
  - So the step finds the moving flame in the pixel's own layers (`flame_in`): its tap is the pixel's centre.
  - It reads its second colour on a copy of the path with that flame dark (`path_without`), through the same single
    `beam_means` call site.
  - `layer_at` forces a flame dark too (`force_body`), for a ray that reads a layer anew.
- **Shown** (`flame_shown`): the light is a straight line between the mean and none of the flame, in
  R = (Σ w_c C_c(φ)) / (Σ w_c C_c(mean)), the flame's columns at the tap.
  - In the long-wave (the debug infrared view) R is its hot gas's alone.
  - R is exact where one channel is all the pixel sees, and keeps the brightness where channels mix.
  - A pixel that sees a moving flame and bubbles (or two flames) is drawn in the mean.
- **The flat tier**: each channel's outline at the frame's phase (`Field::at_phase`), at the mean's level.
- **The hosts**:
  - The CPU's `Use` sets `bubble_span` from the scene.
  - The Godot host's push constant was at its 128 bytes, so its word for whether the phase moved became a float,
    `phase_step`: −1 if it did not, else the span.
  - The C API appends `cg_optics.phase_span`. The test scenes' file is `chem2sce6`.
- **Requests kept**: session 69 asked that whatever moves with time enter `compose()` as an explicit input. The phase
  and its span are the frame's settings, from the lab's clock; a flame's bodies depend on lab state alone.

## 2. What was found on the way

- **A flame's light is a layer of the path, not of a beam.** 233's noting (`tap_on`) and forcing (`force_body`) sit
  where the beams are read. A flame's `glowing` is read when the path is made, before the parts loop. So the first
  try drew the mean at every phase: 20.6 on the eye metric from the truth, the shown pixel the mean's to a hundredth.
  The step now finds the flame in the path's layers and darkens it there.
- **The spirit burner's flames have no cycle.** Their first three harmonics hold 0.04 to 0.61 of their fluctuation,
  and the higher ones blow up where a noisy "cycle" is a few frames long. Their puffing in Stage 313 (15 to 44 Hz)
  was the solver's noise, so they stand still, and the sinc correction is capped.
- **The soot's mean dips under nought** by a hair (−1.4e-6 against its most 2.7e-4: the advection's), which the pass
  clamps. A whole cycle's span is the mean with those at nought.
- **The soot puffs up to one and a half times its mean.** Its harmonics' sum dips under nought where the puff is
  sharp and is clamped there, so the moments' mean is within a tenth of its most of the mean (the mantle's within a
  hundredth).
- **The calibration's luminance was compiled out of `chem_flamegen`** (whose table is empty, so the branch went), but
  a line outside it was not: the luminance is taken inside the same branch.

## 3. What was measured

| Rung | Its cycle | What its first 3 harmonics hold |
|---|---|---|
| Bunsen 0.05 | 12.6 Hz | 0.977 |
| Bunsen 0.15 | 12.0 | 0.979 |
| Bunsen 0.30 | 11.3 | 0.961 |
| Bunsen 0.45 | 11.5 | 0.952 |
| Bunsen 0.60 | 12.9 | 0.963 |
| Bunsen 0.75–1.0 | steady | — |
| Spirit 0.3 / 0.65 / 1.0 / 1.35 | (noise) | 0.435 / 0.035 / 0.103 / 0.609: drawn still |

- Drawn at 15 Hz (the Bunsen's 10 mm bore) and 19.36 Hz (the spirit burner's wick, unused while it has no cycle).
- A Bunsen at 0.3 open, 40 × 202 px, frames a sixtieth of a second apart, against the truth at each phase:
  - at most 2.9 on the eye metric (lightness to a hundredth; b* off by up to 4 where soot and mantle mix);
  - a pixel's L* swings by 28 over eight frames;
  - no pixel restarted.
  - A frame a whole cycle long is its mean to 1e-6.
- A sweep of the valve in 400 steps, at phases 0, ¼, ½ and ¾: no channel's light moves by more than 1.8 % of its most
  in a step. That includes the cycle's fade to the stiff cone, from 0.6 to 0.75.
- In time, a 200th of a cycle moves no cell by more than 0.7 % of its most for the mantle and 7.8 % for the soot,
  whose puff is sharp.
- The cost:
  - the per-pixel source: 134 lines and 10 functions more, and `step_pixel` 0.9 % more written out
    (`tools/shader_budget.json`);
  - the passes' compile (`tools/pass_budget.json`): RESAMPLE +8 % instructions (the harmonics in `thing_at`),
    SCREEN +2.3 % (the display).
- Nearer closed, on the CPU against the truth: at 0.05 at most 1.1 (a pixel's L* swings by 46), at 0.15 at most 3.2.
  The field's soot light over a cycle stays within 12 % of its mean at 0.05 and swings from 0.54 to 1.81 of it at
  0.3.
- On the GPU (`make pass-cost PLAY=data/plays/flicker.json`, `LAB_SHOTS`), M3 Pro at 1920 × 1080:
  - a frame 6.1–7.3 ms, settled, puffing, near closed and wide open alike;
  - at 0.3 a picture half a cycle on is a tall puff, then a short flame: 1,526 pixels apart by more than 8 of 255;
  - near closed, 415 pixels; wide open, none (at most 3 of 255);
  - two pictures a whole cycle apart are the same to the bit: the flicker is the clock's alone.
- A play's picture is taken three frames after it is asked for, while the play goes on (`chem_lab.cpp`). So a shot
  asked for sooner than that after the last one replaces it, and one before a change pictures what follows the
  change. The play's shots are four frames apart or more, its puffs five: four at 120 Hz are half a cycle of 15 Hz.
- Headless, each shot says "Parameter "t" is null" (there is no picture to read). Stage 313's `flames.json` does
  the same: nothing of this stage's.

## Open

- **The hue where soot and mantle mix** (met by Stage 498, with no third read; and the last of these, the metals' weight): one ratio holds the brightness but not the two channels' colours apart,
  so b* is off by up to 4 there (2.9 on the eye metric). Exact would take a third read (the soot dark alone) and two
  more vec4s of a pixel's state.
- **The spirit burner's flame stands still.** Its solve's fluctuation is noise at six cells a radius (TDD 313, Open).
  A small laminar flame flickers little, but a tall one does.
- **The mean of a sharply puffing soot is cut where its harmonics dip under nought**: by up to a tenth of its most
  in places, an approximation of three harmonics.
- **A flame's metals glow in its mantle**, and the mantle's weight in R is its emitter's alone, not with the metals'
  light.

## What was done

| Phase | What | State |
|---|---|---|
| 1 | The solver's frames and harmonics, `cycle_least`, the generator's output; `Field::at_phase`, `flicker_hz` | done |
| 2 | The scene (a field's block with its harmonics, `FLAME_CYCLE`, `FLAME_WEIGHTS`), the span through compose, the C API and the Godot push constant | done |
| 3 | The pass: the field at a phase, the flame found in a pixel's layers, its second colour, `flame_shown` | done |
| 4 | The flat tier's outline at the phase | done |
| 5 | Tests: the cycle, the closed form, the sweeps, the frames against the truth, a whole-cycle frame its mean | done |
| 6 | Docs: GAME_SPEC §12.5 and §20, DATA_SOURCES, sources.json, ARCHITECTURE, roadmap rows | done |
| 7 | The commit gate, the still picture's bits against main's (`make pass-ab`), the GPU's build and look; the user's look | done (signed off 2026-12-08) |
