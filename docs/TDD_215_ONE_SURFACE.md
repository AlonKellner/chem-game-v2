# TDD 215: One surface from a drop to a level (Stage 215)

The roadmap's T-LIQ track, T-LIQ-9 (R-LIQ-10). **No behaviour changes in the lab**: the lab reads a level surface
(`contents::lying` with no surface `Liquid`), so its law, its steps and every digest are as they were. What changes is
the picture: the shape of a liquid's surface in an upright vessel, at every amount. And a vessel is added: the
round-bottomed flask (ISO 1773, 250 mL), the user's test of it.

## The request

The user, 2026-12-05: "as if the pooling actually reach the vessel edges and just continues as a real liquid would
... I don't really want to switch from one effect to another, but I want both effects to compromise together without
a real transition"; "This does not mean it must be fully realistic, but we should make some effort at a reasonable
approximation. A good test for this would be a spherical vessel". Then: "Yes, add a round-bottomed flask for the test".

## What was found

- Stage 165 drew a little liquid on a level floor as a pool (a pancake of a puddle's thickness, at the floor's middle)
  and went over to the level surface with its meniscus by a share of each as the volume doubled (`to_wall`, a
  smoothstep): two shapes and a blend between them. Stage 172 drew a little liquid on any other glass (a round
  bottom, a turned vessel) as a gathered pool, going over to the level surface as that came to a puddle's depth.
- **Laplace's middle can fall as the liquid grows.** A foot sliding up a beaker's floor corner (a fillet of 4.2 mm on
  the 50 mL beaker) meets glass ever steeper; water's edge there climbs faster than the liquid comes, and the volume
  under the shape falls along the path from 1.06 to 0.26 mL (the prototype, `r215/proto.py`). A real liquid there
  is unstable: it wicks up the corner at once.
- **A circle's arc holds less than the true edge** (Stage 165's approximation): at an inclination of 90° the true
  profile's area is `l² sin ψ`, the arc's 0.43 `l²`. Holding the middle with Laplace's width (not the arc's own for its
  height) keeps the volume monotone in every case tried (the prototype's sweep: none of 455 falling with the middle
  rising by half what the foot rises; with a pure running maximum, the arc's defect left dips).
- `surface::Arc::area` and `moment` lost their digits for an arc barely turned (the difference of nearly equal
  terms): a near-level edge's band came out with spikes.

## What was done

| Phase | Work | State |
|-------|------|-------|
| 215.1 | The design and its prototype (`r215/design.md`, `proto.py`, `proto2.py`): the foot's path, the angle by slope, the hold | done |
| 215.2 | `Arc::area` and `moment` stable for small turns (a series under 0.02 rad); `band` of one arc in closed form | done |
| 215.3 | The foot's path per vessel (`rims_of`) and the shape along it (`slid_of`), cached | done |
| 215.4 | The solve (bisection between the path's points, false position within), the Lying's fields, H1's check | done |
| 215.5 | Stage 165's floor pool and its blend removed (`to_wall` now Stage 172's turned vessel's alone) | done |
| 215.6 | The round-bottomed flask: data, sources, the shape, its test | done |
| 215.7 | Tests: the foot on the glass at every amount, the middle never falling, H1, H3 for the flask, a test tube and a beaker | done |
| 215.8 | Docs; the commit gate, the pre-land; the user's look | |

- **The foot's path** (`contents.cpp` `rims_of`): the vessel's inside chain from the floor's middle to the brim, walked
  in steps of a fiftieth of a millimetre or the chain's length over 3000. Each place its radius, height and the
  glass's slope through the liquid (0 a floor, 90° an upright wall). A corner (two pieces meeting at an angle) is a
  turn inserted in the path: the slope steps by half a degree at one place. Past the brim the slope turns to 0.
- **The shape along it** (`slid_of`): at each place the angle `cos θ = cos θ_dry (1 − m) + cos θ_wall m`,
  `m = sin²(clamp(β, 0, 90°))`; Laplace's edge (`surface::arc`, no wider than the place's radius) and its middle,
  the foot's height less the edge's. The middle is held: `middle_i = max(laplace_i, middle_{i−1} + ½ max(y_i −
  y_{i−1}, 0))`; where it is held the edge is what lies from the middle to the foot, its width between Laplace's
  at the stretch's two ends, no less than its height and no more than the radius. Cached per vessel and liquid (eight
  a thread).
- **What it holds** (`slid_holds`): the glass under the foot's height, the column of the foot's radius from the foot
  to the middle, and the edge's band; less a vortex hanging from the middle, no wider than the footprint (H2).
- **The solve**: the amount is found along the path by bisection over its points, then false position (Illinois)
  between two, every field between the two places' by the same share (the edge by `surface::between`).
- **The Lying** (`lying_made`'s upright branch): `sliding`; the level the middle; the foot `(0, middle)`, its reach
  the foot's radius both ways; one edge both ends; `pooled` where the edge comes down (the pass's mode 2: the liquid
  ends at its footprint), its surface the footprint's circle and its depth the middle's over the lowest point;
  climbing, the cut's area and depth as before. The pass and the shader read the fields they read (no shader change).
- **The scene** (`optics_scene.cpp`): a slid foot is drawn within the glass (its grain down, not past it), and its edge
  no wider than its footprint (a narrow vessel's cap ends at its axis).
- **A bench for the look** (`data/benches/round_flask.json`): round-bottomed flasks with 3 g of water and 30 g of
  mercury (pools on the round floor) and an empty one to fill, a test tube with 1 g of water (a cap up its wall), a
  beaker of 200 g of water to pour from.
- **The round-bottomed flask** (`data/glassware.json` `round_flask`, `glassware.cpp`): DURAN's 250 mL narrow neck with
  a beaded rim (DIN ISO 1773; DWK article 21721360): a sphere 85 mm across, standing on its lowest point; a neck
  34 mm across; 144 mm high; the wall ISO 1773's least at 250 mL, 0.9 mm. The inside a sphere a wall smaller about
  the same centre up to the neck, then the neck straight; the outside the sphere, the neck, a bead the wall's
  thickness. 300 mL to the neck's base, 352 to the top. Rated by DWK for −1 to +0.5 barg; taken to burst at +100 kPa
  (the bottle's rule). `docs/DATA_SOURCES.md`, its two rows.

## What was measured

- `surface: upright, a liquid is one shape at every amount ...` (new): sixteen upright vessels (each kind of the
  table, the round flask among them), water, mercury and a liquid that spreads, from a thousandth of the capacity to
  all of it by 3 % steps: the foot on the glass within 0.02 mm, H1 exact (to 1e-4 of the whole), the edge at least
  as wide as it is high, the middle and the foot never coming down; 5210 pools (the edge down to its foot), 6022 edges
  climbing, 3092 pools with their foot off the floor (round floors and corners).
- `surface: H3, as a round-bottomed flask or a test tube fills ...` (new): 1 % steps from 2 µL to 98 % of the
  capacity: each step moves the middle, the foot (height and reach) and the edge (height and width) by less than half
  again what a level surface's middle and its cut's half width move, and 0.01 cm, and a hundredth of the reach. The
  most against the bound's first part: the round flask 0.73 to 0.78, the test tube 0.64, the beaker 0.62 to 0.84.
  (The flask's shoulder narrows by 0.35 cm in a step near the neck where the level rises 0.19: the cut's own.)
- `surface optics: the round-bottomed flask's bench ...` (new): the water's and the mercury's flasks pools (the pass's
  mode 2), O9 over each (every second pixel) as the truth; the tube's a cap no wider than its footprint, every ray
  landing where the truth's does through as much liquid (to 1e-6), 11 of 675 by another route (Open).
- The beaker's meniscus as Stage 165 measured it: 3.86 mm up its wall, its level under a level surface's by what the
  edge holds (unchanged). O9 (the pass's rays through the meniscus against the truth's): the foot now on the glass,
  one ray of 600 leaves the edge almost along it and lands 2223 px away, 1.7e-3 px apart: the bound is now 1e-5 of
  the way a ray goes, never under 1e-3 (both tracers in float64, the same route; moving the foot by 1e-4 of its
  reach moves that ray's difference from 1.7e-3 to 3.5e-3: it is the landing's distance, not a difference of shape).

## Open

- **Upright and turned meet with a step** (closed by Stage 226, `docs/TDD_226_ONE_SHAPE_TURNED.md`: one shape at any turn). A vessel turned keeps Stage 172's gathered pool; at no turn the shape is
  this stage's. Measured (a scratch case, not kept: upright against turned by 1 mrad either way, at 1e-4 to 0.6 of
  the capacity), the most each moves:

  | Vessel | Water: middle, reach | Mercury: middle, reach |
  |---|---|---|
  | round flask 250 | 0.018 cm, 0.15 cm (211 mL) | 0.083 cm, 0.48 cm (3.5 mL) |
  | test tube 18 | 0.060 cm, 0.12 cm (0.18 mL) | 0.25 cm, 0.05 cm (2 µL) |
  | beaker 250 | 0.053 cm, 0.26 cm (3.3 mL) | 0.044 cm, 0.33 cm (9.9 mL) |
  | conical flask 250 | 0.013 cm, 0.12 cm (105 mL) | 0.057 cm, 0.43 cm (10.5 mL) |

  Seen as a vessel is first picked up and tipped: a step of up to half a centimetre in a little liquid's footprint.
  The way on: the foot's slide along the glass with two feet, one each side of a turned vessel's cut (a later stage).
- **A test tube's meniscus: a few rays by another route.** Through a gram of water in the 18 mL tube (a cap up its wall
  to its axis), 16 rays of 1350 (O9's sample) go through other surfaces by the pass than by the truth, all at the
  edge's height: the same landing, the same chords and what passes to 1e-8, so the route's count of the surfaces met
  differs (a crossing of no length where a ray touches the edge, counted by one tracer). Drawing the foot 10 µm
  inside the glass cleared it there and made 35 of 3480 stray in the siphon's beakers (`tubing.8`); not done. The
  route marks could not be told apart from their hash. Likely as old as Stage 165's caps (a straight tube's foot was
  on its glass then too); not measured on main.
- **O4 on the GPU fails on main, and a little more here.** `make screenshots` on main (11726477, `LAB_O4_PRINT=1`):
  visible pixels in 3_pour_panel (8), 14_held (5), 4_boiling (1), 4_infrared (1), 7_chosen (1). On this branch the
  same, and in the boiling beaker's meniscus rows 6_monitor_editor 2 to 4 and 4_boiling 3 to 5 (two runs). Each
  of those pixels' frames on the CPU in double precision show the colours the GPU's do (691, 628: the truth 0.634
  0.647 0.629, the frames in double 0.702 0.652 0.514, the GPU 0.610 0.527 0.565): the settled estimate of a pixel
  whose rays split between the edge and the glass, not precision. The edge's foot on the glass (above) moved which
  pixels those are; not fixed here.
- **A cork ring.** The flask stands on its lowest point on the bench (it would roll; a real one sits in a cork ring or
  a clamp).
- **The held middle is an approximation of an instability**: a real liquid jumps up a corner it wets; here it rises
  over the corner's height smoothly.
