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

- **The record** (`KEPT_RECORD`: after the pixel's one beam, 50 vec4s; `KEPT_VECS` 92, `CG_OPTICS_KEPT_VECS`): a head of
  eight (1 kept, -1 spoiled until the history starts again, 0 never begun; the routes; the corrections; the wall's tag),
  `C` (what of the history `d` the corrections are, linear sRGB; its w the colours of the bodies their reflections met
  when last coloured), `R` (what the routes came to under the colours they were last coloured with; w whether it
  holds), the corrections by node and the wall the beam put under them by node (eight nodes of the spectral place, by
  the hat), and the rows the corrections met what lies in bodies on (with the content's tag then and the bodies their
  reflections met, a mask); then three routes of fourteen vec4s: the route's key (a hash of the surfaces that turned it,
  what it met, its branch's slot and kind, its mirror's slot; each slot's body and kind), its share and wall by node,
  and its geometry's sums (each slot's pass, chord, where; its glass's take; its later branch, by its share; its mirror).
- **A correction** read with a kept beam over the whole spectrum (`route_live`), once the history has a fresh one's
  points (64), is added to its route (`route_add`), or begins one where one is free; past three, or one that met a
  grating's ways or a neighbour's rays, keeps its light as it was. `C` follows the corrections' part of each batch
  (`route_took`).
- **A change of colour** (the content key moved, the beam held): the routes are coloured as the bodies are now
  (`route_colour`: over the fixed estimate's 8 bands, each route's light by its share and wall at the band's place,
  `ray_shade` of its pooled geometry, less the beam's `beam_shade` under the wall it put there), and `C` moves by that
  less `R`. **Only the change**: the routes are another sum of the same corrections than `C`, near it as the samples
  allow, so the change is coloured by them and the rest is `C` as it is: where nothing changed nothing moves. The
  history keeps its points and frames; its beam's own part (`d - C`) is carried by the fixed estimate's light, as a
  plain pixel's history is (Stage 33).
- **Only a settled pixel** is coloured so: `R` is coloured at the batch that leaves the pixel with its points (its
  points and frames, and its noise no call for more) and at each change (`route_measure`, one place in `step_pixel`
  after the batch: a pixel coloured anew takes no batch that frame), and forgotten at any other batch (and where the
  drift rule or the plain rule carried `C` as light). A pixel still taking its corrections follows the rule it had.
- **What a reflection meets of other bodies** (§4): a reflection's walk keeps as light what it meets past the body that
  turned it; the bodies on another layer it meets, and (a later branch) the turning body again past its first meeting,
  are kept as a mask (`RayMet::bmask`, a bit a body, the 24th shared by every body from it on), with their colours'
  signature when traced (`bodies_sig`: their colour tags). A kept beam whose mask's signature changed is traced again
  (`beam_means`), and routes whose mask's did are not coloured anew (`route_ready`: the pixel takes its rule). So a
  bending body's shape tag no longer holds the colour tags of what stands behind it (Stage 133's, `optics_scene.cpp`'s
  lie 29): a change of a tube's colour retraces only the bath's pixels whose reflections met it.
- **Hosts**: `OpticsFrames::routes(false)` keeps corrections as light alone (the picture with beams kept and none is the
  same only so: O12's and Stage 169's tests); `followed`, `traced` (traced again or guarded) and `settled`, a pixel's;
  `OPTICS_ROUTE_HOOK` prints a pixel's colouring (`LAB_ROUTES_PIXEL=x,y`, `LAB_ROUTES_TALLY`).

## 4. What was found on the way

- **The view's range was lost in single precision** (the GPU's infrared O4: 14 pixels visibly off, 51 at worst, on the
  condenser's edge). A record is for the pixel's shape key, and the long-wave view adds 0.41 to it; on the GPU the key
  is a float sum of large tags and 0.41 is lost in its rounding, so a beam traced in the visible was read in the
  long-wave view. Before, such a pixel's estimate moved far and its history started again (the drift rule); kept as
  routes, it carried the visible history into the long-wave. Bisected on the GPU (a define the host passed, since
  removed). Now the record's pixel holds the range (`kept_pixel`: the pixel and 4,194,304 times the range, exact in a
  float): a change of range traces the beam again, on the GPU as on the CPU.
- **A pixel still taking its corrections is left to its rule.** A colour that changes at every frame while the pixels
  take their corrections (`LAB_ROUTES_FLICKER`, every fourth pixel of the body, 60 frames; the eye metric to a history
  begun under the last colour, worst and mean):

  | Rule | the flask at rest | the steaming bath |
  |---|---|---|
  | corrections as light alone | 3.53, 0.078 | 12.9, 1.99 |
  | routes, `R` set at the first change (as built first) | 5.68, 0.276 | 6.89, 1.63 |
  | routes, `R` moved with `C` at each batch | 8.53, 0.415 | 10.1, 2.51 |
  | **routes for a settled pixel only** | **5.81, 0.070** | **10.4, 1.19** |

- **What lies in a vessel changing on rows its corrections met** (a level falling under a condenser's pixels whose
  corrections go down into the flask): the routes keep the rows their corrections met what lies in bodies on, and are
  coloured anew only where it changed on other rows (a row and a quarter of their spread between, as a beam's), once.
- **The first surface's mirror meeting its own body.** Held to the body's colours (the mask, first built), the stir
  traced 226 more beams a frame and 8% more rays than main (`LAB_RECOLOUR_FRAMES`); left as light, as Stage 169 measured
  it (it meets the room), the cost play is main's to the ray.
- **A test case's own mistake**: O33 first chose the pixels that followed no ray in a frame with nothing changed; under
  the budget an unsettled pixel has no batch in some frames (a quarter of the bath's chosen pixels had 24 to 123 points).
  It now asks the pixel's state (`OpticsFrames::settled`). (And a `CHECK_MESSAGE` that called the check again in its
  message logged from inside doctest's reporter, which deadlocked it.)

## 5. What the plays spend (CPU, `LAB_RECOLOUR_FRAMES`, every 8th pixel, a frame's rays scaled to the screen)

Stage 170 against main (7468f7f0f), and with the routes off (`LAB_RECOLOUR_ROUTES_OFF`): **the same rays, mark by mark**
(the cost play to the ray; Le Chatelier's tubes within 1 to 4%: the bath's reflections of the tubes now retrace only the
pixels that met them). Where the plays change colours, the pixels are not settled:

- **The stir and the fast stir**: the vortex moves its pixels' rays (their geometry), and its liquid's colour changes at
  every other frame; few pixels have their points between.
- **The steaming bath** (Le Chatelier's tubes, settled: 899 histories started again a frame of 5,126 read): its liquid's
  surface row (`FORM` z, from its condensed volume) creeps some 5e-5 of a row a frame as the water warms, and the tubes'
  as their contents move; the level the rays meet stands. The content tag holds the row, so a kept beam whose rays pass
  it (a row and a quarter of their spread about it) is traced again and its history starts again (Stage 77's rule):
  22,900 of the play's key changes, against 105 settled pixels refused for colour. That is geometry by its tag, not
  colour: Phase 3's ground (Stage 171).

## 6. On main with Stage 171 (2026-12-04)

CPU, the same count (`LAB_RECOLOUR_FRAMES`), the routes on and off: within 4% at every mark (stir 9,989 and 10,136;
the tubes settled 6,038 and 6,068; whole 54,441 and 56,857; close 165,380 and 161,471; the titration 361 both).

GPU (`make pass-cost` with `LAB_SHOT_PARITY=1`, a shot at the tubes' whole view; two rounds, main at 10cc741a0 and
Stage 170 alternating, each started at a load under 24), ms a frame and O4's visible pixels at the whole view:

| Run | settled | zoom | close | whole | set down | restart | O4 whole, visible |
|---|---|---|---|---|---|---|---|
| main, 1 | 11.6 | 6.8 | 171 | 27.8 | 24.8 | 80.9 | 4 |
| 170, 1 | 11.1 | 2.7 | 181 | 2.7 | 26.0 | 84.4 | 87 |
| main, 2 | 11.9 | 2.6 | 157 | 2.6 | 26.3 | 80.7 | 36 |
| 170, 2 | 11.1 | 2.5 | 177 | 2.5 | 27.0 | 84.1 | 221 |

**The whole view's 3 ms is not the routes'**: main falls into it too (its second round). It is the view still
moving: a view moves until `Ui::VIEW_QUIET_MS` (120 ms of the clock) after its last change, and while it moves its
pixels are carried from the anchor and nothing is traced (Stage 42), some 2 ms a frame. The mark's 60 frames follow the
last notch of the zoom at once, so most of them are a moving view's (a frame-by-frame run, `LAB_PLAY_SERIES=1`, main:
54 frames of 2 to 3 ms, then the view at rest, 16, 64, 48, 33 and 32 ms), and its shot is taken five frames after the
view came to rest, before its pixels settled: what O4 counted. Whether a run's mark is mostly a moving view's is the
frames' own (a stall in them brings the rest sooner). The close-up's mark the same: its first 65 frames are 2 ms. The
play to be made to wait for the view's rest before these marks (Stage 187).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 170.1 | The study again, the branch pooled with the rest: the form (§2) | done |
| 170.2 | The record; `route_add`; `C` | done |
| 170.3 | `route_colour`; the change measured from `R`; the history kept | done |
| 170.4 | O33 and its self-test (`test_routes.cpp`) | done |
| 170.5 | The pass on the GPU: O4; a settled pixel only (§4) | done |
| 170.6 | What reflections meet of other bodies, a mask; the colours out of the shape tag | done |
| 170.7 | The frames' cost (§5; the GPU below) | done |

## Verified

- **O33** (`test_routes.cpp`, two ctest entries, a bench each), the flask at rest and the steaming bath, the largest
  liquid eight times as dark and an eighth (CPU, every fourth pixel of its body): of the settled pixels none follows a
  ray or starts again; none visibly apart from a history begun under the new colour.

  | Bench | Settled (guarded) | Rays the frame after (routes / light alone) | The most from a history begun under it (routes / light alone) |
  |---|---|---|---|
  | flask at rest, x8 | 258 (0) | 481 / 2,626 | 2.7 / 3.6 |
  | flask at rest, x1/8 | 258 (0) | 456 / 1,486 | 2.8 / 2.8 |
  | the bath, x8 | 72 (39) | 2,142 / 3,026 | 11.2 / 11.2 (a guarded pixel, started again) |
  | the bath, x1/8 | 72 (39) | 1,063 / 1,410 | 3.5 / 3.5 |

  (The routes' rays are those of pixels still taking their corrections, and the guarded.) With its tag moved and no
  colour, every pixel is what it was (to 1e-9). The self-test: the liquid's and its glass's index 1.15 times, only the
  colour tag moved: 4 pixels visibly apart (14.1).
- `test_kept.cpp` (Stage 33's and 169's, the routes off), `test_recolour.cpp`, the optics entries (`layers`, `rays`,
  `reflection`, `optics`, `bent`, `cost`, …).
- GPU (M3 Pro, `make screenshots`): O4 Stage 169's at every one of its 15 moments (the same pixels visibly off as
  main's). `make pass-cost`, windowed, main (7468f7f0f) against Stage 170 back to back, two rounds each (a frame's
  mean, ms; the machine shared, its load 13 to 107):

  | Mark | main | Stage 170 |
  |---|---|---|
  | cost play: settled | 5.3, 6.7 | 5.0, 5.3 |
  | pour | 12.0, 12.1 | 12.0, 12.2 |
  | stir | 29.5, 29.2 | 30.7, 30.8 |
  | fast | 12.6, 12.6 | 13.4, 13.4 |
  | restart | 13.5, 13.2 | 14.1, 14.2 |
  | tubes: settled | 33.9, 33.9 | 34.5, 36.0 |
  | close | 98.4, 110.7 | 101.4, 103.7 |
  | set down | 38.2, 37.0 | 41.1, 43.3 |
  | restart | 43.0, 43.4 | 49.2, 48.5 |

  The same rays (§5); what the routes add to a pixel that takes its corrections (`route_add`, the mask) costs some 1 ms
  in the stir and 3 to 6 ms where the bath's histories start again.

## Open

- **The plays gain nothing** (§5, §6): on main with Stage 171's grain, the routes are within 4% of the pass without
  them on the CPU and within a millisecond on the GPU at every mark; the whole view's 3 ms was a moving view timed, main's too.
  Their colour changes fall on pixels still taking their corrections.
- **A pixel past three routes** (a rim, the bath's tubes) keeps those corrections' light as it was.
- **A body from the 24th on** shares one bit of the mask: a colour change of any of them retraces what met one.
- **Phase 3** (Stage 171): a history starts again only where geometry changed; `plain`, Stage 137's hold and T-GPU-4's
  throttle retired where this reaches.
