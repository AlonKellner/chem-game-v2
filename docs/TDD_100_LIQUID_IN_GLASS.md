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
- **A slug shorter than half its bore** rides in its neighbour as soon as a step is applied (Stage 95 left that to
  the next step's ordering).
- **An end open to the room** has its port where the tube ends (`Link::mouth_z`), not at the room's air's own
  height.

### The lab, the thermometer

(Phases 100.3 on: to be written as they are built.)

## Phases

| Phase | Topic | Status |
|---|---|---|
| 100.1 | Data: mercury's angle of contact with glass, water's capillary constant; sources and gates | Done |
| 100.2 | The pull in the interface's law, the surface's reservoir, a tube's mouth, Y1; the older tubes' closed forms | Done |
| 100.3 | The lab: fine tubing on the bench, the experiment `capillary` | |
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
- **An end open to the room was at the bench's height** (there since Stage 95). A tube's end joined to a vessel
  with no shape (the lab's room air, for every open end) had its port at that vessel's own height, nought: a liquid
  at an open end 10 cm over the bench was driven out by 10 cm of its own weight, as if the tube went on down to the
  bench (the lifted tube's 2 cm of water was gone in two steps). The port is now where the tube ends
  (`Link::mouth_z`).
- **One quantum of vapour is left in a barometer's eleven moles of water** after its top has parted: the test of
  "no gas in the column" asks for under 10⁻⁹ mol.

## Open

- A meniscus's shape (a cap of a sphere whatever the bore), hysteresis of the angle (mercury's sticks), the
  angle's change with temperature, a solute's effect on the tension, the step between two liquids (Stage 102), a
  vessel's own meniscus: GAME_SPEC §20.
