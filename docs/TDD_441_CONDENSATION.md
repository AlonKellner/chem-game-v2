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

Beyond their instruments' resolution (the user's approval asked before re-recording):

- `pressure`: the stoppered flask cools from boiling to 70 C in 779 s (1306 s before): its steam condenses on its
  walls, which run near its water's temperature, and its outside loses the more; every later event 515 s sooner. Its
  water at 70 C 92.45 g (94.09): 1.6 g of dew held on its walls.
- `demo`: the flask's water after an hour's dissolving 39.58 g (38.86: its steam condenses on its walls and runs back
  rather than leaving by its mouth); the distillate 27.29 g (26.81) at 41.4 C (45.4 C).

## Open

- **A wide vessel's dew never reaches its beads.** The pass reads up to 96 strokes near a place (PRINT_TRIED), so a
  ring has at most 200 sites a cm of its height. On a 250 mL beaker that is 18 a cm^2 of its glass, so its mist's
  patches are 1.2 mm wide, more than the hold's 1 mm beads. Its dew whitens and clears as a test tube's does, but at
  patches of 1.2 mm rather than fewer, larger beads. A cure: the sites a cm^2 kept for any width, the pass reading
  strokes by place across as well as along.
- Drops near the glass's edge as seen are discs, not foreshortened ellipses.

## Next
