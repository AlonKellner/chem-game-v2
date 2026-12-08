# TDD 313: A flame's fields, at rest (Stage 313)

T-LIQ-6 part 1 (R-LIQ-6, R-LIQ-8). GAME_SPEC §12.5 (A flame's fields), §20 (`balloon_seen_only`). The plan: the
texture effects' stages, 313 to 317, approved by the user 2026-12-08 ("Approved, proceed with Stage 313"), the flame
in two stages (313 its fields at rest, 314 its flicker). The user asked at the same time for later stages for heat
shimmer over a flame and for a flame spreading under a vessel's floor, both animated deterministically at every
timestamp with no simulation at run time: Stages 319 and 320 (roadmap T-LIQ-10, T-LIQ-11; numbers agreed with
session 1f).

**No behaviour changes in the lab**: a flame's heat, its temperature and what it does to a vessel are as they were.
`ItemView` gains `burning` (a spirit burner's burning, a share of its wick's rate: what its zone burnt over the last
step), which no digest reads. The picture changes where a flame is.

## 1. The design

### The solver (`lab/flame_field.hpp`, `src/flame_field.cpp`; build time: `chem_flamegen`)
- An axisymmetric buoyant jet at low Mach number on a staggered grid: u and w on the faces; the mixture fraction Z,
  the soot Y and the pressure at the centres. The grid is 6 cells a bore's radius, 5 radii wide, and twice Roper's
  height of the stream high (16 to 48 radii).
- The gas: Burke and Schumann's temperature T(Z), lean and rich branches meeting at the adiabatic temperature with
  the corner smoothed. Its density is the ideal gas's at T with the mixture's molar mass. Viscosity and diffusivity
  go as T^1.7.
- Each step:
  - Z and Y are carried by MacCormack's semi-Lagrangian step (limited to the neighbours' range), and Z is diffused
    explicitly.
  - Soot forms where the mixture is rich past `soot_phi` and hot, and burns where it is lean and hot.
  - The density follows from Z. Its change is the flow's divergence (the expansion), left off in the top fifth (a
    sponge).
  - The speeds are carried the same way, viscous and buoyant (g (1 − ρ) / ρ).
  - Dodd and Ferrante's constant-coefficient projection solves the pressure directly: a DCT-IV up the domain (closed
    at its floor, open at its top) and a tridiagonal solve across it (open at its side).
  - The step is 1.5 cells of the fastest flow.
- A Bunsen's stream: methane and its primary air (the valve sets both: gas from a fifth to all of 600 mL/min, air
  0.85 of the stoichiometric times the valve).
  - Past methane's rich limit (phi 1.68) its premixed inner cone burns the stream at once. The stream leaves as
    Burke and Schumann's rich branch's products, as hot as that and as fast as it expands.
  - The inner cone is an analytic shell where Poiseuille's profile's speed normal to it is the laminar flame speed.
    Its light goes as that speed, ramped to nothing short of the rich limit.
- A spirit burner's stream: ethanol's vapour at its boiling point, at its burning's share of the wick's rate
  (Spalding's, as `flame::wick_kg_s`).
- Settled 0.3 s, then averaged 0.4 s. The light's cycle is read from its mean-crossings after a 4 ms smoothing.
- The rungs are solved on threads (`std::thread`, one a rung); the whole build takes some 55 s of wall time (200 s
  of CPU) and runs only when `data/flame.json` changes. Everything is in `chem::portable`'s math and IEEE operations,
  so it is deterministic on every machine.

### The channels and the ladder
- Four channels:
  - the inner cone, integrated along the line of sight;
  - the mantle: exp(−(ln phi / 0.25)²) times the scalar dissipation 2 D |∇Z|²;
  - the soot: ρ Y times Planck's ratio at 600 nm against 2000 K;
  - the hot gas: 1 − ρ.
- Each is Abel-projected to columns, then resampled (4 × 4 a cell) onto 16 × 48 cells over the rung's box: where
  any channel's column passes 1 % of its most, a tenth more.
- A ladder per burner (`data/flame.json` "field": the Bunsen's valve 0.05 to 1, the spirit burner's burning 0.3 to
  1.35).
- Between two rungs the box is interpolated straight and each grid is read at the same share of its own box, so a
  shape morphs into the next. Below the first rung the first's shrinks to nothing; above the last, the last's.

### Drawn (`ui_compose.cpp`, `optics_scene.cpp`, `optics_pixel.glsl`)
- Up to three Cone bodies over the field's box share its grid in the images' buffer (768 vec4s a flame):
  - the mantle (`flame_mantle`, where the metals' light goes: Stage 82's `glow_add` and spikes);
  - the soot (`flame_soot`, by heat);
  - the inner cone (`flame_blue`), where it has one.
  - `MORE` holds the grid's start, 3, the channel plus 4 times the long-wave channel plus one, and the pixels of
    path a unit of column.
- `thing_at` reads the column bilinearly between the cells' centres, and the rest of a Cone's shading is as it was.
  The field read sits in `thing_at`, which the layer's outline and the parts read; no tracing site has it.
- **Soot by heat** (`OpticsBody::thermal`): its visible absorption is its emitter's light over Planck's law at its
  temperature, both against the room's white (Kirchhoff's law). The pass's emission at a body's temperature, θ (1 −
  e^(−a L)), is then the emitter's own light where the soot is thin (to 0.02 %), no more than a black body's where it
  is thick, and it darkens what is behind it.
- **Long-wave**: the mantle body reads the hot-gas channel with `flame_blue`'s grey gas (`field_lwir_row`, times
  `field_lwir_factor`), and the soot body its soot with `flame_soot`'s.
- **The calibration** (`flame_field::look`): each channel's light, by luminance against the cone it replaced (Stage
  82's `match`), and by what is bright of it: the 95th percentile of its columns on the grid against the cone's chords
  on the same grid. So it does not depend on the size it is drawn at.
  - at the ladder's reference, the mantle is as bright as the cone's blue;
  - a Bunsen's inner cone is 1.5 times that;
  - the soot is as bright as the cone's soot at its sootiest;
  - the hot gas's long-wave is as bright as the cone's (the thermal camera reads a pixel's).
- **Size**: every flame at its true size. `flame_rect` is the field's box, so `flame:` and a hand's hit follow it. A
  Bunsen's flame wide open is some 5 cm of light and 8 cm of box. Its visible part ends just under a tripod's gauze,
  and its faint top passes through what stands there (Stage 320 spreads it).
- **The flat tier**: each channel's outline, where its column passes a sixth of its most, in its emitter's colour
  with the metals' light added (so a flame test shows flat too). The mantle is drawn translucent under the rest.
- **The spirit burner's parameter** is rounded to 0.5 % of its wick's rate: a step's burning moves by less, and a
  pixel keeps its history while its flame is the same.

## 2. What was found on the way

- **The prototype's top boundary** pulled 9 m/s through the domain. Fixed by the sponge (no expansion in the top
  fifth), no backflow at the top, and a domain twice Roper's height.
- **The mantle's window in Z** lit the open jet's core. It is a window in ln phi now.
- **Four cells a radius gave flames 0.6 of Roper's height**: numerical diffusion. Six give 0.75 to 0.88 for the
  Bunsen (generation 16 s → 55 s). Eight would cost some 2.4 times more again (Open).
- **Soot as first calibrated** (forming from 1350 K, past phi 2) left a Bunsen blue from a third open. The rich side
  of Burke and Schumann's temperature falls to the cold stream's, which leaves a partly premixed stream's rich core
  cold. From 1100 K and past phi 1.8, a Bunsen is yellow closed, yellow-tipped a third open and blue from half open.
- **Calibrated by its totals** (each channel's light summed over its box, the cone's), the mantle was all but
  invisible on the room's wall at half open. At first the flame was drawn at 0.45 of its size. On the GPU at the
  whole bench's view a Bunsen's flame was then a sliver some 2 px wide, so the flames are drawn at their true size.
  The totals then spread the same light over five times the area, so the calibration is by what is bright instead.
  Its most is one cell at the bore's rim (calibrated by it, the mantle vanished); its 95th percentile is not.
- **A long-wave row must name an emitter** (`chem_datagen`): soot's own emitter `flame_soot` (the bands of
  `flame_sooty`), whose long-wave row is its soot without the gas.
- **The scene stands while the view moves** (`view_moving`): a test that zooms must let the view settle before it
  reads a changed scene.
- **The pre-land's full gate found what the fast tier does not run.**
  - **O2's bound** (what a pixel carries is no more than what came in or was emitted) had counted no light given off
    by heat. Nothing before soot was hot enough to matter, since nothing under 500 K emits in the visible. It now
    counts each body's light by heat: Planck's law at its temperature, or its parts' hottest (1 − e^{−aL} is no more
    than 1). It also counts a field's longest path, its channel's most over the grid times its scale; the
    calibration holds the 95th percentile to the cone's chord, so the most may pass the box's width.
  - **A flame at its true size reached a crucible on a triangle over it.** The flame names before items
    (`name_at`), so where a lid was put on the crucible, the recorder read the flame. A flame is now pointed at
    where nothing stands over it (`flame_open`): its box up to the lowest bottom of what stands in it. The tripod
    and the burner stand on the bench and do not cut it. A probe's drop reads the same box.
  - **The optical shader's RESAMPLE pass** grew 4 % in instructions and 10 % written out, from the field read in
    `thing_at` (`tools/pass_budget.json` written again).

## 3. What was measured

| Rung | Stoichiometric height | Roper's | Puffing | Cetegen and Ahmed's |
|---|---|---|---|---|
| Bunsen 0.05 | 27.5 mm | 31.3 mm | 12.6 Hz | 15 Hz |
| Bunsen 0.15 | 30.0 | 39.9 | 12.0 | 15 |
| Bunsen 0.30 | 38.3 | 50.9 | 11.3 | 15 |
| Bunsen 0.45 | 45.8 | 59.4 | 11.5 | 15 |
| Bunsen 0.60 | 55.8 | 65.1 | 12.9 | 15 |
| Bunsen 0.75–1.0 (inner cone) | 50–53 | — | steady | — |
| Spirit 0.3 / 0.65 / 1.0 / 1.35 | 9.5 / 13.5 / 19.5 / 26.0 | 9.5 / 20.5 / 31.6 / 42.7 | 44 / 25 / 17 / 15 | 19.4 |

- A sweep of 400 steps along each ladder: no channel's light moves by more than 1.4 % of its most in a step.
- Soot by heat at 2000 K against the same soot as an emitter: 3.3465 against 3.3471 of the room's light over the wall.
  A hundred times as much soot at 900 K passes 1.2 % of the wall behind it.

## Open

- **The grid is not converged**: the Bunsen's flames are 12–25 % short of Roper's, and the spirit burner's up to
  38 %. Eight cells a radius would cost some 2.4 times the build's 55 s.
- **The spirit burner's small flames puff fast** (44 Hz at 0.3 of the wick's rate). A small laminar flame should
  stand still. It matters at Stage 314, when the flame moves.
- **Soot is calibrated, not modelled**: a rate where rich and hot, burnt where lean and hot. A sooting model
  (acetylene's growth and oxidation) is beyond this stage.
- **Sodium's line reversal**: the metals glow in the mantle (Stage 82's lines spread over nanometres) and do not absorb.
  Kirchhoff's absorption for them needs their true widths (hundredths of a nanometre), which the pass's line cuts do
  not resolve.
- **A flame that meets a vessel's floor** passes through it (Stage 320).

## What was done

| Phase | What | State |
|---|---|---|
| 1 | The solver, the ladders at build time (`chem_flamegen`), the field read at a parameter | done |
| 2 | The pass: a field's Cone, soot by heat (Kirchhoff), the long-wave rows | done |
| 3 | The screen: the flame's bodies, its box, the spirit burner's burning; the flat tier's outlines | done |
| 4 | Gates: Roper, Cetegen and Ahmed, methane's flame speed, the wick; the sweep; the calibration; soot by heat | done |
| 5 | Docs: GAME_SPEC §12.5, §20; DATA_SOURCES; sources.json; ARCHITECTURE; roadmap rows (and 319, 320) | done |
| 6 | The commit gate, the GPU's pictures (O4: the same visible pixels as main's, TDD 294's shots, none in a flame) and cost, the golden records, the pre-land (CI's full gate); the user's look | done (signed off 2026-12-08) |
