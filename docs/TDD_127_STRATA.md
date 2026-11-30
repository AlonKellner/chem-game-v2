# TDD 127: A vessel's liquids, each its own medium (Stage 127)

GAME_SPEC §12.3, "A vessel's liquids, each its own medium"; §18, O32. The user, at Stage 99's sign-off (2026-11-30):
"Please document the mercury thing and implement the mirror version on a later stage, but soon."

## What was wrong

Stage 99 made liquids that do not mix stand as layers (§6). The picture did not follow: a vessel's liquid bent
light by **one** index, the mean of its liquids' by volume (`optics_scene.cpp`), and its layers differed only in
what they absorb, by height (the bands of Stage 47). With mercury in the mean the whole liquid was a grey
half-metal and the beaker was black from its brim down; Stage 99 left a liquid metal lying under another liquid out
of the mean and drew its layer by its extinction, `4πk/λ`: a level dark band, nothing mirrored in it
(`docs/TDD_99_LIQUIDS.md`, Open). Oil over water bent as one liquid between the two.

## Design

- **Strata.** The column's layers that mix with the one under them are one liquid to a ray. Where a layer meets the
  liquid under it at a boundary of liquids that do not mix, a new stratum begins: the column's own word
  (`strata.cpp`'s `apart`, now `chem::liquids_apart`), carried by the layer's view (`LayerView::apart`,
  `lab_views.cpp`), not a threshold on the indices: a gradient of one liquid stays one medium (its index is not
  resolved by height: Open), and the quantity `liquids` (Stage 99) counts by the same flag.
- **A stratum's index** is its own liquids' mean by volume, in the set of its lowest band (its index row and its
  k row; in the long-wave water's, a metal's its reddest measured, as a body's own). A liquid under a thousandth of
  the stratum is dissolved in it and not weighed (the water over mercury holds five parts in 10⁹ of it: weighed, its
  k made the water a "metal" with a dielectric's reflectance). A stratum half a liquid metal or more is the metal.
- **Where they are**: the shapes' head has two more vec4s a body (`SHAPE_BLOCK` 12): how many strata and the levels
  where they meet (cm along the room's up, as the liquid's top: the bands' own levels, so a boundary is where its
  band ends, at any turn), and each stratum's set.
- **The truth's tracer** (`optics_trace.cpp`) already gave a tube's slugs their own media (Stage 96: `Slug`, medium
  `SLUG + j`). A vessel's strata are slugs of an `Inside` with no tube: `medium_at` names the stratum that holds a
  place, `inside_crossings` adds each boundary's plane (kinds 4 and on), and the tracer itself is unchanged: it
  bends, loses to Fresnel, turns back whole, or mirrors by the two media it finds, as at any surface.
- **The pass's tracer** (`optics_pixel.glsl`): a ray's medium in the liquid stays `2`; its index and k are asked
  where they are needed (`liquid_media(block, place, nm, ...)`: the stratum's at that place, or the body's own as
  given where it has no strata), on each side of a surface; `inside_crossing` adds the boundaries (kinds 4 to 6:
  `inside_between`, the liquid on both sides). No register more in the loop, one read of the head for a body with
  no strata. `trace_one` takes the wavelength.
- **What is taken on the way** is unchanged: one chord of the liquid a ray, coloured by the band at the place the
  pixel looks (§20). A ray never goes into a metal, so a mercury band's own extinction takes nothing of a traced
  ray; it stays in the band for the flat reading (refraction off).
- **A pixel's history**: the strata's indices in the shape tag, their boundaries in the content tag; a boundary
  that moved stands its rows again between where it was and where it is.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 127.1 | Spec (§12.3, O32); the layer's `apart` from the column; the truth's tracer | Done |
| 127.2 | The scene's strata, the reference, the pass's tracer; O32, O9, O15 on three liquids, upright and tipped | Done |
| 127.3 | The picture on the GPU (the experiment `oil_and_water`); the shares to a thousandth; the pass's cost | Done |
| 127.4 | Documents, the commit gate and the pre-land, the user's sign-off (2026-11-30: "Approved, merge and proceed") | Done |

## Measured

- A ray 45 degrees down a beaker of dodecane over water over mercury (40, 60 and 70 mL), in the plane through its
  axis: through the wall, down through both liquids, turned back by the mercury and out by the far wall, it passes
  the closed form's product (Fresnel at each of the ten surfaces by the media on its two sides, the mercury's
  reflectance from water, 0.73 against 0.78 from air) to 1e-9 in the truth's tracer and 1e-5 in the pass's, its
  chord in each liquid Snell's.
- Straight in: each stratum's chord a distance from the axis is Bouguer's with its own index (1e-5), in the pass
  and in the truth; at the mercury's height a ray is turned back at the glass by glass against mercury and never in
  the liquid. With the layers not said to stand apart (one mean index) the chords are off by 10⁻³ cm and more.
- O9 and O15 hold over the beaker upright and tipped a fifth of a radian. What its pixels settle on is the truth's
  rays' within 5.8 on the eye metric (33 pixels across each liquid and down its middle through every boundary); the
  mercury's band shows 0.51 where the water over it shows 0.71, neutral; Stage 99 drew it under a twentieth of the
  water's.
- The experiment `oil_and_water`, played: two of its layers say they meet the liquid under them at a boundary, its
  beaker is three strata, and left to stand 600 frames its shape's tag changes 0 times (96 times in 1200 before
  the shares were taken to a thousandth), its contents' once.
- On the GPU (the experiment played by `make pass-cost`): clear oil with its own lens over the blue solution over a
  silver mirror in the beaker's rounded foot; smooth 20 s after the mercury is in.

- **The pass's cost on the GPU** (`make pass-cost`, the play `data/plays/cost.json`, this branch against main's
  renderer in a worktree beside it, back to back: five runs of main's, four of this; ms a frame, the mean and the
  runs' range): pour 9.94 (9.84 to 10.10) against 10.02 (9.82 to 10.23); rest 10.17 against 10.23; stir 15.27 (14.77
  to 15.58) against 14.84 (14.31 to 15.22); fast 14.17 against 14.21; infrared 9.01 (8.84 to 9.17) against 9.16 (9.05
  to 9.34). Nothing outside either tree's own spread. (The settled and carried frames are 7.0 or 8.3 ms in either
  tree, run by run: the display's 120 a second taking hold in some windows; no measure of the pass.) A body with no
  strata pays one read of the shapes' head a surface.

## Found

- **A vessel of two liquids was never read to the end** (there since Stage 78's mean index, shown by Stage 99's
  oil over water). The mean index weighed each liquid by its volume as it came; the volumes drift in their last
  digits at every step, the mean moved by a float's last digit (1.2·10⁻⁷) every dozen frames, and the index is of the
  body's shape tag: every pixel of the vessel began again each time, and the liquid stayed grainy. Each liquid's
  share is now taken to a thousandth (`index_share`): the mean moves when a share crosses a thousandth, a step of
  10⁻⁴ in the index that no eye sees.
- **A trace of a metal made its liquid a "metal".** The water over mercury holds five parts in 10⁹ of it: weighed
  in the stratum's mean, its k was not nought and every ray was turned back at the water by a dielectric's
  reflectance, the rest "absorbed". A liquid under a thousandth of its stratum is dissolved in it and not weighed.
- **The first window after the shader changes outlasts `make pass-cost`'s limit**: Metal compiled the pass in about
  140 s of the window's 150, and the run ended with no picture; run again, it has the compiled pass and takes 30 s.
- A test read the shapes' head by its size as a number (40 a body): it reads `SHAPE_BLOCK` now.

## Open

- **A gradient's index by height.** A stratum of several layers (a salt's gradient, ethanol laid on water until it
  has diffused) bends by its mean index: no line shows where ethanol lies on water, and no mirage in a gradient.
  Each layer its own medium would cost a ray a surface a layer (a column has up to 133).
- **What is taken by each stratum.** A ray's chord is its way in every clear stratum, coloured by the band where the
  pixel looks: a ray that goes down from the oil into a blue solution and back shows the oil's colour for all of it.
- **A boundary is flat**: no meniscus (mercury's top under water is convex, and it does not wet the glass: a film
  of water lies between it and the wall in a real beaker).
- **The view is level**: a ray straight in never meets a level boundary in an upright cylinder, so the mercury's
  top is seen only where the glass bends rays down (a flask's shoulder, a tipped vessel); what shows of the mercury
  is its side through the glass.
- **Four strata a vessel**; a split vessel's are its left's; a tube's liquids still bend by one index (Stage 102).
