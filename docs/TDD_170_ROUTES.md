# TDD 170: A pixel's corrections kept as geometry (Stage 170)

GAME_SPEC §12.3, §18 (O33). The roadmap's T-REN-3, its Phase 2 (`docs/TDD_167_RECOLOUR.md`: the study and the plan;
`docs/TDD_169_BRANCH_GEOMETRY.md`: Phase 1); R-GPU-5. The user, 2026-12-04: "proceed to the next phases".

## 1. What was there

A bending pixel's picture is its beam's reading (kept, Stage 33: geometry, coloured where it is read) and its
corrections (`beam_correction`: a traced ray's light less what the beam says of its place). The corrections were kept
as light alone, in the pixel's history `d`; so where a colour changed, a pixel whose rays part (a rim, a surface, a
vortex: never `plain`) kept a history of the colours that were (the drift rule) or started it again, and its
corrections were taken again by rays.

## 2. What the study chose (Stage 167's, run again with Stage 169's branches; `LAB_RECOLOUR_STUDY`, every 16th pixel, 16 bands of 32 rays)

Phase 0 kept every number of a route at eight nodes; its study pooled the later branch as the first ray's (before
Stage 169 a branch was light). Pooling every number of the geometry, the branch's too, the eye metric against each ray
coloured anew, worst pixel (its mean):

| Variant | Stir, own | Stir, liquids x16 | At rest, x16 | Tubes, own | Tubes, x16 | Titration, x16 | Floats a pixel |
|---|---|---|---|---|---|---|---|
| every number at 8 nodes | 1.15 (0.15) | 1.76 | 0.77 | 2.71 | 3.30 | 0.73 | 240-1000 |
| share and wall at 8 nodes, the rest a line in the place | 1.15 | 1.76 | 0.77 | 3.61 | **117** | 0.74 | 84-323 |
| **share and wall at 8 nodes, the rest pooled** | **1.68 (0.24)** | **1.76** | **1.54** | **2.31** | **3.37** | **0.74** | **58-210** |
| as that, 3 routes as they come, the rest as it was | 1.81 | 3.61 | 3.61 | 2.36 | 16.3 | 1.41 | — |

- **Pooled**: a route's geometry spreads little over a pixel (Stage 167), and a line in the place overshoots where a route
  has few rays (the tubes: 117). Its share and wall need the nodes (a route's share moves with the wavelength).
- **Three routes**: what is past them keeps its light as it was; under the plays' own changes of colour (the stir 12.5 to
  20 s, 600x; the tubes 2.5 s on) that is 2.4 at most, and the liquids sixteen times as dark show it (16 in the tubes).

## 3. Design

- **The record** (`KEPT_RECORD`: after the pixel's one beam, 51 vec4s; `KEPT_VECS` 93, `CG_OPTICS_KEPT_VECS`): a head
  (1 kept, -1 spoiled until the history starts again, 0 never begun; the routes; the corrections; the wall's tag), `C`
  (what of the history `d` the corrections are, linear sRGB), `R` (what the routes came to under the colours they were
  last coloured with), the corrections by node and the wall the beam put under them by node (eight nodes of the
  spectral place, by the hat), `Q` (what the beam's own reading came to then), and the rows the corrections met what lies
  in bodies on; then three routes of fourteen vec4s: the route's key (a hash of the surfaces that turned
  it, what it met, its branch's slot and kind, its mirror's slot; each slot's body and kind), its share and wall by
  node, and its geometry's sums (each slot's pass, chord, where; its glass's take; its later branch; its mirror).
- **A correction** read with a kept beam over the whole spectrum (`route_live`) is added to its route (`route_add`), or
  begins one where one is free; past three, or one that met a grating's ways, a neighbour's rays, its branch's body again
  (Stage 169's guard), keeps its light as it was. `C` follows the corrections' part of each batch (`route_took`).
- **A change of colour** (the content key moved, the beam held): the routes are coloured as the bodies are now
  (`route_colour`: over 16 bands, each route's light by its share and wall at the band's place, `ray_shade` of its
  pooled geometry, less the beam's `beam_shade` under the wall it put there), and `C` moves by that less `R`. **Only the
  change**: the routes are another sum of the same corrections than `C`, near it as the samples allow (a pixel's 128
  corrections by node come to a part in a hundred of its light from `C`: the eye metric 0.4 on the mean, 5 at worst at a
  rim), so the change is coloured by them and the rest is `C` as it is: where nothing changed nothing moves. The history
  keeps its points and frames; its beam's own part (`d - C`) moves as its fine reading less its fixed estimate does (`Q`, §4).
- **Only a pixel that has its points** is coloured so: `R` is coloured at each batch that leaves the pixel with its
  points and at each change (`route_measure`, one place in `step_pixel` after the batch: a pixel coloured anew takes no batch that frame), and forgotten at any other batch (and where the drift rule or the plain
  rule carried `C` as light). A pixel still taking its corrections follows the rule it had (its batches refresh it).
  Measured first the other way (§4): a pixel taking its corrections while its colour changes at every frame drifted,
  each batch moving `C` by its corrections' light and `R` by another sum of them.
- **Hosts**: `OpticsFrames::routes(false)` keeps corrections as light alone (the picture with beams kept and none is the
  same only so: O12's and Stage 169's tests); `OPTICS_ROUTE_HOOK` prints a pixel's colouring (`LAB_ROUTES_PIXEL=x,y`,
  `LAB_ROUTES_TALLY`).

## 4. What the GPU showed, and three guards

`make screenshots`, the first build: O4 as Stage 169's at every moment but the infrared view (14 pixels visibly off,
51 at worst, on the condenser's edge; Stage 169: 1, 14), the same each time. With the routes off on the GPU alone it was
Stage 169's again; on the CPU, frozen or through the cost play's infrared mark, nothing. Each guard below was found on the
way; the last was the cause.

- **The view's range was lost in single precision** (the cause). A record is for the pixel's shape key, and the
  long-wave view adds 0.41 to it; on the GPU the key is a float sum of large tags and 0.41 is lost in its rounding, so a
  beam traced in the visible was read in the long-wave view. Before, such a pixel's estimate moved far and its history
  started again (the drift rule); kept as routes, it carried the visible history into the long-wave. Bisected on the GPU
  (`LAB_ROUTES_DEBUG`, a define the host passed, since removed): colouring anew left out, Stage 169's picture; the batch
  taken or the history not moved by the change, the same 14 pixels: the history kept was the fault, not its colouring.
  Now the record's pixel holds the range (`kept_pixel`: the pixel and 4,194,304 times the range, exact in a float): a
  change of range traces the beam again, on the GPU as on the CPU. The picture: Stage 169's at every moment.
- **A pixel still taking its corrections is left to its rule.** A colour that changes at every frame while the pixels
  take their corrections (`LAB_ROUTES_FLICKER`, every fourth pixel of the body, 60 frames; the eye metric to a history
  begun under the last colour, worst and mean):

  | Rule | the flask at rest | the steaming bath |
  |---|---|---|
  | corrections as light alone | 3.53, 0.078 | 12.9, 1.99 |
  | routes, `R` set at the first change (as built first) | 5.68, 0.276 | 6.89, 1.63 |
  | routes, `R` moved with `C` at each batch | 8.53, 0.415 | 10.1, 2.51 |
  | **routes for a pixel that has its points only, the beam's own part as its fine reading moves** | **5.81, 0.070** | **10.4, 1.19** |

- **What lies in a vessel changing on rows its corrections met** (a level falling under a condenser's pixels whose
  corrections go down into the flask): the routes keep the rows their corrections met what lies in bodies on, and are
  coloured anew only where it changed on other rows (a row and a quarter of their spread between, as a beam's), once.
- **The beam's own part of the history** (`d - C`: its reading between its bands less its fixed estimate) moves as that
  difference does, read finely (`route_measure`: 64 bands) at the last batch and now, not by the estimate's light.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 170.1 | The study again, the branch pooled with the rest: the form (§2) | done |
| 170.2 | The record; `route_add`; `C` | done |
| 170.3 | `route_colour`; the change measured from `R`; the history kept | done |
| 170.4 | O33 and its self-test (`test_routes.cpp`) | done |
| 170.5 | The pass on the GPU: O4; a pixel still taking its corrections left to its rule (§4) | done |
| 170.6 | The frames' cost | (below) |

## Verified

- **O33** (`test_routes.cpp`), the flask at rest and the steaming bath, the largest liquid eight times as dark and an
  eighth (CPU, every fourth pixel of its body):

  | Bench | Rays the frame after (routes / light alone) | The most from a history begun under it (routes / light alone) |
  |---|---|---|
  | flask at rest, x8 | 456 / 1,414 | 3.0 / 3.0 |
  | flask at rest, x1/8 | 456 / 767 | 3.0 / 3.0 |
  | the bath, x8 | 196 / 3,026 | 3.6 / **11.2** |
  | the bath, x1/8 | 220 / 1,439 | 3.5 / 3.5 |

  (The routes' rays are those of pixels still taking their corrections; none of the pixels that had their points
  follows one.)

  With its tag moved and no colour, every pixel is what it was (to 1e-9). The self-test: the liquid's and its glass's
  index 1.15 times, only the colour tag moved: 4 pixels visibly apart (28.7).
- `test_kept.cpp` (Stage 33's and 169's, the routes off), `test_recolour.cpp`.

## Open

- **A pixel past three routes** (a rim, the bath's tubes) keeps those corrections' light as it was.
- **Phase 3** (Stage 171): a history starts again only where geometry changed; `plain`, Stage 137's hold and T-GPU-4's
  throttle retired where this reaches.
