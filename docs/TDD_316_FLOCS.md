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
  until its first look (saved, not digested). Only a gain that brings new grains is born so (`grains_was`, the sinking grains' count
  as last looked at: the new grains' share of the count stands for their share of the gain): a crystal growing where
  it lies stays there. New grains join its flocs as flocs of one: the mean falls by number.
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
| The same with 5 mL of base (0.24 g of hydroxide) | lies on the floor at once | a thinner cloud whose flocs grow slower (4 µm at 5 min), then sweep each other down: past 0.1 mm at 8.5 min, cleared by 9 min |
| Guerra et al.'s iron(III) hydroxide, 100 mg/L, 30 min at 30 s⁻¹ | — | flocs at the 1.9 mm cap, 1.41 mm/s (measured 1.42 ± 0.30) |
| A bench's limewater, its lime lying | lies | lies |

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The laws: `lab/flocs.hpp`, `data/flocs.json`, sources and their gate (Guerra et al.) | done (724eabab) |
| 2 | The lab: born held up, flocs grown and falling, `ItemView::floc_um`; state D6. The demo session's record made again: its 432 readings that moved all within their instruments' resolution (the most, the beaker's water, 9.6e-5 of a gram's resolution) | done |
| 3 | The records: what moves (below), the evidence to the user (approved 2026-12-10), re-recorded: the golden records (`make verify-record APPROVED=1`), the times, the pace's parts, `separate`'s shares | done |
| 4 | The picture: the front (`ItemView::front`, `held_from` saved), the liquid clear over it and as hazy as it was held up under it; the flocs drawn falling under it as two more sources of 233's lattice (a body's vec4 11, `FLOCS_DRAWN`), their clock 256 times slower and crossfaded; the play `data/plays/flocs.json`; the demo's record made again (no reading moved) | done (1d1b291f) |
| 5 | The user's first look (2026-12-10): failed, "nothing changes visually, until suddenly a black bottom appears". Two causes, both fixed (below) | done |
| 6 | Docs; the user's look again | |

## What the golden records say (phase 3)

`make verify-check` on GitHub's Linux runner (run 48442854915, the branch at 111e296b): 53 experiments, 43 the same or
within their resolution (`solubility` the most, 0.39 of one; `calorimeter` a digest alone), 10 beyond it, every
strict run still ok. Main's own verification (48395682654) failed none of these by a reading (its alum, ammine and
solubility entries timed out), so each move below is this stage's.

| Experiment | Most moved (resolutions) | What moved | Why |
|---|---|---|---|
| alum | 92.5 | its ice bath: 0.92 g more ice of some 460 g at step 28 | a clock: the bath stands idle, melting, while the steps that wait on a solid (crystals, their filtering and drying) end a little sooner (its twenty largest moves all the bath's) |
| copper_cycle | 15.9 | the funnel's filtrate 67.0 → 65.5 °C, the beaker 56.4 → 57.5 °C | a precipitate that settled before it is poured: the pour's and the filter's timing |
| sulfate | 12.7 | the crucible at step 25, 60.05 → 61.32 °C as it cools | barium sulfate born held up, settling: the filtering's timing; its weighed masses within resolution |
| ammine | 10.4 | its ice bath: 0.10 g more ice of 460 g at step 22 | a clock, as alum's: the hydroxide's redissolving to the deep blue 12 steps longer (623 of 611), the suction's drying 34 shorter (10350 of 10384) |
| freezing_point, freezing_ideal | 8.85 | the bath at step 4: 0.05 g more salt undissolved of 32 g, 0.09 g more ice | as alum's |
| precipitate | 7.63 | 0.025 g of 0.8 g of hydroxide still blue when it has darkened (step 5); the beaker's water +0.08 g of 70 g | the hydroxide settles as flocs on the hot floor, not stirred through the liquid |
| gravimetric | 5.80 | the crucible's water as it drains, 1.78 → 1.72 g at step 11 | the precipitate settled in the flask before the pour |
| quota | 1.58 | the beaker 37.15 → 36.99 °C | timing |
| rates | (not comparable: 26 commands, the record 30) | its four "Stirred up" steps pass at once; each timed run to 0.050 takes 1.5 times longer (13260 → 19921 steps at 25 °C) | the oxide is born held up, so nothing waits to stir it up; in the stirred cuvette its grains floc, fall faster, and the stirrer holds less up: the haze the blank took falls as it dissolves, so 0.050 asks more copper (1.22 against 0.83 mg). The runs' ratios, the activation energy, move under 1 % (2.45 → 2.47, 2.30 → 2.32), the report's answers as they were |

### Made again (2026-12-10)

- **The golden records**: the ten above beyond their resolution, with the user's approval; the rest's digests within it.
- **The times at a person's pace** (`data/times.json`): `rates` 22 → 25 min (its timed runs), `sulfate` 11 → 12 (+31 s),
  `gravimetric` +16 s, `ksp` 18 → 17 (−22 s), `specific_heat` 6 → 5 (−21 s: its metal, a new grain dropped in, falls
  through the water), `seed` −10 s; the rest within some 2 s (`boiling` and `fizz` a minute's edge).
- **The pace's parts** (`make pace-parts`): alum's [12569, 4331, 4200, 6941] steps, its whole 27388 as before.
- **The shares**: `shares_drift` asked for `separate`'s alone (its oxide in the mixture 0.000133 against 0.000033).

### The pace's parts

`pace_alum.0` on the runners took 27334 steps against its part's record of 13049: not a slower lab. A part ends where
the golden record says, and with alum's record moved its first part ran to the experiment's end (321 samples against
the part's 95; the whole experiment's record is 27388 steps in 320). The pace's parts are made again after the golden
records (`make pace-parts`).

## The first look (phase 5)

The user poured the base: the liquid looked as it had, and some 90 s later a black band appeared at its floor and the
glass under it (their save, `lab-1796900034342.json`; the GPU play at 16x: 11376 black pixels from the moment the
flocs came to be drawn). The truth and the CPU's frames in double showed neither; the CPU's frames in single
precision, as the GPU runs the source, showed the band (rows 598 to 618 of the zoomed beaker, not a number).

- **Black: an overflow, and drawn against a mean that was not theirs.** An animated pixel is shown at the phase as a
  straight line between its two colours, `t = (e^((m - d) c) - 1) / (e^(m c) - 1)`, m the drawn things' mean
  extinction, d as drawn, c the chord (Stage 233). A held-up precipitate's m c is some hundreds; single precision's
  exp is infinite past 88, and where d fell to none, inf / inf. And under its liquid's floor (z < 0) the flocs' sources
  were skipped, so d was none there against a mean that was not. Now past m c 30 the line is `e^(-d c) - e^(-m c)` (its
  denominator's e^(-m c) under 1e-13), and the flocs' sources under the floor are their mean (their lattice's weight
  one past their fall). Before 316 no animated layer was that thick: bubbles' haze is thin. The test `flocs: a thick
  cloud's floor ...` renders that floor in single precision, the phase moving: 110 pixels black or not a number before,
  none now; in double 3.9 from the truth before (the floor), 0.8 now.
- **Nothing changes: a cloud shown through its liquid's colour.** A haze turned the room's light back "from half way
  in" (Stage 45): crossing its liquid through half its chord. Right for a thin haze; a cloud of 60 /cm is opaque within
  its first 0.2 mm, and it was shown through 2.5 cm of the blue solution it clouds, so as that solution's colour (L 68
  against the solution's 66). The light now crosses its liquid to the mean depth of a first scattering, `1/τ - 1/(e^τ -
  1)` of the chord for the haze's optical depth τ (`haze_back`): a half where thin, a scattering length where thick.
  τ is read from the haze, 1 - haze kept to 1e-7, so at most 16 (what single precision holds; the truth computes the
  same). The cloud is now copper hydroxide's own lighter, greyer blue (L 71.5, chroma 35, against the solution's 66 and
  49; the test `flocs: a cloud born in a coloured liquid ...`). It changes every hazy pixel a little (a thin haze's share
  is 1/2 - τ/12) and none without a haze; GAME_SPEC §20's `haze_single_scattering`.
- Single precision's own error under a beaker's floor (4.7 on the eye metric at the zoomed beaker's glass, with or
  without flocs, the same right after the pour) is older than this stage: not touched.

## Open

- **Hindered settling and the sludge's volume.** A dense precipitate's flocs gel and fall as a network (Kynch's zone
  settling), and settle to a bulky sludge many times the solid's own volume. Here they fall as free flocs of the gel's
  size, and lie as the solid's own volume.
- **A floc's turbidity.** A floc scatters less than its grains apart. The haze and every instrument read the grains, as
  before. So the picture (phase 4, `data/plays/flocs.json`, at 3x and 16x) shows the front, clear over it, but hardly a
  floc: a cloud with flocs big enough to see (0.1 to 0.6 mm, in its last half minute) is opaque with its grains' haze
  (the precipitate's 1 g in 75 mL reads an absorbance of 200), and a thin one settles before its flocs pass some 70 µm,
  under a pixel at 16x. A floc's own cross-section for the haze would clear it as they grow and show them as specks;
  it moves what a spectrophotometer reads through a settling cloud (`rates`), so a stage of its own.
- **One floc size, like meeting like**, grows by its own falling past some 20 µm faster and faster: a cloud falls in
  its last half minute, where flocs of every size would fall over a longer while.
- **One floc size a vessel**: a sediment of sand and a fresh precipitate settle at their volume's mean speed.
- **Tambo and Watanabe's (1979) floc density function** for aluminium flocs and Jarvis's (2004) ferric flocs' fractal
  dimensions could not be read (scans, a 403). D is design; the cap is calibrated with it to the measured fall.
