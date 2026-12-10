# Stage 316: a precipitate's flocs, and grains drawn falling (GAME_SPEC §11, §12.3)

The texture plan (2026-12-08) took Stage 316 as "settling grains": a precipitate drawn as grains falling through its
liquid on Stage 233's lattice. Its first look found that the lab's precipitates were 0.3 to 1 µm grains (`grain_um`):
- unstirred, they lay on the floor at once;
- stirred and let go, they settled at Stokes' speed, about a centimetre in 20 hours (TDD 44 Open: "a real precipitate
  is a cloud of flocs, grains clumped, that settles over minutes").

At their true size, grains like these are the haze itself, and a haze that does not clear. The user chose (2026-12-10)
**flocs in the lab**, a behaviour change, over a texture alone: a precipitate is born through its liquid and its
grains clump into flocs that settle in minutes, drawn falling at their true size.

## The model (GAME_SPEC §11, A precipitate's flocs)

- **Born held up.** What a vessel's sinking solids gain while it holds a liquid comes in it, held up. A precipitate is
  made through the liquid, and a powder poured in falls through it. What floats (ice) is never held up by being born.
  What a bench sets out, or a lab loads, lies: the item's `solids_was` is its sinking solids as last looked at, NaN
  until its first look (saved, not digested). New grains join its flocs as flocs of one: the mean falls by number.
- **Flocs grow** by Smoluchowski's three rates for like flocs (`lab/flocs.hpp`, `grown_m`):
  - Brownian: `8kT/3μ`;
  - the liquid's shear: `(4/3) G d³`, where `G = √(P / μ V)` and P is the turning's dissipation;
  - falling: `π d² · ½ v`.
  A floc of k grains gains `½ · sticks · rate · n` grains a second, n being the liquid's held-up grains a m³. Grains
  under some 20 µm stick (`1 / (1 + (d / 20 µm)⁴)`); a coarse crystal's never floc. Midpoint steps of a tenth of k:
  one minute's step and 600 of 0.1 s agree within 1 %.
- **A floc is fractal** (Kranenburg 1994): `d = d₀ k^(1/D)`, its excess density `Δρ₀ (d/d₀)^(D−3)`, D 2.1.
- **Its cap** is the smaller of two:
  - the shear's: 1.9 mm up to a slow stir's 30 s⁻¹, falling as `G^−½` past it; a floc past it is broken at once;
  - where the flocs fill the liquid: `φ (d/d₀)^(3−D) = 1`, a gel.
- **It falls** at Ferguson and Church's speed for its size and excess density, in the liquid's viscosity at its
  temperature. The vessel's settling (`settles`) is its solids' volume-weighted fall: the cohesive share's at the floc's
  speed, the rest's at their grains'. Holding up takes their weight in the liquid times that speed, as before.
- **One floc size a vessel**, of its cohesive grains' mean size and excess density.

### What it gives

| Case | Before | After |
|---|---|---|
| 0.01 mol of copper sulfate in 50 g of water, 0.025 mol of NaOH poured in, still | lies on the floor at once | a cloud through the liquid for some 2.5 min (flocs growing 1 µm → 20 µm), then flocs at the gel's size settle in some 30 s |
| Guerra et al.'s iron(III) hydroxide, 100 mg/L, 30 min at 30 s⁻¹ | — | flocs at the 1.9 mm cap, 1.41 mm/s (measured 1.42 ± 0.30) |
| A bench's limewater, its lime lying | lies | lies |

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The laws: `lab/flocs.hpp`, `data/flocs.json`, sources and their gate (Guerra et al.) | done (724eabab) |
| 2 | The lab: born held up, flocs grown and falling, `ItemView::floc_um`; state D6. The demo session's record made again: its 432 readings that moved all within their instruments' resolution (the most, the beaker's water, 9.6e-5 of a gram's resolution) | done |
| 3 | The records: what moves, the evidence to the user, re-recorded on approval | |
| 4 | The picture: flocs drawn falling on 233's lattice, at their true size | |
| 5 | Docs; the user's look | |

## Open

- **Hindered settling and the sludge's volume.** A dense precipitate's flocs gel and fall as a network (Kynch's zone
  settling), and settle to a bulky sludge many times the solid's own volume. Here they fall as free flocs of the gel's
  size, and lie as the solid's own volume.
- **A floc's turbidity.** A floc scatters less than its grains apart. The haze and every instrument read the grains, as
  before.
- **One floc size a vessel**: a sediment of sand and a fresh precipitate settle at their volume's mean speed.
- **Tambo and Watanabe's (1979) floc density function** for aluminium flocs and Jarvis's (2004) ferric flocs' fractal
  dimensions could not be read (scans, a 403). D is design; the cap is calibrated with it to the measured fall.
