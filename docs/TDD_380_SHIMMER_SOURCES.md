# Stage 380: heat shimmer from a warm or cold vessel

GAME_SPEC §12.5 Heat shimmer ("A vessel's outside"), §20 (`heat_shimmer`); the roadmap's T-LIQ-10, R-LIQ-11. After Stage
319 (a flame's shimmer, `lab/plume.hpp`); the user's, 2026-12-09: "a NEXT stage adds vessel walls and mouths, hot plates,
cold sinking plumes", "take whatever the physics give", "source the values".

## 0. What was there

Only flames shimmered (Stage 319). Each flame's shimmer lay in its first body's vectors (vec4s 6 and 8, FLAME_CYCLE's
z, REFRACT's x and z), which a body's tags hash; 319 left them out of the tags by hand. A vessel's outside already loses
heat to the room through each ring's edge (Stage 53: convection by Churchill and Chu, radiation, through half its
glass), but none of it was drawn.

What else holds heat: an oven is held at its temperature with no outside modelled; there is no hot plate; a lamp's
bulb is a few millimetres. A mouth's outflow is Stage 369's (Liquid's: `cloud::Source::sensible_w`, `light_kg_s`), not
yet landed: its plume moves onto `lab/plume.hpp` when 369 merges main after 319.

## 1. The design

- **Sources as blocks.** The scene's header gains SOURCES_MOST (8) blocks of SOURCE_VECS (5) vec4s after its twelve:
  S_RECT (its box), S_PLUME, S_MORE (319's two vec4s), S_WHERE (a flame's first body and one more, or 0; where its plume
  begins, its eddies, its tip), S_SIDE (its layer, its sides' deficit at its wall, its layer's growth, its top's
  radius). HEADER_VECS is 52. Flames first, then vessels, as the bodies come. Nothing of a source is in a body's vectors,
  so no tag moves with its heat (319's exclusion gone).
- **A vessel's sides' layer.** A vertical wall in still air grows a laminar boundary layer; Squire's integral solution
  (Holman's form) gives delta / x = 3.93 Pr^(-1/2) (0.952 + Pr)^(1/4) Gr_x^(-1/4), its excess (1 - y / delta)^2 across it,
  x from its foot (a cold wall's from its top). A line of sight past its side at s from its glass crosses its shell's
  chord: for a layer thin against its radius r, C = (16/15) sqrt(2 r delta) delta_w (1 - s / delta)^(5/2) (the
  integral of (1 - t)^2 t^(-1/2) is 16/15), continuous with its first and second derivatives at its outer edge; over its
  glass (covered) as at its wall. Its outside is a frustum from its foot's radius to its top's (a beaker's cylinder, a
  conical flask's cone to its neck).
- **Its plume.** Its convective heat: each ring's loss over the last step (the kernel's edge to the room), times its
  convection's share at its own temperature, its sides' (Churchill and Chu) and its floor's base's (Kadambi and Drake,
  Raithby and Hollands) each over theirs and radiation's (`Lab::Impl::outside_air`). `lab/plume.hpp`'s plume on it, from
  its top as wide as its top (a virtual origin where Heskestad's radius is its top's), or a cold vessel's down from its
  floor as wide as its foot; turbulent as a flame's. The layer is handed to it over a half width past its end.
- **None where none is seen.** A vessel whose layer's steepest bend and whose plume are under `least_rad` (1e-5 rad) is
  no source: a beaker a few degrees off the room's.

## 2. Findings

- **The layer against the walls' law.** Its wall's gradient (2 k dT / delta) averaged over a wall 4 to 20 cm tall, at
  -15 to +80 K, is Churchill and Chu's laminar coefficient (`walls::into_air`) within 8.3 %, the integral solution's known
  error; held within 9 %.
- **Its plume's heat read back** from what it bends: 9.18 / 9.00 / 9.00 W of 9 at a quarter, half, three quarters of its
  reach (a beaker near boiling); 25.0 of 25; -12.0 of -12 (dry ice in acetone, sinking).
- **Too faint to show.** A beaker at +25 K giving 2.2 W, and ice water at -19 K taking 1.4 W, make plumes that bend less
  than 1e-5 rad anywhere: their reach is none. Their layers still show at the most zoom.
- **The layer at 8x** (a beaker at +70 K): beside its foot 28 px out (Squire's 27.1), beside its top 47.8 (47.0); its
  bend at most 0.63 px, changing by 0.021 px a pixel outward.
- **In the game** (data/plays/shimmer_vessel.json, then 120 s): the beaker's glass at 67.6 C, its sides giving the air
  6.80 W (the walls' law at its mean temperature: 6.29), its floor's base over the flame 4.18 W more.
- **On the GPU** (a beaker boiling over a Bunsen, 4x): the wall's lines over it and beside it move frame to frame; over
  a burner the flame's own plume, rising from the vessel's floor with some hundreds of watts, carries the most; a
  vessel's own shows alone once its burner is out, or cold. The frame: 11 to 19 ms after a restart, as before.

## 3. Open

- A mouth's outflow (Stage 369's cloud: its sensible heat and its lightness): once 369 lands on `lab/plume.hpp`.
- Gas whose composition differs from the room's bends at any temperature (the user's, 2026-12-09): a later stage, from
  369's `cloud::Source::gases`.
- A flame's plume and its vessel's are added, not merged into one plume of their summed heat.
- A flask's outside is a frustum (its neck and shoulder not followed); its layer is laminar (a tall hot wall's turns
  turbulent past Gr 1e9, some 40 cm at 80 K: no laboratory vessel).
- A weak plume is Heskestad's turbulent one: near a few watts it would be laminar (Rayleigh's), narrower.
- An oven's outside and a hot plate: none modelled in the kernel.
- At most eight sources a frame, flames first.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | Sources as header blocks (319's flames as before); the C API's smoke at the new header | done |
| 2 | `shimmer::of_wall`, `layer_m` (`data/shimmer.json` `layer`); `Lab::Impl::outside_air`; the shader's vessel source | done |
| 3 | Tests (`test_shimmer_walls.cpp`); sources; docs | done |
| 4 | The commit gate; the GPU's pictures; the user's look | done |
| 5 | Signed off by the user (2026-12-09); the land, after 319's | done |
