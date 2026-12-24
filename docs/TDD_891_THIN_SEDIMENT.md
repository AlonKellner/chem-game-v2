# TDD 891: a thin sediment covers its floor by its depth (Stage 891)

GAME_SPEC §12 (the optical pass: what a ray takes for a sediment, Stages 30, 473, 490). The inbox's question 419 (A,
2026-12-23, on the user's behalf): Stage 720's own new rows (fizz 2's flask, freezing_point 3's bath, freezing_ideal 2's
bath) are not recorded but mended in the next stage, this one; then the inbox's questions 569 and 574 on the tests of
what is seen that it moved.

## 1. What was wrong

- **An opaque sediment covered its whole floor at its first grain.** A ray took a vessel's sediment (lie 19 = 1) as
  everything under its flat section's level, all across: a precipitate's first grains, a few grains deep,
  covered the floor as a slab of it would, and a sediment all in its pile (a tip's cone) left a flat section of no
  depth that did the same. fizz 2's flask (malachite tipped in, by 34.8, 13 tiles) was the walk's row.
- **A solid of no index known made a seen-through bed opaque at once.** Stage 490's bed of grains (crushed ice in its
  meltwater, all but vanishing) is seen through only where every grain's index is known; salt (`sodium_chloride`)
  has none in `data/grains.json`, so the first grain of salt tipped onto the ice bath made the whole bath's bed an
  opaque sediment in one frame: freezing_point 3's bath (by 5.5, 37 tiles) and freezing_ideal 2's (by 5.5, 10 tiles
  each lab). Not the sediment's level plane as first thought (TDD 720's Open): traced by the bed's numbers, frame by
  frame, as the salt came.

## 2. The rule

- **A thin sediment covers its floor by its depth** (`optics_scene.cpp`, after lie 19). An opaque sediment lying level
  over its floor covers the share of it its grains' shadows do over its flat section's depth h: 1 − e^−(φ S/V h),
  S/V its grains' shadows over their volume (1.5/D for one size), φ its packing (as Stage 490's bed). Past BED_OPAQUE
  (e^−16) it covers all, as before, bit for bit (lie 19 = 1). Under it, lie 19 = 1 + COVER_SPAN × the share left open
  (COVER_SPAN 0.49, the share to a 1024th: a growing film retraced by steps, not at every frame); 2 stays a block's.
  Its grains must be all known (sizes and counts), else it covers all as before.
- **Where open** (`covers`, the same in the pass, `optics_pixel.glsl`, and the CPU truth, `optics_trace.cpp`): the
  floor is cut in COVER_CELL_CM (20 µm) cells on its level plane, each covered or not by a hash (coat_hash, seed 891)
  against the open share: a ray in an open cell is in the liquid, not the sediment, and the sediment's level plane
  there is no surface. A pile (its cone) is as before: opaque where it is.
- **A solid of no index known in a seen-through bed** is its own share of opaque grains: each its shadow, turned aside
  whole (t = 1 in `mie::grain_transport`'s place), not the whole bed opaque. A bed of such grains alone is opaque as
  before (it needs one grain of an index known to be seen through at all).

## 3. Tests

`native/tests/game/test_thin_sediment.cpp`:

- "thin sediment: a precipitate's first grains cover a share of its floor by their depth, a thick one all of it as
  before (Stage 891)": barium sulfate of 1 µm grains in a beaker: 1 g lies covering all (lie 19 = 1, bit for bit), a
  hundredth of it covers 84.6 % (1.0756), no solid 0.
- "thin sediment: salt tipped onto crushed ice leaves the ice a bed seen through, salt's grains its share of opaque ones
  (Stage 891)": freezing_point's bench, the salt tipped onto its bath: no frame of 40 after with the bath's bed opaque. Left
  to Stage 1208 with the index rule (§4.1).

Tests it moved (the inbox's questions 569 and 574, on the user's behalf):

| Test | Was | Now | Why |
|---|---|---|---|
| `test_vortex.cpp` :308 | `lie[19] == 1.0` ("its powder a sediment") | `lie[19] >= 1.0`, and the share it covers beside its cone printed as known wrong | its 3 g of CuO all in its cone: the floor beside it bare; the lying solve's ~0.1 µm flat residue covers 0.68 % of it (`data/simplifications.json`, `sediment_flat_residue`); q569: no limit set from the number |
| `test_a11y_colour.cpp` :196, D29's self-test | the reader aimed aside on fizz | on redox_titration (its permanganate) | fizz's flask is pale once its floor beside the malachite's cone is drawn bare, as pale as what is beside it: aimed aside reads alike (q569 A's half) |
| `data/plays/keyboard_colour.json` | the malachite tipped in, then listened | the balloon put on by the keyboard and let go, as the tutorial's step 2 asks, then listened | the tutorial stands its clock until the balloon is on: the lab never ran, the malachite never dissolved, and the flask's "blue" was the zero-depth layer of malachite over its whole floor (Watch measured it on main). With the clock free the copper dissolves and the flask is not white: :296 holds as it was (q574) |

| `test_a11y_colour.cpp` :294, "said as it is now" | the last colour said during the play | listened on after it, at most 12 s (Stage 922's MOVING_EVERY_S, SETTLED_S and a second), until the reader has settled and said what it reads; the check as it was | the clock runs now: the reader settles first on the clear acid, then on the copper's colour; Stage 922 (merged: its colour told as it settles, a panel never read) tells it again a little after the play's end |

Stage 922 (Screen's, signed, inbox request 589) is merged here: this stage lands after it.

## 4. The walk

On GitHub's runners (`make smooth-check`), fizz, freezing_point, freezing_ideal, heating_curve, quota, yield and alum,
on 891 with Stage 720 merged, against Stage 720 alone on the same base: fizz 2's flask row gone (fizz: no row stands);
every other row the two walks share is Stage 720's or main's (the same in both). freezing_point 3 and freezing_ideal 2's
bath rows were mended by the index rule (§2), but it is left to Stage 1208 (§4.1).

### 4.1 freezing_point 11's bath, and what floats (request 610 rejected; questions 1067 B and 1135 B)

The bed seen through (the index rule, §2) showed freezing_point 11's bath by 13.4, 8 tiles (not on Stage 720's walk nor
main's): the brine comes to bear the ice and it rises off its floor (Stage 650). Traced on the runners frame by frame (an
env-guarded probe, not landed), the drawing of what floats went at once in four ways, each mended in turn on this branch:
the last of a heap on its floor (eased by t³ / (t³ + (1 − t)³), by a drawn lift of its own, `Item::shown`, since the lab
reads its own lift for the floor's heat, Stage 766); its share a lab command, many a frame; a guided wait's checks, 37 a
frame (`Lab::glance`); and made again while what floats touched its floor a moment. heating_curve 12 went. The bath stood
the same under every form: it went with the index rule turned off. With the rule, the bath's crushed ice is a bed seen
through, but what floats is drawn opaque white (Stage 645): each picture of a smooth rise turns ice from seen through to
white.

The inbox (question 1135, B) chose to land this stage without the index rule. Without it the drawn lift added rows of its
own that main lacks (freezing_point 11's bath by 9.1 and solution by 9.2, freezing_ideal 8's bath by 10.6: a floating
heap's cone over its waterline gone in one picture, as it stops being drawn at its surface), and one more mend (a heap
that would reach under its floor standing on it) added two (freezing_point 14). So the drawn lift goes with the index rule
and its test to Stage 1208, which draws what floats in its bed's own haze, closes freezing_point 3, freezing_ideal 2 and
the bath with none recorded, and holds question 419's promise. What floats is drawn here as on main.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 891.1 | lie 19's open share in the scene; `covers` in the pass and the truth | done |
| 891.2 | fizz 2 walked: its flask row gone | done |
| 891.3 | the freezing rows traced to salt's missing index; the index rule (left to Stage 1208, §4.2) | done |
| 891.4 | the tests it moved, as the inbox answered (q569, q574) | done |
| 891.5 | :294 with Stage 922 merged, listened on | done |
| 891.6 | freezing_point 11's bath traced: the drawn lift's four mends, then the index rule (§4.1) | done |
| 891.7 | the index rule and the drawn lift left to Stage 1208 (questions 1135 B) | done |
| 891.8 | the walks on the final commit; asked (request 1219), signed by the user; land | done |

## Open

- The lying solve's flat residue under a cone (`sediment_flat_residue`): a sediment all in its pile should leave its
  floor beside it wholly bare.
- Salt's grains' own index (`sodium_chloride`, halite 1.544) is not in `data/grains.json`: with it, salt on ice would be
  seen through as the ice is. A data stage with its source.
