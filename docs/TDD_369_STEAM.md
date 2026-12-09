# TDD 369: steam over a mouth, and a cloud as a general mechanism (Stage 369)

The user's choice (2026-12-09): T-LIQ-7 next, "steam + general cloud, but prepare to have the rest as the next
stages". So this stage draws the steam a vessel's mouth sends out, through a mechanism any vapour, fume or smoke can
use: what a mouth sends (from the lab's state), a plume that carries it, the fog on its mixing line, and the picture
through the optical pass. Fumes (an acid's gas meeting the room's water), ammonium chloride smoke and magnesium oxide
smoke are T-LIQ-12 to 14: each adds its own chemistry to the same plume and picture.

**Bit:** a picture of the lab's state, derived and never state (GAME_SPEC §11 "Steam over a mouth"). No digest, record
or session moves: what a mouth sends is read from the state each frame.

| Phase | What | Status |
|---|---|---|
| 369.1 | What a mouth sends out (`Lab::cloud_into`): each gas at the kernel's exchange law, the boil's out-flow | Done |
| 369.2 | The plume (Morton, Taylor and Turner) and the mixing line's fog (`lab/cloud.hpp`) | Done |
| 369.3 | The cloud as a field: its box, its puffs, its 16 phases' transform; the pass's cloud (a cone's field read as haze) | Done |
| 369.4 | Smooth (R-LIQ-8's row), the pass against the truth, a person-paced screen test; the cost | Done |
| 369.5 | Fixes found on the way: a field's first body; a tall body's place in a zoomed view; a cloud with nothing drawn | Done |
| 369.6 | Docs, the roadmap's rows for the next stages | Done |
| 369.7 | The user's look and sign-off | Awaiting |

## 1. What a mouth sends out

`Lab::cloud_into` (`src/lab_views.cpp`) gives each vessel's `ItemView::cloud` (`cloud::Source`), only where its
mouth's edge is open, joins its cell to the room's air, and is no conduit (through a stopper's bore, the bore's radius).

- **Each gas** flows at the kernel's own exchange law at the state now: `mol/s = (D(T̄) c e.exchange + c_q
  e.convection) (x_a − x_b)`, with `c = P_atm / R T̄` and `c_q` the mean pressure's. Below the boil that is all.
- **At the boil** settling's own out-flow is added: `flows().grams[mouth, Settle] / flows_seconds()` over the cell's
  mean molar mass, each gas by its fraction.
- **A vapour** is a gas whose liquid (the same atoms, a liquid phase, not a wall) the table holds: water's is steam.
  Its saturation comes from the table's ΔH, ΔS and Δc_p of liquid to gas, `p_sat = 1e5 exp(−(h − T s) / R T)`: at
  20 °C 2339 Pa, IAPWS's to 1 % (`steam: the fog on a mixing line`).
- **Its heat:** the sensible heat over the room's and the lightness of what is sent (water is lighter than air) make
  its buoyancy `F = g (Q_s / ρ c_p T + ṁ_light / ρ)`.

**Measured** (150 g of water in a 250 mL beaker, a Bunsen under it, the room at 20 °C and 45 % RH):

| The water | Sent (mg/s of steam) | Its cloud |
|---|---|---|
| 40 °C | 0.14 | none |
| 60 °C | 0.53 | none |
| 80 °C | 2.2 | 8 cm high, unseen (depth 1e-6) |
| 90 °C | 6.4 | 29 cm, faint (0.013 over its mouth) |
| boiling | 128–162 | to the 1.5 m cap, 43 cm wide; a sixth of haze over its mouth, puffing at 5.5 Hz |

Below the boil the mouth sends what diffusion and the kernel's convection carry: real water at 80 °C sends some 5 to
10 times more (a hot surface's evaporation is driven by its own buoyant flow). That is the kernel's choice of
2026-12-01 (diffusion through a mouth, no surface rating); it is the first Open item below.

`cloud::Source::gases` lists every gas sent out, condensable or not: its species, mol/s, and its fractions in the mouth
and the room. Flame asked for it (2026-12-09) for a later stage that bends light by a gas's composition. Stage 380's
shimmer over a mouth reads `sensible_w` and `light_kg_s`. The cloud itself reads none of it, so the screen's key
leaves it out.

## 2. The plume and the fog

`lab/cloud.hpp` (namespace `lab::cloud`; the plume folded in, not its own header, beside Stage 319's `lab::plume`):

- **The plume:** Morton, Taylor and Turner's lazy plume, top hat, α = 0.12: `b = 6α (z + z_v) / 5`, its virtual
  origin `z_v = 5 r_0 / 6α` (as wide as its mouth there), `w = k ζ^−1/3`, `Q = π b² w`, the rise's time
  `3 / 8k (ζ^4/3 − z_v^4/3)`; Gaussian, `b_g = b / √2`, its axis twice the top hat's. Held by integrating the
  equations (RK4) against the closed forms (`steam: a plume's width grows as 6 alpha / 5`).
- **The axis's share** of the mouth's gas at a height: `s_c(z) = min(1, 2 Σṅ / (Q(z) c Σ(x_m − x_a)))`.
- **The mixing line:** a share `s` of mouth gas in room air is at `T_a + s (T_m − T_a)`, each vapour at `x_a + s
  (x_m − x_a)`. Past saturation it condenses, its latent heat warming the mixture back (the root by halving, c_p
  29.1 J/mol K). A boil's steam into 20 °C at 45 % RH fogs from a share of 0.015 (`steam: the fog on a mixing line`).
- **Its extinction:** droplets of 5 µm, extinction efficiency 2: `β = Σ 3 Q c_i (P / R T) M / (4 r ρ_l)`. A line of
  sight's depth through the Gaussian plume is `b_g G(s_c e^−x²/b_g²)`, `G(s_0) = 2 ∫ β(s_0 e^−u²) du` tabled (256
  shares, the line at 512).
- **Its box:** as high and wide as a line of sight through it, at its puffs' most, is deeper than 1e-3 (the eye cannot
  tell that from none), no higher than 1.5 m; each edge found on a scan, then to its crossing by halving (an edge at a
  scan's step moved the box, and every row of the grid with it, in jumps).

## 3. The picture

- **A field** (`flame_field::Field`, as a flame's): its rows at the square root of the height's share (a mouth's detail
  near it), its columns across its whole width. Each cell's column computed at 16 phases, then its mean and three
  harmonics (flame_field's convention).
- **Its puffs:** three harmonics (1.2, 0.6, 0.35, their sum's rms one), each a hashed phase and a slant across,
  intensity 0.4 (Papanicolaou and List's) grown as `1 − e^−z/D`, a sway of a quarter of its width; each at the delay
  of its rise, `hz · rise_s(z)`, at Cetegen and Ahmed's `1.5 / √D` to a 64th of a hertz (`flame_field::puff_hz`, the
  flames' own).
- **Each harmonic as far as its rows hold it:** a harmonic whose phase turns by `g` cycles between rows is faded by
  `e^−(g/0.12)²`. A wave read between two rows a share `g` of a cycle apart is cut to `cos(π g / 2)` halfway, so a box
  that grew slid its rows through each puff, which swelled and shrank as they passed: a step of 0.07 in haze at a
  phase while the room's humidity swept, 0.013 with the fade (the mean's own). The puffs show near the mouth and fade
  some 20–30 cm up, where a plume's puffs merge into its turbulence.
- **The pass:** a cone with a field whose `MORE.y` is 4 is a cloud. Its column is an optical depth: the layer's haze is
  `1 − e^−τ`, nothing glows, and its colour is the scatterer `fog`'s (`data/optics/media.json`: albedo 1, asymmetry
  0.85). Its frames are a flame's (Stage 314): two colours, with and without it, and the line between them in its
  haze, `R = (1 − e^−τ(φ)) / (1 − e^−τ̄)`. Long-wave: none.
- **On the screen** (`ui_compose.cpp` `cloud_bodies`): over every upright bench vessel that sends any, one cone over
  its box, at the glass's pixels a metre. Its field is made again only where `cloud::rounded`'s key moved (flows to
  4 %, fractions to 2 %, temperatures to half a kelvin): some 2.5 ms a make. Finer, a beaker heating was made at
  every frame and its pixels' histories began again each time; at these steps a make moves what is drawn by 0.0056
  of haze at most, some 8 times a second while it heats.

## 4. Smooth, and what was held

- **R-LIQ-8's row** (`steam: a smooth change of what is sent ...`): 400 steps each of what is sent (nothing to twice a
  boil's), the mouth's temperature (60 to 100 °C), the room's humidity (0 to 90 %) and the mouth's radius (1 to 6 cm),
  each at its mean and at two phases; the haze at any point of a 0.8 × 1 m grid moves by at most 0.0029, 0.0023,
  0.013 and 0.0018 a step. The humidity's largest are where its fog persists far enough that the box widens fast
  toward the room's (86 %+), falling smoothly step by step: a slope, no snap. The time: a 200th of a cycle moves it by
  0.0005.
- **The pass against the truth** (`steam: a boiling beaker's steam is drawn ...`): a boil's cloud over a dark board and
  the wall, 48 frames at 60 Hz: at most 0.023 from the truth at each frame's phase, nothing restarted, a pixel's L*
  swinging by 9 over the last frames (its puffs seen); an instrument reads its mean at any phase.
- **At a person's pace** (`steam: on the screen, at a person's pace ...`): a beaker at 75 °C on a lit Bunsen, played
  at 1x frame by frame for a minute: its cloud appears at 4.8 s, grows to 19 beaker widths, stays on its mouth, and
  the clouds the screen makes move the haze by 0.0056 at most a frame.

## 5. Three fixes found on the way

- **A field's first body** (`optics_scene.cpp`, Stage 314's): a field's "first body", read by a pixel's frames, was
  taken after `count` had counted the body already: the body after it. A flame's next body is its next part (the same
  box and cycle), so flames held; a cloud, the last body, had its frames read nothing (each pixel shown at the mean,
  26 L* from the truth). Now the body itself. The flames' frames are as they were (their tests unchanged).
- **A tall body in a zoomed view** (`ui_readout.cpp` `at_view`, Stage 290's rule: a body by its middle, at the view
  within the viewed part, as laid out beyond it): a cloud's middle is far over its mouth, and as it grew it went in and
  out of the viewed part, drawn at the view one frame and as laid out the next (its box a quarter the size). A cloud
  now goes by its foot's middle: its mouth.
- **A box with nothing drawn in it** (CI's `flat.9.3`, the charles and lechatelier benches). The box is sized by
  where a puff at its most would reach SEEN. The grid keeps less than that: near the mouth the puffs have not grown,
  and a harmonic fades where its rows cannot hold it. Over a hot flask of air, or a little vapour, the grid drew
  nothing at any phase: the pass showed nothing, and the flat outline (while the passes compile) had nothing to draw.
  `make` now returns no cloud when no cell is deeper than SEEN at any phase, judged by the mean plus each faded
  harmonic's amplitude.

## Open

- **Below the boil, little steam.** The kernel sends what diffusion and its convection carry through a mouth: at 80 °C
  some 2 mg/s, where a real beaker sends 10–20 (a hot surface drives its own buoyant flow over it). The cloud is unseen
  below some 90 °C. A later stage could rate a hot surface's evaporation by its own free convection (a Sherwood
  number's); it moves every record of an open hot vessel, so it is a behaviour change for the user to approve.
- **Only its own buoyancy.** The plume rises by the heat and lightness of what the mouth sends; a burner's or the
  glass's warm air around it is not counted, so a boil's plume may rise slower, and hold its fog longer, than a real
  one over a flame.
- **Faint before a light wall.** Fog turns the room's light back; before the bench's pale wall it is a faint white
  column, clear before the dark board. A look decides whether the wall's light, the albedo or the drop size wants work.
- **The cap.** A boil's fog persists to a share of 0.015 at 45 % RH, so its box reaches the 1.5 m cap; what is past it
  is unseen (depth under 1e-3), but a higher room would show it go on.
- **`lab::plume`** (Stage 319's, Flame): whichever of the two lands second puts this stage's plume on it.

## Next (the user: "prepare to have the rest as the next stages")

Each adds its chemistry to this stage's `cloud::Source` (what a mouth sends) and mixing line; the plume, the field and
the pass are this stage's.

- **T-LIQ-12, fumes:** a strong acid's gas (HCl over concentrated hydrochloric acid, HNO₃, NH₃) meeting the room's
  water: two vapours condensing together on the line, the solution's vapour pressure (its activity) instead of a pure
  liquid's, so the mist forms where neither alone saturates.
- **T-LIQ-13, ammonium chloride smoke:** two mouths' gases (NH₃ and HCl) meeting in the air and reacting to a solid on
  the line, `NH₃ + HCl → NH₄Cl(s)` at its equilibrium; a solid aerosol's scattering (its own size and index).
- **T-LIQ-14, magnesium oxide smoke:** a burning metal's oxide leaving as particles, its rate from the burning's
  (Stage 111's), white and dense, in a flame's hot plume (a flame's buoyancy as the plume's).
