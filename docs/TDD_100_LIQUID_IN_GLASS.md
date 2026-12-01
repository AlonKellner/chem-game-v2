# TDD 100: Liquid in glass (Stage 100)

GAME_SPEC §6, Tubes ("A liquid's end pulls"); §18, Y1. Of the plan the user approved on 2026-11-28 ("Stage 100:
liquid in glass": a thermometer that is a vessel, a capillary's pull).

## Design

### A liquid's end pulls (the core)

- **The step.** Where a liquid slug ends against a gas or a void in a tube, the interface's law (Stage 95) has one
  term more, `pull = 4 σ cos θ / D`, toward what is not liquid: at rest `P_a − head_a = P_b + head_b − pull`. `σ` is
  the slug's liquid's surface tension (Stage 99: each liquid's own), `cos θ` a datum of each liquid on glass
  (`contact_glass_deg` in `data/liquids.json`; none: it wets glass). A cell's liquids' pull is their mean by volume
  (`cell_liquid_wetting`).
- **Energy.** The side the interface moves toward is given `pull × volume` more than the other side gave. It
  comes from a reservoir of work, the surface's, made with a world's first tube as gravity's is, an edge to each of
  the tube's cells. Nothing new is held in a cell: the wall's surface energy is the reservoir's.
- **A tube's mouth.** What comes in at an end unlike the end slug begins as a ghost (Stage 95), whose interface
  with the end slug pulls as any other (a ghost is a liquid's end if a liquid comes to it). What leaves is a
  crossing, and a crossing is held back (never driven) by a meniscus where a gas leaves into a wetting liquid, or
  a liquid that does not wet leaves into a gas. So at a mouth with a liquid outside and a gas inside one thing
  moves at a time (the liquid in under the pull, or the gas out over it), and with a gas outside and a wetting
  liquid inside there is a band, the pull wide, in which nothing moves: a pipette holds its liquid.
- **Where a liquid cannot stand.** `tend_tube` parts a liquid where its own pressure is under what would make gas
  of it. Under a meniscus a liquid stands its pull under the gas beyond it and is in no way boiling: the test is
  against `limit − pull`.
- **The solver.** Newton's slopes are taken by differences, each stepped "toward where its residual sends it" and
  no further than a quarter of the way to a neighbour's pressure. With weights in a crossing's drive (a droplet
  riding in the gas at a mouth) a crossing turns about where its drive is nought, which may be a hundred-thousandth
  of a pascal from where it stands while the pressures are nine apart: a node at such a crossing is now stepped
  away from the turn (its taker's pressure down, its giver's up).
- **A droplet at a mouth.** Where the tube's end slug is a gas and a liquid stands outside, the meniscus is
  between that gas and that liquid: the gas, and any droplet riding in it, leave over the outside liquid's pull.
- **Newton at a turn.** Where the whole step lowers the residuals to no less than a quarter, the slopes are mended
  by what the step found (Broyden's update: `slopes += (found - told) went^T / went^2`) and the step is taken again
  whole, three times at most; the best landing is gone on from; where none lowers anything, the first step's
  halves, as before.
- **Where a solve begins.** A node of liquid with no gas begins where it would rest against a neighbour that gives
  (a gas, a span with nothing in it, an open end), not at its state's own pressure (`close_group`, before the
  solve: the nodes that give are placed, then outward across interfaces by their rest and across links at the
  neighbour's pressure). A liquid with room to spare is not one that gives: cooled, it stands at nothing, where no
  slope says anything.
- **A liquid node's tolerance** has a quantum of its liquid's volume in it; **a brim-full vessel gives all it holds
  at any port**; **a new slug at a tube's end needs three cells to spare** (`close_group`, `cross`).
- **The step's guide takes a tube's cells as one** (`Simulation::guide_after`: as a column's layers), and
  **conduction runs a network only as far as leaves every sealed cell, by its own state, within the temperatures
  the network began with** (`Simulation::conduct_heat`).
- **A world is built with a tube's void in it** (`World::Builder::build`: a span with nothing in it has no
  temperature and holds its span's energy).
- **A void's energy.** An interface's work next to a void is `(P_atm - P) V` of the void's new span less what it
  holds (less the surface's work where the void is the slug the surface gives to).
- **A slug shorter than half its bore** rides in its neighbour as soon as a step is applied (Stage 95 left that to
  the next step's ordering).
- **An end open to the room** has its port where the tube ends (`Link::mouth_z`), not at the room's air's own
  height.

### Capillary tubing in the lab (phase 100.3)

- **Its glass.** `bore_mm` from 0.5 (`glass_tubing.sizes.bore_least_mm`; it was 2). The wall stays a millimetre at
  least, so a fine tube is mostly wall (a real capillary's is); its bends are two bores and no tighter than its own
  outer diameter. The screen's button offers the stock's, then 12, 2, 1 and 0.5 mm in turn (`offered_mm`).
- **What it says.** `TubingView` has `column_cm` (the liquid in it), `rise_cm` (its liquid's end over the surface
  of the vessel its first end in a liquid is in) and `dips`. A tubing's id is an item to a condition: `column_mm`
  and `rise_mm` are quantities (a check, a report's truth, the notebook). Chosen or pointed at, a tubing has a
  readout: its bore, its length, its liquid, and how its liquid stands by the liquid around it.
- **A vessel's height** for a tube's end is its inside floor's (`set_heights`).
- **The experiment** `capillary`: a bench whose `setup` lays three tubes of 2, 1 and 0.5 mm standing in a 250 mL
  beaker of water (dyed with 0.02 M permanganate: a thread a millimetre across is seen), each from 9 mm over the
  floor to 12.5 cm over it. Read the rises; drag the beaker away; read what each keeps (the step waits for the
  finest, which takes the longest).
- **Its picture.** `tubing::pictured` gave each vessel's stretch of a tubing half its length at most, which is for
  a tubing between two vessels. With one end free the vessel's stretch is all it needs.

### The thermometer

- **In the core** (phase 100.4, `native/tests/test_thermometer.cpp`): a bulb, a rigid sealed cell brim-full of
  mercury; a stem, a tube joined to it at its foot and closed at its top, the mercury's thread in its first span and
  a void over it. Nothing of it is a rule for thermometers: the bulb's mercury, warmed, presses into the stem
  through the tube's mouth, and the thread's end is where the mercury's volume over the bulb's puts it.
- **Its glass** is a plunger of the bulb's cell held at `V_20 (1 + 3 a (T - 20 C))`, `a` borosilicate's 3.3e-6 /K
  (`docs/DATA_SOURCES.md`), set each step from the bulb's temperature; its work is the mains', as a hand's. The
  stem's bore stays as it is.
- **Its heat**: the bulb's through its wall; each stretch of the thread through the stem's glass, a thick cylinder,
  `2 pi k L / ln(r_o / r_i)`, set each step by the stretch's length (a stretch's time constant is then 0.05 s
  whatever its length).

- **In the lab** (phase 100.4; `native/game/src/lab_thermometer.cpp`, `native/tests/game/test_thermometer_lab.cpp`):
  glassware `thermometer` (a bulb's profile with no mouth given it, and its stem's numbers); an item whose cell is
  the bulb (rigid, sealed, a column with a plunger as a syringe's is, brim-full of mercury at the bench's
  temperature) and whose stem is a tubing it owns (`Tubing::stem`, `from` the item: laid by `lay_stem` after the
  world is built, or where a supply is taken to; it follows its item as a hose follows its syringes, `follow_stems`).
  Each step `set_stems` fits the glass (`fit_glass`: the plunger's target from the bulb's rings' temperature) and
  sets each stretch's conductance to what is about it at its height (the edges made as they are needed, found
  again from the world's in a lab loaded). Its scale's marks are `thread_at` at the two points (its filling's
  volume over the bulb's, at the pressure the mercury stands at), kept for the kind; `reading_c` is its thread's
  end between them, the thread being the mercury that reaches up from the bulb.
- **Its guards and its screen** (phase 100.5): `untube`, `stir` and `attach` refuse it; `standing()` leaves its bulb
  out; a broken or retired one's stem is taken off at the next boundary (`follow_stems`); the pointer takes it by
  its stem (`Ui::item_at`), its readout says what it reads, its stem is no tubing to the screen (`tubing_at`).
- **The experiment** `thermometer` (`data/benches/thermometer.json`, `data/tutorials/thermometer.json`): read in the
  room; stood in ice water until it reads under 0.5; stood in water at 60 C until it reads over 50; each reading
  recorded.
- **Its picture** (looked at on the GPU, `build/thermo_play.json`): on the bench its bulb is a small mirror and its
  stem a rod of glass; stood in a beaker its stem is traced within the beaker as far as its rim and in front of
  it above (its bend there two of its own outsides: with a fine bore's own 2.3 mm that stretch could not be made
  of glass 3 mm thick, and was missing). Its thread and, in a bath, its bulb are not drawn: Open.
- **Not yet**: its stem drawn while it is in Supplies or carried (its bulb alone is), its divisions.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 100.1 | Data: mercury's angle of contact with glass, water's capillary constant; sources and gates | Done |
| 100.2 | The pull in the interface's law, the surface's reservoir, a tube's mouth, Y1; the older tubes' closed forms | Done |
| 100.3 | The lab: fine tubing on the bench, the experiment `capillary` | Done |
| 100.4 | A thermometer as a vessel: a bulb and a sealed capillary, its glass's expansion, its scale, its reading | Done |
| 100.5 | Its picture, its place in a vessel, its experiment | Done |
| 100.6 | Documents, the commit gate and the pre-land, the user's sign-off ("Approved, land and proceed", 2026-12-01) | Done |

## Measured

- Water at 20 C in tubes dipped in a dish: 59.443, 29.721 and 14.861 mm over the dish's surface in bores of 0.5, 1
  and 2 mm (Jurin's `4 σ / (ρ g D)` with the model's own σ and ρ: 59.442, 29.721, 14.861); rise times radius 14.861
  mm² (Richards and Carver's measured 14.877, with the air's weight: 0.11 % over). The surface gave its pull over
  the volume filled, to 2·10⁻³.
- Mercury at 25 C: 10.072 mm under its dish's surface in a bore of 1 mm (`4 σ |cos θ| / (ρ g D)`: 10.072); into a
  bore of 0.2 mm 2.5 cm under the surface (3.3 kPa against the 6.7 its end asks), none.
- A tube of 1 mm lifted into the air: 2 cm of water stays; of 4 cm, 2.9444 cm is left (Jurin's 2.9443).
- The older tubes' closed forms with the pull: a front let into a level tube of 3 mm crosses 27 cm in 0.85 s (the
  law with the pull: 0.847; without it, 1.49); a barometer's water in a bore of 5 mm 10.0458 m (its vapour's 10.0395
  and the pull's 5.9 mm), its mercury 761.43 mm (763.45 less the 2.02 of its depression); a siphon started empty
  now shuts its air in with no drop let out, each leg's water its pull higher.
- The random hands (seven setups of 2400 steps): no solve left short; 45 solves by the nested one (main: 47).
- In the lab (`capillary`): water at 20 C stands 14.829, 29.658 and 59.316 mm over the beaker's in bores of 2, 1
  and 0.5 mm (Jurin's 14.861, 29.722, 59.443: 0.2 % under, the beaker's own surface having fallen by what the tubes
  took and the layers' heights being the lab's). The beaker away, the tubes keep 14.83, 29.66 and 59.32 mm; the
  0.5 mm tube's 94 mm runs down to that in some five seconds, the 2 mm tube's 50 mm within the first.
- The picture, a pixel on the 0.5 mm tube's thread (linear sRGB; the bench beside it 0.73 0.73 0.73): the
  brute-force truth 0.63 0.45 0.57 and 0.68 0.45 0.56 (the two pixels across it); the pass in single precision,
  begun on the standing scene, 0.69 0.43 0.61 and 0.68 0.42 0.58; the same pass run through the beaker's leaving,
  5 s after (the thread still creeping) 0.72 0.72 0.72, 15 s after (standing) 0.69 0.42 0.58. On the GPU the same:
  nothing 2 s after, the thread 22 s after.
- A thermometer in the core (a bulb of 0.62 mL, a bore of 0.3 mm): its thread's end 20.03, 100.01 and 180.47 mm
  up the stem in ice, at 50 C and in steam (the mercury's volume over the bulb's: 20.00, 99.98, 180.44; the 0.03 mm
  is the mercury at a tenth of the room's pressure), 1.60 mm a kelvin. With its glass growing: 20.03, 95.65 and
  171.75 mm, the thread showing 1.730e-4 /K of the bulb (mercury's mean 1.818e-4 less the glass's 9.9e-6, on the
  bulb and its thread). Its scale, the two points divided evenly, reads 49.84 C at 50 C (by the volumes: 49.84):
  mercury's expansion bends upward and this glass's does not (a real one's glass bends too, and its scale's error
  there is by both). From ice into a bath at 50 C through 1 W/K: 63.5 % of the way after its mercury's 1.176 J/K
  over that, 1.18 s, its thread 63.8 %.
- The solver on that thermometer (4200 steps through the three baths): 2654 solves left short and 133 s as Stage
  100's first commit had it; 91 and 20 s with the slopes mended where a step lowers nothing; 8 and 3 s with each
  stiff node begun at its rest; none and 2 s with the slopes mended wherever a step lowers too little.
- The thermometer in the lab (its bulb 0.590 mL): on the bench at 25 C it reads 24.89 C, its thread 55.98 mm up
  its stem (20 mm at the ice point and 1.444 mm a degree), its bulb at 11.9 kPa. Stood in still water at 5 C it
  reads 5.99 after five minutes (the water about its bulb 6.02, the vessel's mean 6.20); moved to water at 60 C,
  42.2 after 5 s and 55.81 after two minutes (its bulb 56.03: its scale's bend and its stem in the air); out on the
  bench, 51.1 after a minute and 35.2 after five. Saved in a bath and loaded: the same lab, and it goes on the
  same.
- The lab's cost with it. Its three tests (some 4700 s of the lab's time): 538 s of wall as first built; 127 with
  a cooled liquid no longer taken for a node that gives; 2 now. The first minute of its cooling on the bench, out
  of water at 60 C: 7816 steps and 30.9 s of wall; 8032 and 6.7 s with a liquid node told to a quantum; 56 steps
  and 0.02 s with a tube's cells one to the step's guide.

## Found

- **A gas left a tube into the liquid that was coming in.** With the pull on what comes in alone, a tube of air
  with its mouth in water had both at once for any pressure within the pull of the port's: water drawn in by the
  ghost's interface and air let out by the plain crossing, a new slug a step ("up to 8 slugs" where main had 4, and
  3 solves left short in the random hands' test). A bubble has the same meniscus to pass: the crossing out is now
  held back by the pull.
- **Newton's slope was taken across a turn it could not see.** (Above, "The solver".) In the random hands' test a
  syringe of air, the gas at its tube's mouth with a drop in it and the water beyond stood fifty tolerances from
  closed for 52 spans, the residuals smooth and linear a millionth of a pascal either side. With the step turned
  away, no solve is left short (the nested solves of that test's seven setups: 45; main's 47).
- **A slug's last quantum had no room.** A slug is closed to a share of its tube's volume, and what leaves one is
  counted down to whole quanta. A slug pushed out by a plunger (whose move is taken just as far as closes) ends with
  a span of 2·10⁻¹⁷ m³ and one quantum of water in it that needs a hundredth more: no state at the step's end (V2,
  then T3; the lab's random hands, seed 11, step 1308). The same waits for a liquid creeping in at a mouth by the
  quantum under its own pull. The tube's ordering would put such a slug in its neighbour ("no slug is shorter than
  half its bore") at the next step; the closure now does so as it applies a step.
- **A barometer's column was split at its top every step.** (Above, "Where a liquid cannot stand".)
- **Water ran in and out of a resting hose's mouths, and a second at rest took seven** (found at phase 100.3's
  gate: `lab_tests.syringe_lab.15`, two syringes of water on a hose of air, 218 s where it had taken under ten; the
  gate printed it over its budget at phase 100.2's commit too, and it was not read). Two causes, both the pull's:
  1. The water the pull drew into each mouth, a slug shorter than half the bore, rode in the hose's air as a
     droplet, and a droplet left "beside the gas" by the gas's pressure with nothing held back: out as fast as it
     came in, at every step, the surface's reservoir paying 72 Pa on each microlitre. Some of it dried into the
     hose's air on the way, which raised the air 0.8 kPa and sent it into one syringe by the billionth of a litre:
     the two plungers stood 0.7 µL apart and nothing was ever at rest. A droplet at such a mouth is now held by the
     meniscus as the gas is (above). At rest the hose holds 10 µL of water, 5 at each mouth, the plungers stand
     alike, and a step begins closed: 20 s at rest in 0.04 s (115 s).
  2. With the churn, each step's solve stood at a mouth's turn, and Newton left it to the nested solve: its slopes
     for the hose's air and for a syringe were taken on different sides of the turn (1.94e-8 and 1.56e-8 m³/Pa for
     the one link), its step was a thousand times too long, and the line search took a two-thousandth of it as
     "better", sixty times over. With the slopes mended by the step tried (above) the same state closed in six
     iterations, and a second at rest took 0.2 to 1.3 s before the first cause was mended (6 to 16).
  The core's test: a tube of air under water, both mouths in it, rests with water in it, its air the pull (71.98
  Pa; 71.97) over the water at its mouths, no interface moving and no nested solve in 300 steps (without the
  droplet's rule it holds no water). The random hands' seven setups: 57 solves by the nested one, none left short.
- **A void's energy ran away from its span** (the thermometer's first run in the core: T3 at its ninth step). An
  interface's work was its own move's, rounded to the quantum; a thread in a bore of 0.3 mm creeps by less than
  half a quantum's worth a step, so the void over it gave nothing while its span shrank. (And one that grew so would
  have been left under its span's energy: at a pressure of its own that nothing put there.) The work next to a void
  is now counted from what the void holds. The mercury barometer showed the other half of it: there the surface
  gives the void its pull's work as well (53516 quanta of 20282862 in a step), which is taken off.
- **A sealed slug of mercury overshot its bath by an eighth** (T1, in that test, with a conductance of 0.05 W/K on
  a slug half a millimetre long): a brim-full liquid warms at its volume while heat is conducted (its energy's
  slope there, an eighth under mercury's at its pressure) and takes its room afterwards. With a stretch's
  conductance by its own length, as the glass about it gives, a step warms it by a quarter of the difference and
  nothing passes its bath. Left as it is; the lab sets a stretch's conductance by its length.
- **Newton began megapascals from the answer** (above, "Where a solve begins"; 2654 solves left short). And,
  cooling, at nothing: a liquid cooled at its span has room to spare, its state's pressure the least there is, and
  the first rule took it for a node that gives (every third solve left to the nested one in the lab's bath).
- **A stem's slug was held to a seventh of a quantum of mercury** (2e-18 m³ of tolerance; above): Newton stood at
  seven tolerances, the residuals no smoother, in every span of a cooling thread.
- **A minute's cooling took 8000 steps.** The step's guide measures each cell's change of amount and temperature;
  a tube's slugs lie now in one cell of its row and now in the next, and a thread drawing back was at every step
  a slug that had lost a large share of itself. A tube's cells are one to the guide now, as a column's layers are.
- **With longer steps a stretch of the thread passed its bath by 0.004 K** (T1): a sealed slug warms at its volume
  while heat is conducted, and its energy bends there. Conduction now holds each network to what leaves its
  sealed cells, by their own states, within the temperatures it began with.
- **The bulb burst on its way from cold water to hot.** Its stem is sealed on at its top, and out of a vessel only
  what lies over a port's height left in a step: a sliver, for a brim-full bulb, so that warmed fast its mercury
  stood at 1.4 MPa with its mouth all but shut, and at the next step past the 2 MPa its glass holds. A vessel
  brim-full of liquid gives all it holds at any port. (Beside it: a new slug a step at the stem's mouth, the bulb's
  cold mercury coming to a stem already at the bath's temperature; a tube's row with fewer than three cells to
  spare now takes what comes into its end slug.)
- **A save with nothing over the thread was no world to build** ("every cell has a temperature"): a tube's void
  is let be.
- **Picked up, only its bulb went with the pointer** (the user, at the stage's look, 2026-12-01: "when I pick up
  the thermometer, only the liquid mercury moves with my cursor, but the tubing around it stays in place until I
  put the mercury down ... The whole thermometer should be picked up"). The stem was drawn from the lab's tubing,
  which the lab lays again only where the thermometer is put down; the bulb in hand is the screen's alone. The
  screen now draws a stem whose thermometer is in hand from where its bulb is drawn, on the hand's layer and in no
  vessel (`Ui::compose`); test: `thermometer ui: picked up and carried by hand ...` (from the bench and out of a
  bath, a frame at a time).
- **For one step it read 124.6 C**: a droplet its vapour left in what is over the thread. The thread is the mercury
  that reaches up from the bulb.
- **Newton went to and fro across a mouth** (above, "Newton at a turn": 212 Pa up, 119 down, each landing "better").
- **Every tube's end in a vessel was 2.6 mm too deep** (there since Stage 97; phase 100.3). A vessel's height was
  its foot's on the bench, while a port's height is reckoned over the vessel's inside floor: an end drawn 9 mm
  over a 250 mL beaker's inside floor was joined 9 mm over its foot, the base's 2.6 mm under where it was drawn,
  and the rises read 2.6 mm short of Jurin's. `set_heights` now gives the inside floor's height.
- **Three tubes in a beaker were not drawn below their middles** (phase 100.3). Each vessel's stretch of a tubing
  was capped at half its length, so a tube with more than half of itself in a beaker was cut in two inside it: two
  bodies of the beaker's complex a tube, six for three, and a complex holds four. The cap is now for a tubing with
  both ends in vessels.
- **A tutorial's check could not name a tubing** (phase 100.3): `the bench has no item t05`. A tubing's id is an
  item to a condition now.
- **An end open to the room was at the bench's height** (there since Stage 95). A tube's end joined to a vessel
  with no shape (the lab's room air, for every open end) had its port at that vessel's own height, nought: a liquid
  at an open end 10 cm over the bench was driven out by 10 cm of its own weight, as if the tube went on down to the
  bench (the lifted tube's 2 cm of water was gone in two steps). The port is now where the tube ends
  (`Link::mouth_z`).
- **One quantum of vapour is left in a barometer's eleven moles of water** after its top has parted: the test of
  "no gas in the column" asks for under 10⁻⁹ mol.

## Open

- **Mercury is not drawn in a tube, nor a vessel of it within another vessel's liquid** (found in phase 100.5; left
  to Stage 102, whose columns of mercury need both). Measured on the CPU, the brute-force truth beside the pass:
  across the thermometer's stem where its thread stands, in water, every pixel is the water's own (0.71 linear; a
  thread 0.3 mm across that no light crossed would take a third off the pixel it lies in), where across the empty
  stem above the glass's edges show (0.52 to 0.69). A tube's slugs are media light crosses, each with its liquid's
  bands (`ui_compose.cpp`: a slug a layer of the tubing's own glass); a metal's index is the body's alone, and a
  tube's body has none of its own. And the bulb, a vessel of mercury that is a mirror on the bench (0.34 to 0.56
  against the bench's 0.73), is the water's own colour where it stands in the beaker; so is a test tube of 100 g
  of mercury stood in a beaker of water (there since Stage 83: no test had one). Both tracers agree, so O4, O9 and
  O32 hold; it is the scene that has no mirror within a liquid, and no metal among a tube's slugs.
- **A fine thread is not drawn while it moves** (found in phase 100.3; the user's rule: a deep renderer problem is
  found, written down and left). The 0.5 mm tube standing alone showed neither its thread nor its glass on the GPU,
  7 s after its beaker was taken away. The cause, each link measured on the CPU's single-precision pass
  (`OpticsFrames`, which showed the same once it was run through the beaker's leaving, and not when begun on the
  scene as it stood):
  1. The thread is still moving: what hung under the beaker's surface runs out of a 0.5 mm bore in five seconds and
     creeps for ten more. Its end is given to the scene to a sixty-fourth of a pixel (13 µm), so the tube's content
     key changes at most frames (201 of 240).
  2. A pixel's kept beams hold through such a change only if it lies on rows their rays do not pass (Stage 33's
     rule, a tube's zone since Stage 96). A beam whose rays do not all go one way is kept with its rows as
     "everywhere" (`optics_pixel.glsl`, where a beam is kept: `b.one ? b.span : everywhere`), since what its
     corrections found came by rays that may go anywhere. Every pixel across a capillary is such a beam: its bore is
     0.6 of a pixel and its wall bends the rays beside it 170 pixels aside. So every pixel across the tube, along
     its whole length, is traced again at each frame the thread moves anywhere in it.
  3. A pixel traced again waits a frame for its first corrections (`beam_deferred`, Stage 33: the trace is the
     frame's cost). Traced at every frame, it never has them, and shows its fixed estimate alone.
  4. The fixed estimate of these pixels is the bench's own colour: 0.72 0.72 0.72 where the truth is 0.63 0.45 0.57
     on the thread and 0.60 to 0.71 on the bare glass. Where a pixel's middle ray meets the bore it has the thread
     (the 1 mm and 2 mm tubes; a 0.75 mm one; the 0.5 mm one laid a quarter of a pixel off the lattice, where the
     GPU drew it): the apparent bore, the glass's index times the bore, is 0.43 of a pixel at 0.5 mm, and a tubing
     laid on the bench's half squares has its axis on a pixel's corner, between two middle rays.
  Once the thread stands within a sixty-fourth of a pixel the corrections come and the picture is the truth's.
  What would mend it, for a stage of the renderer's: a pixel traced at two frames running takes its corrections
  at the second (at their cost: a rim of a liquid that changes every frame then pays a batch a frame); or a parted
  beam's rows as its own rays' and its corrections', so that a change elsewhere in the tube leaves it (the ghost
  of Stage 77 is what that rule guards against); or a fixed estimate that reads a part cut where its rays part.
  Until then: the experiment's last step waits for the finest tube, and a tubing's readout says where its liquid
  is throughout.
- A meniscus's shape (a cap of a sphere whatever the bore), hysteresis of the angle (mercury's sticks), the
  angle's change with temperature, a solute's effect on the tension, the step between two liquids (Stage 102), a
  vessel's own meniscus: GAME_SPEC §20.
- **Of the plan's Stage 100, not built**: a thermometer of dyed alcohol (no dye is a species); an air thermoscope
  (a bulb of air and an index of liquid: the tube and the pull are there for it); the constant-volume gas
  thermometer (with Stage 102's manometer). The thermometer's glass's own bend, its stem's glass's heat, and the
  solver's deep halving of a long step where the thread comes to the stem's top (the bursting test: 22 s).
