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
- **Newton at a turn.** Where the whole step lowers nothing, the slopes are mended by what the step found
  (Broyden's update: `slopes += (found - told) went^T / went^2`) and the step is taken again whole, three times at
  most; then the first step's halves, as before.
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

(Phases 100.4 on: to be written as they are built.)

## Phases

| Phase | Topic | Status |
|---|---|---|
| 100.1 | Data: mercury's angle of contact with glass, water's capillary constant; sources and gates | Done |
| 100.2 | The pull in the interface's law, the surface's reservoir, a tube's mouth, Y1; the older tubes' closed forms | Done |
| 100.3 | The lab: fine tubing on the bench, the experiment `capillary` | Done |
| 100.4 | A thermometer as a vessel: a bulb and a sealed capillary, its glass's expansion, its scale, its reading | |
| 100.5 | Its picture, its place in a vessel, its experiment | |
| 100.6 | Documents, the commit gate and the pre-land, the user's sign-off | |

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
