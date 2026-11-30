# TDD 98: Paths of any shape, and wide bores (Stage 98)

## The request

The plan the user approved on 2026-11-28 (tubing as a vessel) left three things for "Stage 98, any time after
97", and the user chose it as the next stage on 2026-11-30 (Stage 99's liquids wait on another session's Stage 108):

- **Wide bores**, where the lighter passes the heavier within the bore (Stages 95 and 97 hold plug flow: right
  for water and air in bores under about 5 mm).
- **Flexible tubing** as a hanging chain between two ports, hung again as its items move, replacing Stage 79's
  `tube` between two syringes (an edge with a conduit and no volume, drawn as eight flat bars).
- **A helix**: a Graham condenser's coil, the tube inside a jacket that is itself a vessel.
- Inertia in a tube (a manometer that swings), "if wanted": not built. The user left it to this session's
  judgement (2026-11-30: "Make a decision about inertia, use your judgement"); the decision and its reasons are
  under Open.

## Phases

| Phase | What | State |
|---|---|---|
| 98.1 | This document; `docs/DATA_SOURCES.md` rows ("A long bubble's rise in a tube"); the law in the core (`chem/conduit.hpp`: `surface_tension`, `bubble_froude`, `bubble_least`, `bubble_rise`; its numbers in `data/flow.json`), held to its sources (`test_measured.cpp`: Viana's own values to 2e-4, White and Beardmore's water within 7 %, Zukoski's, Dumitrescu's, none under Bretherton's bore, IAPWS's table) | Done |
| 98.2 | GAME_SPEC §6 (Tubes: the lighter passing the heavier); the core's tube: the liquid over a lighter slug falls through it at that rate (`src/tube.cpp`, in `tend_tube` before its parting), gravity's work for it (`Fell`, Z1, which fires on a row corrupted). `test_tube.cpp`: 10 cm of air under 40 cm of water in a 12 mm tube rises at the law's 9.5 cm/s (its foot at 19.0 cm after 2 s, at the top after 4.2 s), gravity gives the water's `m g h`; in 4 mm it stands; the other fifteen tube cases as they were | Done |
| 98.3 | The lab: a tubing's bore a choice (`tubing {bore_mm}`: its glass by the stock's proportions, `glass::tubing_of`), the widest laid tubing's outside for what lies over what; the screen's button pressed again: 12 mm. `test_tubing.cpp`: a 12 mm siphon started by a syringe's pull fills (a hand pulls faster than its bubble rises), runs out in under 4 s to the higher beaker's heel, and breaks with each leg's water its own beaker's; the picture's path with 24 mm bends; laid wide by clicks | Done; no experiment of its own (Open) |
| 98.4 | Flexible tubing (the user, 2026-11-30: "Real tube"): `World::bend_tube` (a tube's path changed for another of its length), `tubing::hanging` (a V, a loop, along the floor), the lab's hose between two syringes' nozzles (`lay_hose`, `take_hose`, `follow_hoses`: hung again as a syringe moves, off by itself past its reach); in the view (`TubingView::flexible`), the save and the digest; no flat bars where there is one. `test_tubing.cpp`, `test_syringe_lab.cpp` (two tests rewritten for what a hose of air between two syringes of water does: Found) | Done |
| 98.5 | A helix: a condenser's coil in its jacket | Not in this stage (the user, 2026-11-30: "Own stage later": it changes the demo's condenser and its golden records) |
| 98.6 | §20's row, CHANGELOG, `docs/ARCHITECTURE.md`; the commit gate with every entry of its tier (2026-11-30), the hoses' picture on the GPU, the pre-land; the user's eye and sign-off | Done; signed off by the user (2026-11-30): "Approved, merge and proceed. Let's keep the 12 mm tubing" |

## Wide bores: what was read (2026-11-30)

Symbols: `U` the bubble's rise speed, `D` the bore, `Fr = U / sqrt(g D)`, `Eo = g ρ_l D² / σ` (the diameter's;
Bretherton's `ρ g r² / σ` is a quarter of it), `R = sqrt(D³ g (ρ_l − ρ_g) ρ_l) / μ`.

**The rise speed in a vertical tube** (Viana, Pardo, Yánez, Trallero and Joseph 2003, J. Fluid Mech. 494, 379–398,
doi:10.1017/S0022112003006165, eq. 23 with eq. 18; read in full with its data appendix; the explicit form as
Funada et al. 2005 print it, Int. J. Multiphase Flow 31, eq. 1.3):

    A = 0.34 / (1 + 3805 / Eo^3.06)^0.58
    B = 31.08 (1 + 778.76 / Eo^1.96)^0.49
    C = -1.45 (1 + 7.22e13 / Eo^9.93)^0.094
    G = -1.0295 / C
    Fr = A / (1 + (R / B)^C)^G

Fitted to 262 experiments (R from 0.014 to 36 500, Eo to 2107), "almost all" within 20 % and most within 10 %;
stated for Eo over 6 (the 19 points under it left out for their scatter). Its limits: Fr = 0.34 for R over 200 and
Eo over 40 (Dumitrescu's 0.351 and Davies and Taylor's 0.328 beside it). Values from it, to hold the code to:

| Eo | R | Fr |
|---|---|---|
| 6 | 10 | 0.004121 |
| 6 | 1000 | 0.066143 |
| 10 | 1 | 0.001357 |
| 10 | 100 | 0.121715 |
| 10 | 10000 | 0.145626 |
| 20 | 50 | 0.178952 |
| 40 | 10 | 0.074866 |
| 40 | 200 | 0.310870 |
| 100 | 1 | 0.009390 |
| 100 | 10000 | 0.339373 |
| 1000 | 100000 | 0.339998 |

**Where a bubble does not rise at all** (Bretherton 1961, J. Fluid Mech. 10, 166–188, its abstract: none where
`ρ g r² / σ < 0.842`, with no contact angle; so Eo under 3.37; Hattori's 3.36 and White and Beardmore's "under 4"
beside it, through Viana). For air in water at 20 °C: a bore of 5.00 mm. Seen: Zukoski's 5.08 mm tube of water
stands when upright; Lamstaes and Eggers (2017, J. Stat. Phys. 167) see none at a radius of 1.9 mm and a steady
rise at 2.9 mm. The correlation above does not come to nought there (0.024 at Eo 3.37; 0.050 at 5.09 where White
and Beardmore measured 0.0157): between 3.37 and about 7 it needs its own treatment.

**Measured, water** (White and Beardmore 1962, Chem. Eng. Sci. 17, 351–361, as Viana's appendix table A2 gives
their figure 1: R, Eo, Fr): (1693, 5.086, 0.01565), (1892, 5.895, 0.03755), (2154, 7.01, 0.07368), (2316, 7.722,
0.08937), (2608, 9.044, 0.1167), (3970, 15.84, 0.2346), (7177, 34.88, 0.3171), (11060, 62.11, 0.3295), (16840,
108.8, 0.3357), (30100, 236, 0.3438). Zukoski's table 1 (1966, J. Fluid Mech. 25, 821–837; exact): water in 6.95 mm,
22.2 mm/s (Fr 0.0849); water in 10.55 mm, 79.6 mm/s (0.2475); ethanol in 6.95 mm, 66.5 mm/s (0.2546); ethanol in
10.55 mm, 104.6 mm/s (0.3253). Others through Viana's table A1: water in 9.9 mm 63.16 mm/s (Dumitrescu), 12.3 mm
99.8 mm/s (Davies and Taylor), 20 mm 148.5 mm/s (Dumitrescu). Between 5 and 8 mm of water the sets differ by up
to half again at one Eo (the speed is steep in the bore there).

**Aslant** (Zukoski 1966, eq. 6, stated for Eo 5 to 40 and over 15° from level): the speed at an angle is the
upright one and a part that depends on the angle alone, in his units `w = U / sqrt((Δρ/ρ) g a)` (`Fr = w / √2`),
given as a curve (his figure 9; read by eye, ±0.01): at 7° −0.02, 12° +0.02, 20° 0.053, 30° 0.094, 45° 0.107, 60°
0.087, 70° 0.048, 75° 0.026, 80° 0.007, 90° 0. A tube that holds its bubble upright lets it go aslant: his 5.08 mm
tube of water stood upright and level and moved between about 20° and 80°; Marcotte et al. (2024, arXiv:2404.17934,
eq. 3.11) give the least `ρ g r² / σ` that moves as `0.54 [1 + 0.5 (π/180)² (α − 48)² + (π/180)⁴ (α − 48)⁴]`,
`α` in degrees from level (0.842 upright, 0.54 near 48°). **Level, in a closed tube, nothing moves** (no drive;
Zukoski's level speeds are of a tube draining at an open end). For large tubes Bendiksen (1984, Int. J.
Multiphase Flow 10, 467–483; his 1983 report read) adds a level part and an upright part, `0.54 cos θ + 0.35 sin θ`
with Benjamin's level value; it is wrong where surface tension matters (for a 10.6 mm tube of water at 45° it gives
0.63 where Zukoski measured 0.32).

Not verified (read only in later papers that print them inconsistently, not used): Jeyachandra et al. 2012,
Moreiras et al. 2014, Lizarraga-Garcia et al. 2017, Weber et al. 1986.

## Wide bores: the design

- **The law** (`chem/conduit.hpp`, pure): `bubble_rise(bore, slope, ρ_l, ρ_g, μ, σ)`, m/s along the tube.
  Upright it is Viana's `Fr(Eo, R)`, and aslant Zukoski's part is added, both times a factor that brings it to
  nought at the least Eo that moves at that slope (Bretherton's 3.37 upright, Marcotte's aslant):
  `1 − exp(−((Eo − Eo_c) / 2.7)²)`, the 2.7 fitted to White and Beardmore's four water points under Eo 8 (a
  calibration, in `data/sources.json`). Under 15° from level the whole falls in proportion to nought at level.
  With the lighter fluid's density for `ρ_g` it is the law for one liquid passing another too.
- **In a tube** (`src/tube.cpp`, each step before it settles): at an interface where the lighter slug lies under
  the heavier along the path's rise, a volume `U A dt` of the heavier falls through the lighter (its film down
  the wall): it is moved into the lighter slug's cell, and the step's own parting (Stage 95) puts it under the
  lighter as a slug of its own, or with the alike slug that lies there. No more in a step than the heavier slug
  holds, or than would bring the two past each other. Gravity gives what falls its fall, from the heavier slug's
  middle to the lighter's lower end, as heat where it lands (Z1's row).
- **What it leaves alone**: bores where `Eo ≤ Eo_c` (the game's 4 mm tubing with water: 2.2): to the bit as before.

## Found

- **A tube taken off left a void that held nothing** (`take_tubing`, Stage 97's): a span of water alone, moved out
  with all its cell's energy, left a span with no energy; put in order next to a span of gas, the two became one,
  and the gas, taking the void's room, paid `P_atm V` it had never worked for: the world's entropy fell (T2,
  1.7e-4 J/K, under hands at random on two syringes of water and their hose). A span left with nothing now holds
  the room's work on all of it, from the mains (as the renderer's session's fix on its Stage 117 gives a gas left
  beside a liquid: taken here word for word, so that the two merge).
- **A hose's water into its sealed syringes at take-off squeezed their gas with no work done** (T2 again, 5.6e-4
  J/K): the first design put what a hose held into the syringe at each end. It runs out onto the bench instead, as
  from any open end.
- **A saved slug of water under a hand's push did not load**: a builder asks that a rigid cell's liquids fit, and
  a pressed slug's span is less than its water takes unpressed (and a row's empty cell has no span at all). A
  saved tube's cells are built with their spans as saved (`World::Builder::set_slug`).
- **Two tests of Stage 79 and 94 no longer said what happens**, with the user's "Real tube": pushing and pulling
  two syringes of water on a tube took the same force (an edge with no volume); now the push meets the hose's bore
  and takes a hand's most, 79.8 N, the pull 33 N. And two syringes nine squares apart ran down by the water's weight
  through a tube that held nothing: 30 cm of hose does not reach nine squares, and at six they stand until the
  hose is full, then run until the high one is empty. Both rewritten to hold what the hose does.

## Open

- **Inertia: decided against, for now.** What it would show: a U-tube that swings before it settles (water in
  30 cm of 4 mm tubing: a period of 0.8 s, all but damped out in one swing; mercury, or a 12 mm bore: many
  swings), a siphon that takes a moment to come up to speed, water hammer. What it would cost: a state of motion
  for every slug in the closure's solve, and its kinetic energy an account of the ledger of its own (a column at
  0.3 m/s holds 2e-4 J, a thousand times what T2 lets pass), in the code the adaptive steps (Stages 116, 117) are
  reworking now. Every reading the planned instruments give is taken at rest, where the model is right without
  it, and in the bench's narrow tubing of water the motion is nearly dead-beat anyway. The place to take it up is
  with columns of mercury (Stage 102), where a manometer that does not swing would look wrong.
- The screen's 12 mm tubing stays (the user, 2026-11-30: "Let's keep the 12 mm tubing").
- No experiment shows a bubble rising by itself: nothing on the bench puts air under water in a tubing but a
  siphon breaking (a tubing cannot be filled by hand, nor closed at an end). A wide siphon's break shows it in
  passing.
- Surface tension is water's for every liquid until Stage 99 (mercury's, ethanol's: each liquid its own).
- A bubble's own shape (its nose, the film about it) is not drawn: the picture is slugs with flat interfaces.
- Air coming in at a tube's end against the liquid going out (a wide tube upside down over a dish, a bottle's
  glug): the falls are between a tube's own slugs only.
- The lighter is a gas or a void: one liquid passing another (oil up through water) waits for liquids of their
  own (Stage 99); the law takes the lighter's density already.
- Level runs of a wide bore: the lighter does not spread over the heavier (no stratified flow in a tube).
- Zukoski's part for the angle is read by eye from his figure, and stated for Eo 5 to 40.
