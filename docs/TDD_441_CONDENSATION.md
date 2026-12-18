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
| 441.6 | The user's look; records; docs | Done: the look passed 2026-12-15; the records below, each approved |

## What was built

**The kernel (`sim.cpp`, `strata.cpp`, `world.cpp`, `invariants.cpp`).**

- `chem_datagen` marks every reaction of one condensed species (liquid or solid, not a wall's) to a gas of its own
  formula, with no driver, whatever its law, a wall's pair (`Kinetics::walls`); the data's `"walls"` key is refused.
  The simulation keeps them in a list of their own (`walls_`), so a pair with no law acts only at a face:
  `ice_sublimation` (`H2O(s) -> H2O(g)`, no kinetics). As a rated reaction (a surface law at Hertz and Knudsen's
  rate, the first try) it gave a vessel of salted ice a path ice -> steam -> brine past the melting's own rate, and
  as an equilibrium it would freeze supercooled water from its steam past water_freezing's nucleation.
  Since the merge with Stage 532 the row is gone: the family of phase changes makes `ice_sublimation` with that
  surface law, and its rule (a solid wet with its own melt gives no vapour) closes the path through the brine. Its
  vapours' changes are walls' pairs too, so cyclohexane's vapour, say, frosts a wall under 6.5 C.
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

**The drawing, the user's second look (`lab/coat.hpp`, `coat.cpp`, `optics_pixel.glsl`'s `coat_*`).** The first look
drew dew as translucent strokes at Stage 425's sites (white beads growing from a mist). The user's verdict: white beads
are the wrong effect for all three. Dew and steam are one effect, drops refracting the light as lenses, each an
ellipse as the glass's turn and slope show it, a little white at its rim; they grow and merge, many tiny drops becoming
fewer, larger ones, the larger winning where two meet, a little randomness in each drop's size and growth so every tie
has its winner; frost is crystals, as iodine's, with refraction; and the steamed beaker's fog stood under its water.
So a coat is no longer strokes: it is a texture the pass makes at each place it reads from a few numbers a ring.

- **The block** (`coat::of`, `coat::block`): a head (its kind, drops or crystals; its seed; its side; where its face
  is on the screen and its pixels a cm; its liquid's top, for an inside; the condensate's index, its crystals' clearness,
  the drops' contact angle and coverage eps) and two vec4s a ring (its heights and radii, then its mean radius R, its
  share covered, what its mist stops). `form.w = -2` marks it among the prints (`OpticsPrint::coat`); `move_block`
  follows the view.
- **Drops: a nested lattice of octaves** (`coat_drops`). A place goes to the face's own coordinates (s = r φ along its
  arc, y up it), where every drop is a disc in the face's metric: on the screen an ellipse foreshortened by the arc and
  slanted by the wall's slope. At a mean radius R the cells are kappa R wide (kappa = sqrt(π / eps): so many drops of R
  cover eps), at the octave L = floor(log2 kappa R). A cell's site is placed by ten hashed digits of its children, so
  each cell's site is the site of the one of its four children its hash chooses: that child is its octave's winner.
  The winner grows on as its parent's drop, its growth (1 ± 4 %, its own) moving to its parent's over the octave; a
  loser grows until it meets the winner, then stops, the winner grows over it, and what is left shrinks to nothing over
  the octave's second half. At the octave's end the winners are the next octave's drops, each where it was, as large as
  it was. Fewer, larger drops, continuous in the depth.
- **Larger over smaller, softly.** The three largest drops over a place are drawn each over the next, the cells two away
  read where a drop could reach. Which is over which goes softly over 4 % of a radius (`COAT_ORDER`): each of the six
  orders of the three is weighed by its pairs' shares, so two drops whose radii pass trade their overlap without a snap.
- **A drop as a lens** (`coat_lens`): its cap's normal at a share rho of its radius is turned asin(rho sin θ); an outside
  drop turns light by refraction out of its cap (turned back past the critical angle), an inside one into its cap and
  out through the glass. Its outer fifth stops up to 0.3 (`DROP_EDGE_STOP`): the rim's white.
- **The ray turns** (`ray_met`): a ray from the eye crosses each coat's plane in front of its vessel, reads the texture
  there, and goes on turned: the vessel, its contents and the wall behind are seen through the drops.
- **Under a pixel**, the drops' mean: what they cover and what of that they stop (the first look's mist), blended into
  the lattice as R passes from half a pixel to two: at the bench's zoom a sweating glass's 0.1 mm drops are a mist, and
  close up they are lenses.
- **Inside, over its liquid** (the user's "fog below the water"): an inside coat's block holds its liquid's top
  (`contents::lying`'s level and its edges), none of its drops reaches under it, the glass there being the liquid's.
- **Frost** (`coat_crystals`, `walls::hexagonal`, `data/walls.json` `crystals`): ice's crystals are hexagonal, so its
  coat is six-armed dendrites (a six-fold fold of the place about each site, arms with side branches), turning light
  a little at their edges (`FROST_TILT`). Iodine keeps its needles (Stage 425's strokes, to the bit). After the user's
  looks ("barely visible", then "so small! Does it match the expected total amount of frost in weight? ... based on
  actual data"), frost is drawn from what frost is measured to be (docs/DATA_SOURCES.md "Frost's layer"):
  - the lab's frost was already as heavy as measured frost: its mass a ring (4.3, 20, 34 g/m² at 1, 5, 10 minutes on
    the -15 C beaker at 85 %) through Hermes's density (17, 38, 54 kg/m³) is 0.25, 0.53, 0.63 mm thick, where
    Okoroafor and Newborough's plates at 80 % are 0.20, 0.45, 0.63 mm, and Song et al.'s at -15 C 0.76 mm at ten
    minutes. What was not was its drawing: crystals 2 mm apart with 0.9 mm arms, set by hand, translucent at 0.6.
  - its layer's thickness from its mass, δ = 0.120 mm √(m g/m²) (the two fits, t eliminated); its crystals as wide as
    the layer is tall, in octaves of cells from the frozen drops' 69 um spacing (the layer one to two cells), the
    one of each four the next octave keeps (`coat_site`'s, the dew's) growing on as the others fade over the octave,
    so crystals coarsen with no pop; what it stops by its optical depth τ = 1.5 m / (ρ_ice r) with r the frozen drops'
    31.5 um, twice the mean on its crystals and the rest between. The ring gives the pass its layer and τ; its mean
    stop (`coat::frost_stop`, the pass's `frost_octave` and `frost_taus`) is the flat mode's tint.
  - The ice from the freezer (-15 C) warmed past 0 C in some eight minutes in the muggy room (it takes in some 8 W,
    half of it its frost's heat of deposition) and its frost melted to dew. The frosted beaker holds a freezing
    mixture now, the freezing point experiment's (110 g of crushed ice, 15 g of its water, 40 g of salt): its brine
    at -25 C for over half an hour (the simulation's eutectic, -26 C with no hydrohalite, GAME_SPEC §20), its frost
    0.58, 0.83, 1.45, 2.0 mm thick at 5, 10, 30, 60 minutes (Sommers's plate: 3.2 mm in three hours).
  - The dew and the steam were held to data too and left as they are: the sweating beaker's mean drop 0.05, 0.26,
    0.5, 1.5 mm across at 1, 5, 10, 30 minutes, the hold's 2 mm at some 35 (Castillo et al. 2015 on a vertical plate
    15 K cold at 70 %, taken to glass's flatter caps and this room's rate: within some two times); its 160 g/m² an
    hour as the heat and mass analogy has it; the steamed beaker's first 980 g/m² an hour (steam on a vertical
    plate, Leonard and Vandewalle: 900). Real dew's drops are as small as these: the 3-10 mm drops a sweating glass
    is remembered by are those that slide and sweep (theirs reach 4-5 mm), the later stage the user chose.
- Pictures (the CPU reference): the freezing mixture's frost at the bench's zoom a white layer over the glass where
  the mixture stands, translucent at five minutes (the ice's pile seen through it), white at thirty; at 16x its
  crystals some 3 px across at five minutes.
- Measured (`test_condensation_lab.cpp`): a beaker's dew grown from nothing to twice its hold in steps of 2 % and of
  1 % of its depth, each pixel read as the pass reads one: its cover, what it stops and its turn of a ray change at most
  0.77, 0.21, 0.19 rad a step of 2 %, and 0.47, 0.13, 0.11 at 1 %: every change halves with the step (decision 6; past
  the hold, drops some 100 px across, a 2 % step moves an edge more than a pixel). Edges between drops along lines up the
  face: 22.6, 12.6, 6.3 a cm at mean radii of 0.2, 0.4, 0.8 mm (one over R). Inside a hot beaker with its water at 3.5
  cm: nothing under it. Frost at 2 and 20 um of ice: 0.087 then 0.53 of the glass stopped (before the data's frost:
  0.0001 then 0.085 covered, stopping 0.034 at 20 um).
- Pictures (the CPU reference, `data/benches/dew.json`): after ten minutes a sweating beaker's drops are 0.07 mm (its
  dew some 30 um deep: under a pixel at 16x); after an hour 0.45 mm, lenses at 16x. A steamed beaker's are 1 mm in ten
  minutes, each showing the wall's grid small and turned.

**The experiment** (`data/benches/dew.json`, "Dew, frost and a steamed glass"): three 250 mL beakers in a muggy
room, 20 C at 85 % humidity (its dew point 17 C; the user's, after the first look: "make the example more extreme";
the frost comes twice as fast as at the lab's 45 %, the dew three times): ice water at 0 C, crushed ice and salt (a
freezing mixture, its brine near -25 C), hot water at 90 C. At a person's pace at 10x for 90 s of the lab's:
89 mg of dew on the ice water's outside (24 mg at 45 %), its texture's stop 2133 px^2 over its face, changing by at
most 58 px^2 a frame (read each tenth of a second). 82 mg of frost (the mixture cooling from 0 C: 138 mg on
the freezer's ice at -15 C, 66 at 45 %), its rings stopping at most 0.29 of the glass. 342 mg inside the hot beaker, drops as the dew's, none under its water. The pass is the truth on 150 of 150 of the dew's pixels.

**Measured** (`test_condensation_lab.cpp`). A 250 mL beaker of ice water in the room (20 C, 45 % RH, dew point
7.7 C): 89 mg of dew on its outside in ten minutes (the analogy's 44 g/m^2/h over its cold glass: some 110 mg), none
inside; the room's air 91 mg of steam the poorer, 3 mg of it by the beaker's mouth. Hot water at 90 C: 449 mg of dew
inside its walls in two minutes, none over its hold. Ice at -15 C: 113 mg of frost on its outside in five minutes, and
52 mg of dew on its upper rings over 0 C.

**Speed** (`chem_tool pace`, against Stage 437's build). Boiling: 809x mean (835x before). Vacuum: 587x mean at 1x
(819x), 3426x at 100x (5090x), its worst 144x and 491x: its flask's gas trades with its walls every step, so its
settling runs where it rested.

## Found by the branch's gate

- **A crucible in an oven dried to its walls' dew forever** (gravimetric, sulfate: "Until it is dry" stuck at 0.16 to
  0.2 g). An oven's vessel lost its heat to the room through its rings, so its upper rings stood at the room's
  temperature inside a 110 C oven, and the steam the crucible gave off condensed on them as fast as it left. A vessel
  in a lit oven (a burner item with `oven`, its `under` the vessel) now meets the oven's reservoir with its rings (its
  faces' conductance to the oven's cell, `Item::oven_faces`, made on first use) and none to the room; its faces take
  no room deposit. Both dry, as they did before the stage.
- **The demo's flask is held about a degree above the room** after its hour: its walls' dew hydrates its copper
  sulfate (exothermic), which warms it. Physical (the user, 2026-12-14): its watch waits for 21.5 C, not 21.
- **A gas its own liquid holds** (a hot dish's steam over its water) gave its walls dew at its fraction as it stood
  after its mouth had taken its share of the step, and that fraction then fell as they took. So a long step's walls
  took less than a short step's: a dish's dew 1.5 % less at 0.6 s than at 1/120 s. Its liquid makes up both all
  through the step: its walls now take at its fraction as the Exchange began (`Deposited::held`), the fraction holding.
  Long and short steps now agree to 1.5 % the other way (the dish cools over a step).
- **The guide** (`guide_after`) was held by the dew in two ways (guided.19: a dish cooling at 80 C took 195 steps in
  two minutes, 78 before the stage):
  - the heat its liquid's evaporation took to make up what its walls drew counted as heat the solve had not
    foretold (some 2 J a step against 0.03 K of its 84 J/K). Its driver is the walls' (their temperatures, the gas's
    fraction), already held: the walls' draw (`Deposited::held`, its latent heat at the gas's temperature) is left
    out of the hidden heat;
  - a ring's dew was held to a fiftieth of itself or of a hundredth of its glass's own moles (some 10 mg): a tenth of
    a milligram a step. What lies on a wall comes and goes by its face's rate, whose drivers are held: a ring's
    condensate is held as Stage 175's measured share (a tenth).
  Now 78 steps, the dish 0.040 K and its water 1.9 mg from the short steps' (the test's bounds 0.05 K and 2 mg).
- **A gas gone dry held by its last quanta** (found on the merge with Stages 497 and 507: magnesium_oxide 10,120 steps
  against its pace record's 8,624). The crucible dried over the flame keeps 9 quanta of water; any liquid at all counted
  as holding its gas's fraction (`Deposited::held`), so as its upper walls' dew boiled off the guide left a heat out
  that no liquid had taken (-0.08 J a step against 0.25 K of 0.4 J/K) and held the step at some 10 ms for 35 s. A liquid
  holds its gas now only where there is as much of it as the faces take or give in the step: 8,618 steps
  (`test_cold_deposits.cpp`).
- **The train's first run (2026-12-16) found two faults of this stage.** (a) The data's files read in play made each
  reaction before its pair was marked as depositing on walls: a lab opened on them had no dew (`table_set.1` to `.3`,
  `chem_tool_tables_in_play`; the sanitizers' run had said so, and was read as the pressure session's old record).
  (b) What the walls drew from a gas its liquid holds was taken from its hidden heat whole, where the liquid had not
  evaporated for it: a bell jar's air, its steam come from the beaker under it, showed 0.08 J a step that was no heat
  at all, and forty seconds pumped down took 4,082 steps (3,071 before this stage). The hidden heat is now
  read with the walls' share and without it, and the less of the two holds the step: 2,961 steps (`guided`, Stage 471's
  case). Tried first, and left: the walls' share as a bound (nothing held wherever it could account for the heat); the
  demo's flask, cooling two hours, then read 20.58 C where a quarter of the steps' limits read 20.44 (20.46 in the record).
- **A coat and the beams kept through it.** Stage 518's session drew a coat anew only once its change can be seen, which
  showed that a glass's own coat was in no signature its beams are kept by: a flat thing of the glass's layer, in no
  complex with it. A beam straight through bare glass stood as a drop came to turn it. A coat that overlaps a glass of its
  layer is now in what that glass's rays may reach (O12: `kept.9`, `work.5`).
- **Frost on an ice bath's rings held the guide** (the branch's CI: charles 771 steps against its pace record's 499,
  freezing_point 3758 against 3272). An ice water beaker's lower rings stand at 0 C, where the room's dew on them
  freezes and melts; the guide weighed each ring's ice, and its freezing as a rated reaction, against a millionth of the
  ring's matter (its glass's), so a frost grown from nothing held the step. A ring's condensate, frost as dew, is held
  by its trace (a hundredth of the ring's matter), and so is its rated freezing's extent: charles 523, freezing_point
  2962, heating_curve 2575, thermometer 489. Mixtures takes 319 steps at 100x's cap (270): its tutorial's step 12
  now waits, more of the lab's time; its pace record made again. The records then moved within their resolutions but
  freezing_ideal's bath, 1.8 (63.106 g to 63.124 g).
- **step_rates.1** summed every exchange of the demo's flask; its walls' faces exchange its steam too, and their rates
  move within a tenth of a second (the flask's gas relaxing onto its walls). The mouth's exchange with the air, which
  the test holds, after a second's step and after 1/60 s: 0.03 % apart.
- **Tests that read a vessel's water** read its contents' (`!wall`): signals.9 and the guided cases; resting_lab.2
  holds iodine's deposits to their rings (water's dew is on every ring of a warm flask); iodine_lab.6 reads the
  flask's violet under its neck, which its bath's steam fogs; cold_deposits.1 finds every condensed species' pair to
  its vapour (ice's sublimation among them).

- **A step's cost grew with the species table** (ctest `table_cost`, Stage 525's, met on the merge with it): 3.6 times the
  work on ten times the table. Every wall face asked of every pair of a condensed species and its vapour in the table,
  each step, in the kernel (`deposit_on_walls`) and in the lab (`deposit_of`); before this stage iodine's was the only
  one. Both now look the pairs up by what the gas and its walls hold (`wall_groups_of_`, `deposits_of`): 1.11 times for
  `titration` and 1.15 for `standard` (the limit is 1.25). A pair neither side holds had nothing to take or give, so
  nothing else moves: `titration`, `copper_cycle`, `bell_jar`, `freezing_point`, `rate` and the sessions are their
  records digest for digest.
- **A boil's heat forgotten for two rings of glass** (`guided.11`, on the merge with Stage 533; it had stood at 0.8 of its
  limit since this stage). Twenty seconds of a boil read 0.0101 g from short steps (the limit 0.01; 0.001 on main). The heat
  solve takes a boiling flask to keep its temperature (Stage 178), and drops that for the whole network where a link's ends
  would cross. Two wet rings of the flask's glass, held near each other by its steam, crossed by half a millikelvin with ten
  microjoules between them, and the boil's 380 J was dropped with it, a step in two. Their other links had carried them past
  each other, as the solve has them: a link now misleads only where its own heat does (its ends do not cross without it).
  0.0027 g, in 27 steps (36).
- **Iodine went to a wall at steam's rate** (found on the merge with Stage 532, 2026-12-16; in the stage since it was
  built, its look too). A face held one `h_m A`, the greatest of its vapours': where the gas held any steam, every other
  vapour crossed at steam's, iodine's 2.1 times too fast (the two thirds' power of their diffusion's ratio): the cold
  finger took 63.1 mg in two minutes, 29.8 before the stage. `Edge::deposit` is now a vapour of `DEPOSIT_DIFFUSION`'s
  (1e-5 m^2/s), and each vapour's own is that by `deposit_share`, (D / 1e-5)^(2/3) at its film's temperature: 29.7 mg.
  Held by "each vapour meets a wall at its own coefficient" (`test_cold_deposits.cpp`): iodine alike in dry air and in
  damp, water at its own.
- **A thin mist was not drawn on clear glass.** A ray met a flat thing only where it covered over a half of its place, an
  edge's rule; a mist of dew covers a share of every place, and under a half it was skipped whole: the upper rings of the
  cold finger's tube, 20 of 150 pixels off the truth once Stage 532 moved the ice in it, and a haze that would come at
  once as its cover passed a half. A coat is now met wherever it stops any light. The reference had it right.
- **Ice's vapour is Stage 532's.** See "What was built".
- **A growing coat and Stage 553's rule** (its train's second failure, 2026-12-17: `lay.2` to `lay.4`, tests that came to
  main with Stage 553 and had not been run with this stage). A pixel goes on as it was where only what lies in its vessel
  moved, off the rows that changed. A coat stood in the way twice. Its lower edge is its liquid's surface, so each creep of
  a level was a new coat; and one ring's drops, grown enough to see, were a new coat from foot to mouth. Now the edge is
  its vessel's drawn surface, read where the block is written (`OpticsPrint::over`, `coat::EDGE_OVER`); each ring is held
  by itself (`coat::held`); a coat says between which heights it changed (`coat::changed`), as a level does; and its box
  is its rings', not its drops', which grow. A mist's drops, under half a pixel, are told by the light through them
  alone. Read again while held close, of what would be without the rule: the mountain's flask 39 % (none went on
  before), mixtures 46 % (72 %), fizz 23 %. O48 holds in the three. O48's self-test is the mountain's now: with the rows not
  asked the mountain's and mixtures are caught at once, and fizz, which caught it on main, shows it at no sampled
  pixel here (why was not looked into).
- **A controlled flask swings further** (`ui.18`, the same train: 62.15 C where one reading was allowed 2 C). Steam condenses
  on the flask's upper wall, which stands at 53 C (33 on main), and it cools twice as fast: 0.5 C in ten seconds, 0.25 on
  main. Its burner is lit more often, each time for a step at least, ten seconds at 600x: 59.7 to 62.2 C (60.0 to 61.4),
  60.7 C in the mean as before; at 60x 60.0 to 60.7 C. The test now reads a hundred minutes more, its mean within 1 C of 60
  and no moment 2.5 C off (agreed by the user, 2026-12-17).

**A long step past the balance.** Found on the merge with Stage 546 by its own test: haemoglobin spun for 48 hours, whose
steps grow to 19 hours, broke T2 (the world's entropy down by 8.6e-9 J/K). A liquid holds its gas at its fraction, so its
walls take at that fraction's excess times the step, with nothing to stop them. The cell's liquid had cooled by a hundredth
of a kelvin since its steam was read; the wall, at its temperature, took all the steam of its gas for it and ended 0.1 K
the warmer. Now a face takes or gives no more than brings the liquid and the wall to their balance, by the latent heat that
warms the one and cools the other (Clausius and Clapeyron; `to_balance` in `deposit_on_walls`), and the liquid is asked for
no more than that when it is judged enough to hold its gas. `test_cold_deposits.cpp` holds it at steps of 1 s, 600 s and
70,000 s, taking and giving, by T2 and by the two never passing each other; with the limit off it fails.

## Records

Every experiment's strict run passes (`make remote CMD='make verify-check'`, run 49163529490): 39 within their
readings' resolutions, 39 beyond (the user's approval asked before re-recording, 2026-12-13). Made again on main's merge
(Stages 449 to 459) after the gate's fixes (the oven, long steps as short), against the records the user approved:
vacuum's warning 42 s sooner (3445 s), gravimetric's and sulfate's crucibles 3.6 C cooler when dry (dry sooner: the
oven), boiling_point's solution boils higher a step later (7 resolutions), mixtures 7.8, copper_cycle 6.3, demo 4.8,
alum 4.6, vapour and titration 3.9, rate 2.7, quota 2.1, freezing_point 1.8, antacid 1.5, precipitate 1.2; every
other within its resolutions. The sessions: the demo's flask's water at its hour's end 7.645 g (7.500; 14.5 resolutions), its
distillate 27.67 g (27.80); the pressure session's stopper warns at 978 s (995; 17 resolutions).

Made again on main's merge with Stage 316 (flocs: what a vessel's sinking solids gain while it holds a liquid born
through it), every record both sides had made (`make remake`): all but nine within their resolutions of this branch's.
The nine, against this branch's records (main's in brackets), re-recorded with the user's approval (2026-12-14): the
salt and ice bath's water in freezing_point 67.91 -> 68.85 g (93 resolutions; [66.56]), freezing_ideal's bath water
58.88 -> 58.38 g (50; [57.82]), heating_curve's water just after its ice is gone 0.79 -> 2.99 C (22; [0.66]: the step
ends when the ice is, so it reads the step's length), copper_cycle's funnel 60.96 -> 61.94 C (9.8; [69.14]), ammine's
ice bath's water 126.28 -> 126.21 g (6.6), alum's crucible's ethanol 4.26 -> 4.29 g (3.1), precipitate's beaker's water
69.99 -> 70.00 g (1.2), the demo's flask's water 7.567 -> 7.578 g (1.1), and rates, whose tutorial Stage 316 changed
(30 commands, 26). The ice baths move the most: Stage 316's solids born in the liquid meet this stage's frost and dew
on their cold walls.

Made again on main's merge with Stages 483 to 516 and Stage 490, after the dry crucible's fix (above), 2026-12-15: every
record within its resolutions of one this branch or main had approved, but three. magnesium_oxide, against Stage 490's:
the dried crucible 423.84 -> 424.96 C (11 resolutions), its masses within (the user's approval). copper_cycle and
vacuum are listed in "Two on the last merge", below. The demo and pressure sessions within (0.18 and 0.54 of a
resolution); the demo's steps 8,011 -> 7,593.

**Two on the last merge**, each played again with every step's limits scaled down (`LAB_GUIDE_SCALE`). The moves are
of the size the step's length alone makes. The funnel's and the beaker's old and new readings stand on either side of
what finer steps read, and vacuum's within 0.05 g of it. Open: copper_cycle's flask's water climbs still at x 0.1
(50.82 g), so the game's steps read it some 0.3 g low, before the fix and after (the new reading is the nearer).

| Experiment | Reading | This branch's | Now | Steps x 0.5 | x 0.25 | x 0.1 | Moved by |
|---|---|---|---|---|---|---|---|
| copper_cycle | step 12: the drained funnel, C | 61.94 | 61.11 | 61.15 | 61.39 | 61.51 | the dry crucible's fix (the merge without it: 61.94) |
| copper_cycle | step 12: the flask's water, g | 50.446 | 50.492 | 50.572 | 50.681 | 50.818 | the same |
| copper_cycle | step 15: the beaker, C | 49.61 | 50.32 | 50.21 | 50.03 | 49.93 | the same |
| vacuum | step 15: the flask's water, g | 95.720 | 95.678 | 95.607 | 95.713 | 95.730 | the merge (the same without the fix) |

**Three after the train's fixes** (a gas's hidden heat read with its walls' share and without, above; main through
Stage 518), each played again with finer steps. Re-recorded with the user's approval (2026-12-16). Twenty
others moved within their resolutions (bell_jar's the most, 0.73).

| Experiment | Reading | Before | Now | Steps x 0.5 | x 0.25 | x 0.1 | Resolutions |
|---|---|---|---|---|---|---|---|
| copper_cycle | step 12: the flask's water, g | 50.492 | 50.558 | 50.567 | 50.683 | 50.819 | 6.6 |
| copper_cycle | step 12: the drained funnel, C | 61.11 | 60.83 | 61.11 +- 0.04 | 61.56 | 61.47 | 2.9 |
| copper_cycle | step 15: the beaker, C | 50.32 | 50.58 | 50.25 | 50.32 +- 0.44 | 50.32 +- 0.35 | 2.6 |
| rate | step 10: the hot tube, C | 60.41 | 60.29 | 60.23 | 60.26 | 60.00 | 1.2 |
| titration | step 10: the flask's pH at its first lasting pink | 7.212 | 7.171 | 8.680 | 8.674 | 8.680 | 4.1 |

The flask's water and the hot tube read nearer what finer steps read; the funnel and the beaker
0.3 C farther than before (a +- bounds a reading the run did not list among its largest moves).
The titration's pH is read at its end point, where a drop (0.032 g) is worth 1.5 of pH: the move is 0.0015 g of water,
and finer steps turn pink a drop later at every length.

**Ten after each vapour's own rate, and four after the boil's fix** (above; main through Stage 545). Re-recorded with the
user's approval (2026-12-16, twice). Every other record of the two runs moved within its resolutions, against this
branch's last approved or main's, the sessions too (0.15 and 0.29 of one). The cause by playing each again with the old
rate (`mixtures`, `dumas` and `ammine` then read as before; the rest as now; magnesium_oxide not played so) and by main's own records.

| Experiment | Reading | Before | Now | Cause |
|---|---|---|---|---|
| mixtures | step 11: the bath's water, g | 144.51 | 144.71 | each vapour's own rate (144.71 at steps x 0.5 to x 0.1) |
| dumas | step 13: the bath's water, g | 765.30 | 765.26 | the same |
| ammine | step 21: the bath's ice, g | 370.54 | 370.65 | the same |
| ammine | step 22: the bath's ice, g | 333.95 | 333.65 | Stage 508's crucible, which keeps all its cake holds (main: 339.24 -> 339.09) |
| alum | step 19: the bath's ice, g | 46.07 | 44.36 | Stage 515 (47.18), then Stage 508 (main: 72.87 -> 70.59); 44.5 to 45.3 at finer steps, before 508 |
| magnesium_oxide | step 10: the flare, C | 2911 | 2862 | Stage 533 |
| magnesium_oxide | step 17: the crucible, C | 424.96 | 418.71 | Stage 533 (419.11), then the boil's fix (main: 418.58) |
| heating_curve | step 10: the cubes, C | 8.31 | 12.06 | Stage 532 (main: 12.80) |
| freezing_point | step 14: the bath's ice, g | 24.26 | 23.87 | Stage 485, by its size (main: 28.85 -> 28.54) |
| freezing_point | step 14: the frozen tube, C | -3.32 | -0.19 | main's, the stage not traced (-0.03 at steps x 0.1) |
| copper_cycle | step 12: the drained funnel, C | 60.83 | 61.10 | main's, the stage not traced (61.49 at steps x 0.1) |
| precipitate | step 6: the beaker's water, g | 70.00 | 69.98 | Stage 485, by its size |
| titration | step 10: the flask's pH at its first lasting pink | 7.171 | 7.123 | the boil's fix: 0.0018 g of water at the end point |

**On the merge with Stages 509 to 552 and Torch's 514, 523, 531 and 535** (the Bunsen burns its gas: Stage 514). Two rules,
the user's (2026-12-17): a moved reading is recorded without asking where main moved the same reading the same way, by at
least as much, when the other stage landed; the rest is shown. `mountain` stood wholly by the rule. `precipitate`, `hydrate`,
`carbonate`, `dumas` and `heating_curve` moved by it or as main did within the reading's resolution; the fifteen below also
moved otherwise, the largest such of each. All, the two sessions (the demo's as `demo`; the pressure's flask water 0.84 ->
1.56 uS/cm, main's 0.80 -> 1.45: the flame's carbon dioxide in the room) and the two tutorials' steps approved (2026-12-17).

| Experiment | Reading | Approved | Now | Main's, before -> now |
|---|---|---|---|---|
| boiling_point | the water left, g | 76.22 | 86.40 | 80.18 -> 87.66 |
| boiling | the beaker's water, g | 197.86 | 194.08 | 198.58 -> 195.19 |
| rate | step 9: the hot acid, C | 58.89 | 64.30 | 60.80 -> 65.60 |
| quota | step 14: the beaker, C | 34.83 | 37.42 | 30.60 -> 32.70 |
| magnesium_oxide | the crucible, dry, C | 418.71 | 400.96 | 418.58 -> 401.52 |
| antacid | pH at the first lasting pink | 9.259 | 9.064 | 9.349 -> 9.208 |
| alum | the bath's ice, the crucible dry, g | 4.60 | 3.22 | 34.60 -> 33.30 |
| ammine | the bath's ice, dry on the suction, g | 333.65 | 333.72 | 339.09 -> 339.14 |
| mixtures | step 11: the half's water, g | 3.705 | 3.726 | 3.853 -> 3.846 |
| specific_heat | the cylinder at the boil, C | 25.01 | 24.63 | 23.29 -> 23.14 |
| vacuum, vapour | the flask's water, the air boiled out, g | 97.982 | 97.952 | 99.273 -> 99.270 |
| copper_cycle | the drained funnel, C | 61.10 | 60.64 | 69.13 -> 69.30 (61.50 at steps x 0.1: "Open") |
| solubility | b7 as b8 heats, C | 29.58 | 27.18 | 31.78 -> 32.29 |
| demo | the flask as its oxide's wait ends, C | 100.95 | 63.95 | 101.01 -> 59.08 |

**After the balance's fix, on Stages 555 and 558.** Every reading of every experiment and both sessions stayed within its
resolution of those approved but one: `magnesium_oxide`'s dry crucible, 400.95 -> 400.63 C (main 401.52; its step ends as it
is dry and past 400 C). `dumas`'s pace is 2,599 steps at 100x's cap, 2,254 on main, 15 % more (4,291 for 4,158 at 10x's): its
cause not traced, likely its steam on the glass. Both approved (2026-12-17). No other experiment with a pace record is over
its margin.

**Two tutorials on Stage 514's burner.** `demo`: Stage 514 puts the flame out at 95 C and waits for the last microgram of
oxide. Here the flask, its steam condensing on its walls, cools the faster (some 4 K a minute for 2.8), holds 2.4 g of oxide
at 95 C, and is cold with 0.05 g left: over 5.5 hours for main's 20 minutes. Waited for to 0.1 g (some ten minutes), the
rest goes as the flask boils for its distillate, whose water the condenser keeps (35.7 g; the crystals as pure). Tried and
dropped: the flame out at 0.4 g of oxide: it boils the water off at some 5 g a minute, and a free run that sees the mark a
third of a second late at 600x lost 15 g. `solubility`: the 8 g beaker's flame is its micro-burner wide open, at least
93 %; at Stage 514's 88 % 1.9 g never dissolved. The other three at their least (25, 55, 85 %) dissolve all.

Stage 514's second fix (a reaction has stopped after two readings with nothing moved, not one) closes an item open here: the
demo's crystals, at their balance on 150 s steps, told "growing" up to three times. They tell it once, and the demo's test
asks for one again.

The largest move of each, by cause, against main before 316:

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
| solubility | step 12: b7's crystals, g (regrown as it cools: its walls hold 0.64 g of its 12 g of water; b8's flame 0.95 -> 1.15 %; each beaker must come hotter before its last crystal goes, a third longer on the flame: a person's run 78 -> 103 minutes) | 0 | 3.07 | 307 |
| gravimetric | step 21: the crucible, C ("dry" now its walls too, in the oven's air: the whole run 3,743 s of the lab's) | 88.38 | 87.49 | 8.8 |
| sulfate | step 21: the crucible, C (the same: 3,753 s) | 89.28 | 88.24 | 10 |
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

**Made again on Stage 490's merge (the user's approval, 2026-12-15).** Stage 490 melts ice on its pieces' own area and
gives each piece's heat at rest by its share of the liquid. On this stage's records the same eight experiments moved as
moved there, and no other past its resolution. Six moved by what they did there, to a resolution or so (charles's ice +0.17 g,
thermometer's +0.09, ammine's +0.05, the freezing mixtures' salt +0.11, magnesium_oxide's flare -3.0 C). Two do not add:

| Reading | Before both | 490 alone | This alone | Both |
|---|---|---|---|---|
| alum step 26: the bath's ice, g | 35.17 | 35.98 | 4.15 | 6.04 |
| heating_curve step 12: the ice's beaker as its ice goes, C | 0.66 | 6.14 | 2.99 | 5.16 |

alum's bath, its ice nearly gone, stands at 0.19 C for 0.07; a warmer bath should draw less heat and dew from the
room, which would keep the gram more (not traced). heating_curve's is read at the moment the last ice goes, on the
steep of its knee.

## Open

- **Dew under a pixel, against its drops resolved.** Where the drops are smaller than a pixel they are read as a mist by
  their mean; the same glass read by rays an eighth of a pixel apart, each drop a lens, is the lighter. Over the violet
  vapour in front of the cold flask's floor (`cold_flask`, half scale) the two are 5 to 19 apart on the eye metric, so a
  zoom through the drops' size may change the glass's look. `resting_lab.6` holds the crystals behind with the dew out.
- **The ice bath's steps (`converge.5`), Stage 490's.** In guided steps of a second the ice's melting asks for three times
  the extent to its balance, is cut there, and asks for the less at the next step: the bath goes between two states 0.013
  K apart. Salt on ice, stirred, against 1/120 s: on main (309110b77) 0.31 of a resolution at 120 s, 1.34 at 124 s, 1.62
  at 150 s; with this stage 1.08 at 120 s, 0.39 at 121 s, 1.57 at 150 s. At fixed steps of 1/30 s to 0.5 s both
  stages converge alike. The test's bound is 1.25 until the melting is fixed, then 1 again (the user, 2026-12-16).
  Fixed by Stage 567 (`docs/TDD_567_NEARING_A_BALANCE.md`), the bound 1 again.
- **The back face's coat is not drawn.** The texture is on the face toward the eye; the far wall's drops would be seen
  through the vessel, turned by it. A second plane, read after the vessel's crossing.
- **Flat mode** (`ui_flat.cpp`, no compute) draws a coat as each ring's face tinted by its mean stop (found by
  `flat.9`: every body painted): no drops, no crystals.
- **A drop that slides.** Past the hold the lab runs the excess off at once; the texture's drops grow on past 1 mm
  rather than one in a while sliding down and sweeping a track. The user's (2026-12-14): a later stage, its state
  designed properly (a sliding drop is state the texture's closed form does not hold).
- **A fourth drop over a place.** Only the three largest are composited; where four overlap within their edges the
  fourth's share is dropped (a speck, rarely).
- **An emptied vessel's last film** (TDD_509's Open item): copper_cycle's funnel as the dish has cooled, normal pace
  against steps x 0.1 (measured by Stage 556's session, which dropped that stage for this one; 2026-12-17): 36.36 C for
  34.89 on main through Stage 522 with Stage 548, 36.16 for 35.78 here. Of the 0.38 C left most is the wait, not the film: 60 s
  into the cooling the two agree within 0.09 C, and the dish nears its 20.5 C at some 0.003 C/s, so 0.01 C of it moves the
  wait's end by 4 s. Not traced: the funnel as it has drained reads 60.64 C for 61.50, the other way; its last 7 mg of
  water have gone by then at normal pace, and with short steps not yet.

## Next
