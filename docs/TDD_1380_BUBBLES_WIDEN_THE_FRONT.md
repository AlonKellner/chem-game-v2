# Stage 1380: the bubbles that cross a front widen it, at a bubble column's axial dispersion

After Stage 1357 the front between a boiling beaker's two layers widened as it boiled, by molecular diffusion alone:
0.07 mm to 0.56 mm in the user's play, still a line on screen. The user's words (2026-12-25): "the most expected thing is
for the gradient to grow larger as the two liquids diffuse more and more". The inbox's request (q1396's follow-on): one
width grown by an effective diffusivity, molecular plus eddy, held to a cited dispersion coefficient at its source's
conditions, and a person-paced test that the drawn front grows visibly, in pixels, while it boils.

## What a player sees, and when

The user's procedure (`data/benches/layers.json`: the burner under the beaker, opened full) played at a person's pace,
the kernel's own numbers (a probe of each frame, 2026-12-25):

- **For about the first two minutes** the lower layer heats from 27 °C to 100 °C from its floor. Its bubbles are born at
  the floor and collapse 0.4 to 2 mm above it, in liquid still under its boiling point (Stage 1192's subcooled
  collapse); none reaches the front. The lower layer entrains the upper (Stage 1192: Deardorff, Willis and Stockton),
  so the boundary moves, but the front between them stays at its molecular width, some 0.07 to 0.5 mm: a sharp line.
- **In the last 15 s or so** (frames 6828 to 7751 of the play) the lower layer boils through and its bubbles cross the
  front: it widens from 2.7 px to 12.1 px drawn (its half-width 0.07 mm to 18.6 mm in the kernel), then the two layers
  are one.

That is the physics as the lab models it. Entrainment's interfaces are found sharp in the literature (a mixed layer
eroding a stable one), and no source gives the thickness of one a heated layer's convection erodes; none is modelled
(GAME_SPEC §20 `front_widened_by_bubbles_alone`, Open below).

## The law (`src/strata.cpp`, GAME_SPEC §6 A front between two layers)

Where the gas rising through a column crosses the interface under a layer in a step (Stage 1192's `rose`), its
superficial velocity there is u_G = n R T / p / (A dt), A the column's cross-section at the interface. The front's eddy
diffusivity is the smaller of:

- **Kato and Nishiwaki's axial dispersion** (1971, eq. 11, read from their paper): u_G D_T / E_L = 13 Fr / (1 + 6.5
  Fr^0.8), Fr = u_G / √(g D_T), D_T the column's diameter (a beaker's from its cross-section), the holdup factor
  (ε_G / ε_G*)^α taken as one (`axial_dispersion`; `data/flow.json` `kato`).
- **What the bubbles' work pays for.** A step of density Δρ widened to an erf front of variance σ² has more potential
  energy by g Δρ σ² / 2 a square metre; dσ²/dt = 2K. The bubbles' work in the two layers, ρ g u_G h each (Stage 1192's
  `bubbled`), at the blend's MIXING_EFFICIENCY (Linden's 0.2), pays for K = 0.2 u_G (ρ₁h₁ + ρ₂h₂) / Δρ. A stable step's
  density difference is what holds the dispersion back: a small one lets it run at the column's rate, a large one
  holds the front to what the work can lift.

The width is one parameter, as before: the front's age grows by dt (D̄ + K) / D̄ in place of dt, D̄ the two layers'
dissolved matter's mole-weighted D (Stage 909's, as a landing's thickening, Stage 704). A step that crosses no gas
grows it by dt alone. **FP1** (§18) takes the eddy growth as a landing's thickening is taken: the age it grew to, less
the step, is recorded (`Simulation::thickened_`), and the step's own dt is what FP1 holds it to past that.

## The tests

- **The law at its source's conditions** (`test_blending.cpp`, `measured: a bubble column's liquid axial dispersion is
  Kato and Nishiwaki's`): their 12.2 cm column, air and water, u_G 2 to 7 cm/s, against their Fig. 6 (E_L read from it:
  some 130, 150, 165, 190, 215 cm²/s). The limit, set before the run: within 25 % (their Fig. 7's scatter about eq. 11
  some 30 %; the holdup factor dropped under 20 % at these speeds). The law: 130, 140, 150, 159, 177 cm²/s, the most
  18 % under (at 7 cm/s, where the dropped holdup factor is largest).
- **The drawn front grows** (`test_layers_boil_user.cpp`, `layers boil drawn front`): the user's procedure, frames of
  1/60 s for five minutes, the front's drawn spread read from the scene's band table (Stage 955's l, in pixels at the
  view's scale). The limits, set before it was read: from the first frame the bubbles cross the boundary, the front
  drawn grows by 2 px at least, and never narrows by more than its 2 % rounding. Played: 923 frames of crossing from
  frame 6828; 2.7 px to 12.1 px; it never narrowed.
- Stage 1357's (`layers boil front`: 0.071 mm to 18.6 mm, never narrowing; `layers boil surface`) and Stage 1192's
  (`test_layers_boil_line.cpp`: one layer after 2.84 s) pass unchanged.

## Records

Checked on the runners (`make verify-check`, `make sessions-check`): 102 of the 103 experiments and both sessions the same,
digest for digest. **oxygen_chlorate** moved within its resolution (121 readings, the most by 0.0017 of it: the oxygen
its melt gives off crossing its layers' front): its record made again (`make verify-record ID=oxygen_chlorate`).

## Open

- **A front eroded by a heated layer's convection** (§20 `front_widened_by_bubbles_alone`): no cited thickness. The
  inbox (2026-12-25): leave it open until a source gives one; a cited photograph or measurement of a heated two-layer
  interface becomes its gate.
- **The holdup factor** (ε_G / ε_G*)^α of Kato and Nishiwaki's eq. 11, taken as one: the lab holds no gas holdup's
  correlation. Some 20 % at 7 cm/s.
