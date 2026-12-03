# TDD 167: Re-colouring from stored geometry, its study (Stage 167)

GAME_SPEC §12.2. The roadmap's T-REN-3, its Phase 0 (`docs/roadmap/ROADMAP.md`, `REDESIGN.md`); R-GPU-5. **No
behaviour changes**: no digest, no record, no golden moves; nothing in the pass reads what this stage adds.

## The request

The user, 2026-12-03, after asking why stirring frames cost 21 ms where the pass with no reflections takes 12
(TDD 136, Open): separate the geometric tracing from the colouring, so that a change of a spectrum alone colours
anew from geometry already traced, in a way that serves every spectral change, not the vortex alone. The plan the user
approved: Phase 0 measures first (this stage); Phase 1 keeps a branch's light as geometry; Phase 2 keeps a pixel's
correction rays as geometry; Phase 3 starts a history again only where geometry changed; Phase 4 (later, if
measured worth it) ages the stored geometry while it drifts slowly.

## 1. What was there

- **A stirred flask whose vortex has stopped growing still costs every frame.** A 30 s stir, read on the reference
  (a driver in the session's scratchpad, every frame): the vortex stands at 0.699 of its largest from about 10 s on,
  but the flask's body changes at every step of the lab (its rows of light, its colour tag, its temperature, its haze,
  its level, while the malachite dissolves), and about 3,100 of its pixels are read every frame from then on.
- **A beam is already geometry** (Stage 33, `keep_beam`, `kept_beam`): its record holds the chords and passes, and
  is read with what the bodies hold now, so a change of colour alone traces no beam (`test_kept.cpp`).
- **A correction is light, not geometry.** `beam_correction` traces a fresh ray at a place of the pixel and a
  wavelength, and returns its light less the beam's. The pixel's history is the mean of those: a function of the
  colours. After a change of colour it is kept only by a pixel whose rays all go one way and that had settled
  (`plain`, `step_pixel`); a pixel whose rays part (a rim, a surface, a vortex) drifts and starts again, and takes its
  corrections at the full rate.
- **A branch's light is light** (`mlit`, Stage 133): kept with the beam as the light a mirror brought at its
  wavelength, so a bending body's colour tag is in its shape tag (`optics_scene.cpp`), and a clear vessel whose colour
  changes traces its beams again.

## 2. The study

`optics_recolour_study` (`src/optics_recolour.inc`, included by the reference in float64 after the per-pixel source,
so it calls the source's own `ray_met`, `ray_shade` and `wall_point`; declared in `lab/optics_scene.hpp`):

- In a scene (the geometry), every `step`th pixel that bends light (gratings left out: their ways are drawn), `bands`
  bands of equal energy, `per_band` rays each, at places of the pixel and wavelengths within the band laid as a
  correction's are; a ray's `RayMet` is its geometry (the bodies and kinds it met; each one's pass, chord, where it
  met it, its glass's take and its mirror; where it landed), and the wall where it landed.
- For each scene of colours (its rows, lights and table read; the rays kept): **exact**, each ray coloured anew
  (`ray_shade` under the colours, times its wall), by band, as XYZ; and the variants, the eye metric between each
  and exact as shown (8-bit sRGB, `lab::shown`, `eye_difference`):
  - *not coloured anew*: the pixel as it was under the geometry's own colours (what a stale history shows);
  - *samples K*: each band's rays by route, cut into K bins by their summed chord, each bin one ray of its mean
    geometry coloured at each of its rays' own wavelengths (what binning the geometry alone loses);
  - *kept, the spectrum pooled*; *kept K=2*: a pixel's rays by route and chord bin over the whole spectrum, each
    bin's weight a line in the spectral place;
  - *routes at N nodes*: each route's share and mean geometry at N nodes evenly over the spectral place
    (`map_place`), a ray counted into the two about its place by the hat between them, read at each band's middle
    between the nodes the same way: a form a pixel could keep, of N × (2 + 7 a bent slot) floats a route.
- The colours: the scene's own; the same play later (the stir at 12.5, 15 and 20 s and after 3 s at 600x; the tubes
  2.5 s on); and the scene with every liquid's absorption times 0.25, 4 and 16.
- `test_recolour.cpp`: the self-test runs always (each ray its own bin is exact, to 1e-6, under its own colours and
  others; not colouring anew differs visibly where the liquids are eight times as dark); the study prints with
  `LAB_RECOLOUR_STUDY` (`LAB_RECOLOUR_STEP`, `LAB_RECOLOUR_PER_BAND`, `LAB_RECOLOUR_NO_MIRROR=1`,
  `LAB_RECOLOUR_DEBUG=x,y` for a pixel's bands); what changes frame by frame with `LAB_RECOLOUR_FRAMES`.
- `OpticsFrames::corrections()`: of a frame's rays, those of the corrections (`corrections_taken`, summed over the
  sample's pixels by the CPU's frames; the GPU's source is not touched).

## 3. What it found

### What changes frame by frame (`LAB_RECOLOUR_FRAMES`, single precision, every eighth pixel, scaled to the screen)

| Play, mark | Frames | Geometry moved | Only a colour | Rays a frame | Of them corrections' | Beams traced | Histories started again |
|---|---|---|---|---|---|---|---|
| cost, stir (20 s at 1x) | 2,400 | 165 | 1,035 | 31,766 | 26,455 (83 %) | 754 | 749 |
| cost, fast (600x) | 360 | 13 | 195 | 35,580 | 30,797 (87 %) | 774 | 518 |
| cost, infrared | 360 | 0 | 180 | 17,781 | 17,196 (97 %) | 113 | 199 |
| cost, carry | 90 | 90 | 0 | 198,181 | 0 | 21,915 | 0 |
| cost, pour | 421 | 421 | 0 | 199,882 | 227 | 22,157 | 102 |
| tubes, settled (the steaming bath) | 360 | 20 | 161 | 64,876 | 58,505 (90 %) | 1,023 | 1,033 |
| tubes, set down | 360 | 5 | 175 | 111,765 | 83,089 (74 %) | 3,379 | 2,260 |
| titration, running | 120 | 0 | 0 | 817 | 817 | 0 | 0 |

Where a frame costs while nothing moves (the stir after its vortex, the steaming bath, the infrared view), about half
the frames change only a colour and three quarters or more of the rays are corrections. Where something moves
(carried, poured), the beams are the cost and nothing here changes them. At 600x a vessel's contents change more at
once and as often (8d's note, 2026-12-03: its kernel stages make fewer, longer steps; the 1x figures do not move).

### What keeping geometry loses (`LAB_RECOLOUR_STUDY`, every 16th pixel, 16 bands of 32 rays)

The eye metric against each ray coloured anew; the worst pixel (p99 is the same at these counts), under the scene's
own colours and with every liquid sixteen times as dark:

| Variant | Stir, own | Stir, x16 | At rest, x16 | Tubes, own | Tubes, x16 | Titration, x16 | Floats a pixel |
|---|---|---|---|---|---|---|---|
| not coloured anew | 0 | **44.2** | **24.5** | 0 | **51.2** | 8.0 | — |
| samples K=1 (the geometry binned by route, nothing else) | 0.75 | 0.75 | 0.75 | 1.07 | 0.55 | 0.55 | — |
| kept, the spectrum pooled | 1.25 | 1.25 | 0.77 | 1.98 | 4.29 | 0.98 | 16-19 |
| routes at 4 nodes | 0.91 | 1.17 | 0.77 | 1.57 | 2.94 | 0.98 | 53-61 |
| **routes at 8 nodes** | **0.74** | **0.74** | **0.74** | **1.01** | **1.89** | **0.73** | **105-122** |
| routes at 16 nodes | 0.74 | 0.74 | 0.74 | 1.01 | 1.61 | 0.63 | 210-245 |

The real changes of a play are smaller than the darkened liquids: not colouring anew is 0.6 apart after 0.5 s of the
stir, 2.9 after 8 s, 11.0 after 3 s at 600x; the binned forms are the same under every colour (their error is the
form's, not the change's).

- **Binning the geometry costs nothing visible.** A route's summed chord spreads by 0.3 to 1.6 % over a pixel; chord
  bins (K = 2, 4) add nothing over one bin a route. A pixel takes 1.3 to 1.8 routes (75 to 83 % of pixels one, 9 to 19 %
  two, 5 to 13 % three or more, a few up to nine).
- **The spectrum is where a kept form loses.** A route's share and geometry move with the wavelength (a ray at an
  edge goes another way in the red than in the blue; the wall's ruling under a bent view moves with the dispersion).
  A weight that is a line in the place fails (*kept K=2*: 4 to 6 apart, its lines negative at the spectrum's ends and
  cut); nodes do not: 8 nodes are within 1 where the colour is the scene's own and within 1.9 with every liquid
  sixteen times as dark, at about the size of a kept beam's record (120 floats).
- **The mirrors are not what limits it** (`LAB_RECOLOUR_NO_MIRROR=1`: 8 nodes 0.65 to 2.3, the same ranks). But the
  study keeps each ray's `mlit` as traced on both sides: it does not measure how stale a mirror's light is under a new
  colour. That is Phase 1's to remove, not to measure here.
- **With 8 rays a band** (the first runs, every 8th pixel) every kept form looked worse (8 nodes 1.2 to 2.3): the
  exact side's own noise, which a form that reads between bands does not repeat. 32 rays a band are the figures
  above.

### Decision

**Go**, on these figures, to the pass's phases, with the form: a pixel's rays by route, each route's share and mean
geometry at **8 nodes** of the spectral place (4 where a lower tier's pool asks for less: T-GPU-2), no chord bins; a
pixel with more routes than its record holds keeps today's rule.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 167.0 | The study: `optics_recolour_study`, `test_recolour.cpp`, `OpticsFrames::corrections` | done |
| 167.1 | The study's findings: what changes frame by frame; what a kept form loses; the form chosen | done (§3) |
| T-REN-3 Phase 1 | A branch's light kept as its geometry; the colour tag out of the shape tag | a later stage (after Stage 165) |
| T-REN-3 Phase 2 | A pixel's corrections kept as routes at nodes; the history colours anew | a later stage |
| T-REN-3 Phase 3 | A history starts again only where geometry changed; `plain`, Stage 137's hold and T-GPU-4's throttle retired where it reaches | a later stage |

## Verified

- `test_recolour.cpp`'s self-test (always; 0.6 s): each ray its own bin within 1e-6 of each ray coloured anew,
  under its own colours and liquids eight times as dark; not coloured anew more than 1 apart under the darker ones.
- The study's printouts (§3) reproduce with the environment above.

## Open

- **A route cap for a record of fixed size**: 75 to 83 % of pixels take one route, 9 to 19 % two, 5 to 13 % three or
  more (a few up to nine). Phase 2 chooses the cap (two routes hold 87 to 95 % of the pixels) and what a pixel past it
  does.
- **A mirror's light under a new colour**: not measured (both sides keep `mlit` as traced); Phase 1 keeps it as
  geometry and this study then holds it too.
- **T-LIQ-5** (peer 5b, 2026-12-03) builds its animated bubbles on the stored geometry: each kept crossing keeps where
  it met its body and its chord there (a node's mean place: a texture finer than a pixel's footprint is flat by its
  definition).
