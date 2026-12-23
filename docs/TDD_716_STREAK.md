# TDD 716: what a stream brings drawn as a streak where it lands (Stage 716)

GAME_SPEC §11 (What it brings, where it lands), §18 SM1, §20. The blend time's third part (T-SEP-15), the inbox's
question 197, answered on the user's behalf (2026-12-22): "C. A now: the streak drawn from where the arrival landed,
fading over 697's blend time (stirred, or driven by the arrival's own landing power), in closed form, with no digest
moved. Keep the SM1 time-series test, and show the starch blue and the indicator pink at the sign-off; the user judges
the look. B becomes a roadmap row beside T-SEP-16": T-SEP-17, a kernel-held unmixed share (the user prefers the
simulationist way everywhere).

## 1. What is drawn

What a stream brings mixes in the lab at once by its own landing (Stage 51; Stage 697's TDD §3: a rule landing it as a
layer was tried and changed nothing). The screen draws it before it has:

- **Where**: a cone about the vessel's axis from the surface to the floor, the stream's width at the surface (its flow
  over its speed, as it last landed), widening as a round jet whose flux grows by what it entrains. Ricou and
  Spalding's Q / Q0 = 1 + 0.32 x / d0 (the kernel's `jet_entrains`, Stage 51) with a top-hat jet's momentum held
  (Q = π b² u, M = π b² u²) gives b = Q / √(π M): its radius grows 0.16 of the way down. No new number.
- **How much**: in the cone the stream's share of what is there is 1 / (1 + 0.32 d / d0) at d cm down, as the running
  jet carries it. What has landed and is yet to blend fades as Stage 697's law has a blend: 1 − 0.05^(t / θ) blended
  after t s of the lab's, θ by the stirrer as it turns or by the landing's own power (its kinetic energy a second, the
  stream's width as the stirrer's), the shorter. Under what the running jet holds, its share is that much less all
  down the cone (a drop's; a stream's as it fades). Each landing comes in over `ARRIVE_S` (Stage 666's 0.3 s).
- **Its colour**: the kernel's. `Lab::mixed` mixes the stream's liquid (the cell it leaves from) and the liquid it lands
  in (its top's) at the stream's shares 1, 1/4, 1/16, 1/64, 1/256 (`STREAK_SHARES`), takes each to its balance by the
  solve that settles a cell (`Simulation::speciation`, Stage 161) at the liquid's temperature, and gives each as a
  layer; it changes nothing (the digest and the stamp held, tested). The shader draws a place by the two mixes about
  its share, by their absorbances (an absorbance is linear in what absorbs); a share under the last's as the last at
  its share of it. The mixes are taken again each half second of the screen's clock while a streak is drawn.
- **Read** as a split vessel's other side is (Stage 112): by the cone's share of the ray's chord through the liquid,
  each taken as a circle's about the axis. A split vessel draws none.

So a base's drop is pink where it lands in an acid with phenolphthalein, and gone as the flask blends it, while the
flask as a whole stays acid (its readings are the whole vessel's, q176 A).

## 2. Closed form

What has landed is held as one amount at a lab's second, and each landing still coming in apart; between two of the
lab's steps the amount at any frame is that amount times 0.05^(Δt / θ), plus each landing's smoothstep share of its
volume times its own fade. A step folds what has come in into the amount, at the step's θ; a change of θ (the stirrer
started) changes its rate from there, never its value. A load, or a clock set back, clears it.

## 3. Measured

`test_streak.cpp`, a flask of 60 mL of dilute sulfuric acid (0.2 mmol) with phenolphthalein, short of its end point,
under a burette of 0.1 M base, stirred: the burette opened half a second (0.087 mL landed, stream 1.4 mm, θ 8.2 s
stirred, 18.9 s by its landing):

| | pink (red and blue over green, its liquid's most) |
|---|---|
| before | 0.131 |
| at the most | 0.405 |
| 15 s after | 0.131 (as before) |

SM1: no frame changed the liquid's colours by more than 0.13 of the 0.58 the streak's coming and going changed them
(every frame of the first two seconds; the fade after is a closed form of the lab's time).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 716.1 | The lab: what lands counted, its blend times, `Lab::mixed` | done |
| 716.2 | The screen: the streak's closed form, the scene's set, the shader's cone | done |
| 716.3 | Tests (the lab's count and mixes; the streak's look and SM1); docs | done |
| 716.4 | The gate, the walk of the titrations, the look (the starch's blue, the indicator's pink), the sign-off | rejected (§5) |
| 716.5 | The plume's solver (`lab/drop_plume.hpp`, `drop_plume_solve.cpp`): 3D (q257), then about its axis (q273) | done |
| 716.6 | Its table at build time (`chem_plumegen`: 18 drop runs, 64 across x as fine down x 4 bands x 48 ages, packed; cached and shared as the flames' rungs, `make plume-fields`) | done (solved on the runners) |
| 716.7 | The lab's drop numbers; the screen: each drop by its age, a vessel's drops summed, its bands coloured by the kernel's mixes; the cone dropped | done |
| 716.8 | The shader: a liquid's plume grid read by its bands; tests (SM1, the look), docs, the sign-off | in progress |

## 5. The user's look and the plume (q241, q257)

The user, at the look (request 241, 2026-12-22): "It looks quite silly and bad. If we're going for this, I think we'll
need textures of colored drop plumes slowly mixing, simulated like we simulated the flames, and then displayed. It should
then fade slowly as the color mixes into the liquid itself. The animation should give the feeling that a drop actually
diffused into the liquid. It could either have realistic non symmetric swirling, or idealistic perfectly symmetrical
plume, either case - it should look like the fluid simulation of a plume, should come in smoothly and fade out smoothly,
and even maybe overlap with the plumes of other drops." The cone is dropped; what the lab gives (what lands, from which,
its blend times, `Lab::mixed`) is kept.

The design (question 257, a prototype's pictures; the inbox, provisionally on the user's behalf: B, the colour by the
kernel's mix in share bands): a three-dimensional solve at build time of a drop landing in a liquid, a few seeds a rung,
kept as what a view through the vessel sees at each age:

- **The solve.** An incompressible flow on a staggered grid in a box (free-slip walls; the surface flat), the drop's
  liquid a share weighing by its density's excess (Boussinesq), carried in flux form (MUSCL, Heun's rule: none made or
  lost, a test holds it to 1e-9), the flow by MacCormack's rule (limited), an exact projection (cosine transforms across,
  a tridiagonal down). The drop starts just under the surface, moving down at the speed its landing gives its ring.
- **What is kept.** At each age, four share bands' columns along the line of sight (hats in the log of the share between
  the knots 1, 1/4, 1/16, 1/64; under the last its share of it), on a 48 x 96 grid across the box's width and down it.
- **The colour.** Each band's mix is the kernel's (`Lab::mixed` at the knots): a pixel's light is taken by each band's
  mix over its column. The pink fades by itself where the drop is diluted past what neutralises it.
- **The screen.** Each drop by its age (the lab's clock, a closed form); a vessel's drops summed into one grid (overlaps
  add); a stream is drops at its rate. Eased in over 0.3 s (Stage 666), out over its last frames.


### 5.1 What the drop's ring starts at, and what it is held to (sources found, 2026-12-22; read at 716.6)

- **A ring forms** below a Weber number U (rho D / sigma)^1/2 of about 8 (Hsiao, Lichter and Quintero 1988, Phys. Fluids
  31:3560, doi:10.1063/1.866872, abstract): a 3 mm water drop under about 1.2 m/s, every burette's and pipette's.
- **Its speed**: Peck and Sigurdson 1995 (Exp. Fluids 18:351, doi:10.1007/BF00211391, abstract): a 2.6 mm water drop at
  We 23.2 and 16.6 (about 0.80 and 0.68 m/s) makes a ring of Re_D about 320 to 390, some 0.13 m/s, about a sixth of its
  landing speed; Saylor and Grizzard 2004 (Exp. Fluids 36:783, doi:10.1007/s00348-003-0760-4, full text): 3.6 mm drops
  falling 4.8 to 46 mm, rings past 100 mm/s, oscillating with the drop's shape at landing. A drop set down at rest:
  v0 = (6 sigma / (5 rho r))^1/2 from its surface's energy (Buah-Bassuah et al., arXiv nlin/0512011, full text).
- **Its spread**: a ring's radius grows with its depth, alpha = dR/dz: 0.012 +- 0.003 for a ring with no weight, 0.24 +-
  0.05 for a miscible turbulent thermal, buoyant rings between, rising with the Richardson number (Landeau, Deguen and
  Olson 2014, JFM 749:478, doi:10.1017/jfm.2014.202, full text). The gate: a solved drop's alpha within that range, by
  its Richardson number.
- Not found: a measured time for an indicator's colour to vanish; laminar thermals of 0.1 to 1 % excess.

### 5.2 The plume as built (the inbox's q272, q273, q277, on the user's behalf, 2026-12-22)

- **About its axis, not 3D** (q273; the user: "I'm fine with losing the swirls... The important part is the realism...
  This is just a visual effect... how much is worth it?"): a 3D solve at a usable resolution was minutes a drop and
  soft; side on, the axisymmetric drop reads as the 3D one does (`axi_vs_3d.png`), in seconds.
- **At 19 cells a drop radius** (the user, on `axi_vs_3d.png`: "The third (bottom) option is actually the best looking
  one... it's the kick it needs. Also, there's a semi-swirls visible at the first frame, it's cool"): 86 s a run here.
- **Kept at 64 x 192 over the half width** (q277): 32 x 96 blurs the first frame's semi-swirls (`grids.png`). 4 bands x
  48 ages (log-spaced), 8-bit, 2.4 MB a run raw; only 9 % of a frame holds anything, so packed some 8 MB in all.
- **What is run** (self-similar: lengths by the drop's radius a, times by sqrt(a / g')): the buoyant Reynolds number
  sqrt(g' a) a / nu at 8, 25, 60; the ring's start over sqrt(g' a) at 3, 15; the floor 8, 16, 32 radii down: 18 runs.
  Each drop takes the run nearest it when it lands (in the logs of the three), and keeps it: nothing it shows jumps.
  Streams (a starting jet, 12 runs) as the next stage if they would hold this one up (the inbox allows it).
- **Played**: each drop by its age (the lab's clock), a vessel's drops summed, coloured by the kernel's mix in each
  band; varied a little per drop (mirrored, stretched a tenth, leaning; declared); clipped at the vessel's wall; stirred,
  carried round at the stir's rate and aged to 697's blend time (declared). Dropped: 3D, the splash and crater, a jet's
  air, immiscible and viscous liquids, the stirred flow solved.

### 5.3 How it is built and played (Stage 716's last commits)

- **The solver's cost.** The pressure's cosine transform down was a dense sum (nz^2 a column a step); a mixed-radix FFT
  (Makhoul's DCT through one complex FFT, every radix summed in a fixed order, the twiddles `chem::portable`'s) makes
  the same frames (to float's last bit at the sheet's drop) 2.3 times faster; one thread or four the same bits.
- **The table.** `chem_plumegen` keys each run by the text of `drop_plume_solve.cpp`, `drop_plume_pack.cpp`,
  `drop_plume.hpp`, `chem/math.{hpp,cpp}`, the data's `solve` and the run's own numbers; what only the play reads is in
  `drop_plume_table.hpp`, apart, so it solves nothing again. A run packed: each band's column a level 0 to 255, its
  square the share of that band's most (finer where it is faint), zeros' runs counted; base64 in the built include.
- **The store.** `tools/flame_fields.py` serves both: `Kind` (the generator, its data, its cache's and store's names,
  its shard's flag), `--kind plume` for the plumes (`make plume-fields`, `make plume-share`; the actions pull both).
  A run given to the Mac's keeper is now read as started (it said `pushed` only of one pushed at once).
- **The play.** The lab says what a plume is solved by as the last landing was (`plume_numbers`): drops (its tip
  dripping, not streaming), a drop's volume, its landing speed, g' from the two liquids' densities, the liquid's
  kinematic viscosity and depth. The screen notes each step's landing as a drop (all of a step's drops one plume),
  its run the nearest in the logs of its three numbers; at each frame each plume is read between its run's two frames
  about its age, its lengths by its radius (stretched by its own twentieth), its depth so its run's floor is the
  vessel's, leaning by its own little, summed on 48 x 96 over the liquid; it comes in over ARRIVE_S of the lab's time
  and fades by the blend time and over its run's last fifth. The scene puts the grid in sets of the vessel's own after
  a head row (its size, where it lies, the four mixes' sets); the shader reads its four columns between the cells, each
  over the ray's chord through the liquid, as that band's mix's share of the ray (`Wet::plume`, `plume_w`).
- **What it costs the pass.** The shader's budget (`tools/shader_budget.json`) moves by the plume's read: 61 lines of
  code, two functions (`axis_cm`, `band_level`), `step_pixel` written out 1.2 % longer (394,408 to 399,182). The
  stirrer's vortex changes the picture over its first seconds of turning (some 7 s), so the look test lets it settle
  before the drops: its frames then change by at most 0.16 of the plume's whole coming and going.
