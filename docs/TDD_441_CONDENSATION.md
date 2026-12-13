# TDD 441: every vapour condenses on a cold wall (Stage 441)

The user's ask: Stage 425's Next and roadmap T-LIQ-17 ("generalized condensation should be one of the next stages",
2026-12-12; then "Approved, land and proceed" on Stage 437, whose Next it is). Their choices (2026-12-12):

- **Every vapour, by its phase**: one law for every vaporization and sublimation in the table, no reaction's flag: a
  vapour condenses on a wall colder than its saturation as the liquid where the wall is over the solid's melting point,
  as the solid (frost, iodine's crystals) under it. Iodine as Stage 425 has it.
- **The room too**: a ring's outside facing the room takes the room's vapour (45 % RH, Stage 256): an ice-water
  flask on the bench fogs and sweats. The room's air is Stage 256's cell of 1000 mol: what its dew takes, it loses.
- **Held, then runs**: a liquid coat stays on its glass up to a hold (some grams a square metre), its excess runs down:
  inside a vessel into what it holds; outside into the vessel it stands in, or to the bench. Warmed, it evaporates.
- **Beads grown from mist**: drawn as Stage 425's crystals are, at fixed sites each grown from nothing: many tiny
  drops first, a mist that whitens the glass by scattering, then fewer and larger clear beads as the coat thickens;
  continuous (decision 6), never a pop.

| Phase | What | Status |
|---|---|---|
| 441.1 | Spec and data: the law's reach (every one-condensed-to-its-gas reaction), the hold (a source's), the simplifications | Done: GAME_SPEC §11; `walls.json` `dew` (Beysens, Leonard and Vandewalle, SPIE 8351); ice's vapour pressure from the tables against Murphy and Koop within 0.12 % (`test_measured.cpp`); `dew_held_then_runs` |
| 441.2 | The kernel: every vapour by its phase on a wall; a ring's liquid held, its excess run off | Done, below |
| 441.3 | The lab: each ring's outside to the room's air a face; where the run-off goes | Done, below |
| 441.4 | The pass: beads from mist | Done, below |
| 441.5 | The experiment (a flask of ice water sweating on the bench); a person-paced test | Done: Dew, frost and a steamed glass (`benches/dew.json`, `plays/dew.json`) |
| 441.6 | The user's look; records; docs | Records: below, the user's approval asked |

## What was built

**The kernel (`sim.cpp`, `strata.cpp`, `world.cpp`, `invariants.cpp`).**

- `chem_datagen` marks every reaction of one condensed species (liquid or solid, not a wall's) to a gas of its own
  formula, with no driver, whatever its law, a wall's pair (`Kinetics::walls`); the data's `"walls"` key is refused.
  The simulation keeps them in a list of their own (`walls_`), so a pair with no law acts only at a face:
  `ice_sublimation` (`H2O(s) -> H2O(g)`, no kinetics). As a rated reaction (a surface law at Hertz and Knudsen's
  rate, the first try) it gave a vessel of salted ice a path ice -> steam -> brine past the melting's own rate, and
  as an equilibrium it would freeze supercooled water from its steam past water_freezing's nucleation.
- `deposit_on_walls`: a vapour with several pairs is relaxed once, toward the least saturation over its pairs at
  each wall's temperature; it deposits as that pair's condensed species and is given back from that one first. A
  single pair (iodine's) is Stage 425's arithmetic to the bit.
- **The wet face.** A ring's condensate of a vapour is on the side whose gas holds the most of it (its mole fraction;
  the first in the edges' order on a tie), and only that face gives it back. Without it a beaker of hot water's
  inner dew evaporated from the ring's outside face into the room: a heat pipe through the glass (Stage 271's hot
  beaker cooled to 53 C in ten minutes, against 67 C before the stage; with it, 62.5 C).
- `run_off` (a step part before the settling): a wall's cell with a brim and a spill gives what liquid it holds past
  its brim to its spill (`spill_out`, the overflow's code made a member). Before the settling, so that an open vessel
  that took drops is made up to its gas as the step ends (in the overflow, after it, the pressure session's flask was
  "not at the room's pressure yet" when stoppered). `World::set_spill_to` and the builder take a rigid destination
  for an elastic cell's spill (a wall's into its own vessel).
- `project` skips a cell with a face (`faces_`, marked at each settling's start, before the closure); P1 and T1
  leave such a cell's phase changes to WD1, which takes a liquid's condensate as a solid's.
- **A save/load determinism fix** (found by `pressure_lab.5`): `size_vessel` skips a sealed vessel whose cells have
  not changed since it was sized (`sized_`, a memo, never saved), and sizing it again from what its sizing left moves
  its top by an ulp. A loaded lab, with no memo, sized again; the dew relaxation, the first reader of a sealed top's
  pressure before the closure, carried the ulp into the digest. The memo's verdict is saved now (`remainders.sized`,
  the tops sized as they stand; `Simulation::sized_tops`, `restore_sized`).
- The step's guide: a face reads its wall's condensate, not its gas's cell's condensed matter (marking a flask's own
  cell read took away its apart allowance: a titration's 34 steps became 116); a face cell's temperature is the
  heat network's, its phase change's heat the hidden heat's measure (the vacuum experiment was held by its rings' T).

**The lab (`lab_vessels.cpp`, `lab_views.cpp`, `walls.cpp`).**

- Each ring's outside has a face to the room's air (`Item::room_faces`, an edge of no conductance), its deposit
  coefficient from the outside's own convection (`room_face_of`), a stood or resting vessel's by what is over the
  other's rim (`set_facings`). The room's air temperature is in the walls' cache key, on their grid.
- `set_holds`: each ring's hold (`walls::dew_hold_m`) of its most-held liquid condensate, its side by `dew_inside`
  (the kernel's wet face's rule), and where it runs: its own vessel's cell from an inside; from an outside the coat's
  end (`coat_end`): what it stands in or rests on, else the bench's puddle under it (made once the liquid nears the
  hold).
- `LabView::air_mol`: what the room's air holds. A deposit's print is a species' own (`<species>_deposit`).

**The drawing (`optics_print.cpp`, `optics_pixel.glsl`, the user's "beads growing from mist").**

- A print's stroke may let light through (`Stroke::clear`, the scene's `PrintStroke`'s sixth float, the pass's block's
  second vec4's y). Where it covers, it stops `1 - clear` of the light behind it, one such stroke over another, over
  what the opaque ones leave (`print_from` returns what it covers and what it stops). An opaque stroke (ink, crystals,
  frost) is read as before, to the bit.
- Dew is drops at Stage 425's fixed sites. Its depth h (volume over face) covers c = eps (1 - exp(-h / 1 um)) of the
  glass (eps Beysens's 1 - 0.005 theta), by drops of mean radius R = h / (c f). A drop stops 0.15 + 0.65 (50 um / (50
  um + R)) of what it covers: a fog of drops far under a pixel turns the light back white, a bead of a millimetre is a
  clear lens. While its drops outnumber its sites (R under rho0 = sqrt(eps / (pi S))), each site is a patch of mist
  rho0 wide stopping that times c / eps. Past it, a site is a drop of R, and the share (rho0 / R)^2 of sites is kept
  (the rest shrink to nothing): fewer, larger, clearer beads. At R = rho0 the patch is the drop.
- Measured (`test_condensation_lab.cpp`): on a test tube's ring, the whitest the face is 0.72 stopped at 2.6 g/m^2. At
  twice the hold it is 0.25. Halving the depth's step halves every drop's move, every one that leaves and the face's
  change (decision 6). The pass against 64 rays a pixel: none of 848 pixels over the eye's least (`test_things.cpp`).
- Surfaces: `water_deposit` white 0.85 (what a drop stops it turns back), `ice_deposit` crushed ice's white 0.9.

**The experiment** (`data/benches/dew.json`, "Dew, frost and a steamed glass"): three 250 mL beakers in the room:
ice water at 0 C, ice from the freezer at -15 C, hot water at 90 C. At a person's pace at 10x for 90 s of the lab's:
24 mg of dew on the ice water's outside, drawn as 1906 drops, its picture changing by at most 0.6 % a frame. 66 mg of
frost as 139 crystals. 339 mg inside the hot beaker. The pass is the truth on 150 of 150 of the dew's pixels.

**Measured** (`test_condensation_lab.cpp`). A 250 mL beaker of ice water in the room (20 C, 45 % RH, dew point
7.7 C): 89 mg of dew on its outside in ten minutes (the analogy's 44 g/m^2/h over its cold glass: some 110 mg), none
inside; the room's air 91 mg of steam the poorer, 3 mg of it by the beaker's mouth. Hot water at 90 C: 449 mg of dew
inside its walls in two minutes, none over its hold. Ice at -15 C: 113 mg of frost on its outside in five minutes, and
52 mg of dew on its upper rings over 0 C.

**Speed** (`chem_tool pace`, against Stage 437's build). Boiling: 809x mean (835x before). Vacuum: 587x mean at 1x
(819x), 3426x at 100x (5090x), its worst 144x and 491x: its flask's gas trades with its walls every step, so its
settling runs where it rested.

## Records

Every experiment's strict run passes (`make remote CMD='make verify-check'`, run 49163529490): 39 within their
readings' resolutions, 39 beyond (the user's approval asked before re-recording, 2026-12-13). The largest move of
each, by cause:

**Steam held on a heated vessel's cooler walls** (up to 108 g/m^2 of its inside above the liquid; run back past it):
its liquid reads the less by what its walls hold.

| Experiment | Reading | Recorded | Now | Resolutions |
|---|---|---|---|---|
| boiling_point | step 10: the water's water, g (the solution's 101.0 C reached 4 g later: the water boils 0.06 K lower, its condensate run back cooler) | 80.18 | 76.16 | 402 |
| vapour | step 8: the flask's water, g | 99.40 | 97.42 | 198 |
| antacid | step 14: the flask's water, g | 37.35 | 35.55 | 180 |
| copper_cycle | step 15: the flask's water, g (its beaker 77 -> 59 C, its funnel 69 -> 42 C at step 12: wet glass, emptied, cools by its walls' water evaporating) | 51.83 | 50.13 | 170 |
| rate | step 10: the hot water, g | 47.98 | 46.38 | 160 |
| precipitate | step 7: the beaker's water, g | 90.23 | 89.47 | 75 |
| demo | step 15: the flask's water, g | 38.86 | 39.59 | 73 |
| boiling | step 5: the beaker's water, g | 198.58 | 197.86 | 72 |
| mountain | step 3: the beaker's water, g | 199.26 | 198.63 | 63 |
| combustion | step 8: the flask's water, g | 99.98 | 99.64 | 34 |
| lechatelier | step 8: the bath's water, g | 149.87 | 149.71 | 16 |
| charles | step 6: the cold water, g | 162.30 | 162.44 | 14 |
| hydrogen_volume | step 5: the flask's water, g | 19.30 | 19.17 | 12 |
| solution_heat | step 13: the warm water, g | 49.99 | 49.96 | 3.5 |
| combustion_ideal | step 5: the flask's water, g | 99.995 | 99.979 | 1.7 |
| redox_titration | step 22: the flask's water, g | 49.144 | 49.132 | 1.2 |
| iodine_clock | step 14: c4's water, g | 3.9986 | 3.9877 | 1.1 |

**The room's dew on a cold vessel's outside**: its latent heat into the glass (the analogy's 37 W/m^2 beside some 100
of convection at 0 C), so an ice bath melts the sooner.

| Experiment | Reading | Recorded | Now | Resolutions |
|---|---|---|---|---|
| alum | step 26: the bath's ice, g (hours of an ice bath) | 35.81 | 3.20 | 3261 |
| ammine | step 31: the bath's ice, g | 322.04 | 314.86 | 718 |
| freezing_point | step 14: the bath's water, g | 97.86 | 101.24 | 339 |
| freezing_ideal | step 9: the bath's ice, g | 62.98 | 61.89 | 109 |
| thermometer | step 5: the cold bath's ice, g | 59.16 | 59.02 | 13 |
| heating_curve | step 10: the cubes, C | 7.17 | 8.18 | 10 |

**Steam carrying a sealed or wet vessel's heat to its glass** (a heat pipe: the sealed flask's upper walls near its
water's temperature, so it loses heat the faster).

| Experiment | Reading | Recorded | Now | Resolutions |
|---|---|---|---|---|
| vacuum | step 15: the stopper's warning, s (sooner) | 5029 | 3485 | 1544 |
| activity_series | step 7: a1, C | 47.45 | 41.94 | 55 |
| quota | step 14: the beaker, C | 30.62 | 34.68 | 41 |
| bell_jar | step 3: the jar, C | 28.94 | 28.24 | 7 |
| pressure (session) | the stoppered flask from boiling to 70 C, s; its water at 70 C 92.45 g (94.09) | 1306 | 779 | |

**A tutorial's step, its wait moved:**

| Experiment | Reading | Recorded | Now | Resolutions |
|---|---|---|---|---|
| solubility | step 12: b7's crystals, g (regrown as it cools: its walls hold 0.64 g of its 12 g of water; b8's flame 0.95 -> 1.15 %) | 0 | 3.07 | 307 |
| gravimetric | step 21: the wash water, uS/cm ("dry" now its walls too: 14,100 s of the lab's, 3,200 before) | 0.760 | 0.928 | 36 |
| sulfate | step 21: the wash water, uS/cm (the same) | 0.761 | 0.927 | 36 |
| magnesium_oxide | step 17: the crucible, C | 422.92 | 423.92 | 10 |
| hydrate | step 7: the dish, C | 394.58 | 394.96 | 3.8 |
| rates | step 28: a45, C | 39.42 | 39.12 | 3.0 |
| carbonate | step 5: the dish, C | 458.43 | 458.72 | 3.0 |
| peroxide | step 6: f1, C | 23.04 | 22.81 | 2.3 |
| titration | step 10: the flask's pH | 7.153 | 7.173 | 2.0 |
| specific_heat, mixtures | a step that passed at once now waits (step 7; step 12): a command more, not compared reading by reading | | | |

The demo session (`make sessions-check`): the flask's water after an hour's dissolving 39.58 g (38.86); the distillate
27.29 g (26.81) at 41.4 C (45.4 C).

**Found by the records, fixed:** a vessel's water as its tutorial checks and monitors read it counted its walls' dew
(the demo's monitor closed its valve "below 12 g" at 9.95 g of liquid: its crystals overheated; quota's "the liquor
poured" waited for its walls' 1.8 g). Its contents now, and a species condition's `"walls": true` counts its walls'
too: the crucibles' "dry" in gravimetric, sulfate, ammine and alum (dried to the glass, as weighed).

## Open

- **A wide vessel's dew never reaches its beads.** The pass reads up to 96 strokes near a place (PRINT_TRIED), so a
  ring has at most 200 sites a cm of its height. On a 250 mL beaker that is 18 a cm^2 of its glass, so its mist's
  patches are 1.2 mm wide, more than the hold's 1 mm beads. Its dew whitens and clears as a test tube's does, but at
  patches of 1.2 mm rather than fewer, larger beads. A cure: the sites a cm^2 kept for any width, the pass reading
  strokes by place across as well as along.
- Drops near the glass's edge as seen are discs, not foreshortened ellipses.

## Next
