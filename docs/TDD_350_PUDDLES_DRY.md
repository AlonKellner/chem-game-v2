# Stage 350: puddles evaporate (T-LIQ-4, part 3)

GAME_SPEC §11 The floor and its puddles; the roadmap's T-LIQ-4 (R-LIQ-4). Stage 265's Open ("A puddle does not
evaporate"), the user's choice of the next stage (2026-12-09: "Puddles evaporate").

## 1. What changes

### The law

A puddle has no air of its own. A vessel's liquid evaporates into the gas over it, in its own cell, and that gas
leaves by its mouth. A puddle's cell is elastic, as large as what it holds, so an exchange edge to the room's air would
draw that air into it without bound (Stage 265). What leaves a puddle goes straight to the room's air instead, at a
sessile drop's rate: diffusion through still air from a cap of the puddle's radius. Hu and Larson 2002 (J. Phys.
Chem. B 106, 1334), eq. 19:

    ṅ = π R D (c_s − c_∞) (0.27 θ² + 1.30)

Their finite elements against Picknett and Bexon's exact solution (1977) agree to under 1 % on average, for θ from 0 to
π/2. The law is exact at both ends: 2π R D Δc for a hemisphere (eq. 20) and 4 R D Δc for a flat disc (eq. 21). Read
from the paper (NASA NTRS 20020063555, the grant's final report, which reprints it): §5.1 and Figure 9.

- **The angle** is the cap's of the puddle's radius and thickness, `2 atan(h/R)`. A small drop is a cap and this is its
  angle; a pancake is near the flat disc. So one law runs from a drop to a puddle with no switch (R-LIQ-8).
- **Each volatile species** of its liquid has its own rate: water to steam, ethanol to its vapour, and so on, each by
  the table's fast change of phase from that liquid to one gas. c_s is the vapour's concentration over the liquid at
  the puddle's temperature: the pressure at which that change of phase stands still at the puddle's activities.
  c_∞ is the vapour's concentration in the room's air at the air's temperature.
- **D** is the vapour's diffusivity in air, from the table (`gas_diffusion`), at the mean of the two temperatures.
- **Either way.** A negative c_s − c_∞ condenses the air's vapour onto the puddle. This happens on a puddle colder than
  the air's dew point, and on salt water whose water activity is under the air's humidity.

### The lab

`Lab::Impl::follow_puddles`, after the merges, runs once a step, between steps. For each puddle with liquid:

- the rate of each volatile species from the state at the step's start (Stage 213's rule), times the span of the step
  just run, made into whole quanta;
- held to what the puddle holds (going) or to what the air holds (coming);
- moved by one `transfer` between the puddle and the room's air, through an edge made for it a moment, as a merge's is.

The energy moved is the vapour's enthalpy at the source's temperature. Leaving, that is the puddle's, so the puddle
pays the heat of evaporation. Coming, it is the air's, and the puddle gains that heat as its new liquid settles.

A puddle with no liquid left keeps what was dissolved in it, a residue in its cell (still `used`). A puddle with nothing
at all is free, as before.

## 2. Sources

- The law and its coefficients 0.27 and 1.30: Hu and Larson 2002. They go in `data/surface.json`, with an entry in
  `data/sources.json`, a row in `docs/DATA_SOURCES.md`, and a gate test at the paper's own conditions.
  - The source: Figure 9's drop, water at 25 °C, H = 0.38, R = 0.95 mm, h₀ = 0.364 mm, D = 26.1 mm²/s,
    c_v = 2.32×10⁻⁸ g/mm³.
  - What the source states: eq. 21 within 3.6 % of the experiment, and FEM within 1.3 % of Picknett and Bexon in drying time.
  - The test: the law at those numbers gives eq. 19's rate and eqs. 20 and 21 at their ends. Integrated with its contact
    line pinned, it gives a drying time within the source's 3.6 % of eq. 21's.
  - The lab's own water at the same conditions: its D (NIST TN 2279's 0.254 cm²/s) and its saturation give a rate
    within 4 % of the paper's numbers.
- Water vapour's diffusivity and every vapour's: `species.json` (Stage 50, 99, 129); saturation from the table's
  thermodynamics (Stage 256).
- Still air: a simplification (§20, `data/simplifications.json`). A real puddle a few centimetres wide in a room evaporates
  faster, by its own convection and the room's draughts.

## 3. Records

To be judged: pressure (a bottle's burst into a puddle) and dumas (a bath's drops on the floor) hold puddles. Their
water now leaves the floor for the room's air over the run.

## Open

## What was done

| Phase | Work | State |
|---|---|---|
| 350.1 | Spec (GAME_SPEC §11), this TDD; the source read (Hu and Larson 2002, Figure 9's conditions) | Done |
| 350.2 | The law in `lab/surface.hpp` (`sessile_rate`), its coefficients in `data/surface.json`, sources, DATA_SOURCES row; its gate test at the source's conditions | |
| 350.3 | The lab: each puddle's volatile species to and from the room's air each step; a residue kept; tests (conservation, a puddle dries, ethanol first, cooling, condensation onto salt water) | |
| 350.4 | The screen: a puddle shrinking smoothly as it dries (a person-paced test at a fast clock) | |
| 350.5 | §20's simplification; records judged; CHANGELOG, ARCHITECTURE; the commit gate; the user's look | |
