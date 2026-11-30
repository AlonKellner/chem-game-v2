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
| 127.3 | The picture on the GPU (the experiment `oil_and_water`), the pass's cost, O4 | |
| 127.4 | Documents, the commit gate and the pre-land, the user's sign-off | |

## Measured

## Found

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
