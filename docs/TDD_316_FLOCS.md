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
| 0.01 mol of copper sulfate in 50 g of water, 0.025 mol of NaOH poured in, still | lies on the floor at once | a cloud through the liquid for some 2.5 min (flocs growing 1 µm → 10 µm), then its top sinks over minutes (zone settling, phase 7): half settled at 8 min, clear at 15 |
| The same with 5 mL of base (0.24 g of hydroxide) | lies on the floor at once | a thinner cloud whose flocs grow slower (3.5 µm at 5 min), then sweep each other down: past 0.1 mm at 9 min, cleared at 10 |
| Guerra et al.'s iron(III) hydroxide, 100 mg/L, 30 min at 30 s⁻¹ | — | flocs at the 0.995 mm cap settling together (hindered), 1.42 mm/s (measured 1.42 ± 0.30) |
| A bench's limewater, its lime lying | lies | lies |

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The laws: `lab/flocs.hpp`, `data/flocs.json`, sources and their gate (Guerra et al.) | done (724eabab) |
| 2 | The lab: born held up, flocs grown and falling, `ItemView::floc_um`; state D6. The demo session's record made again: its 432 readings that moved all within their instruments' resolution (the most, the beaker's water, 9.6e-5 of a gram's resolution) | done |
| 3 | The records: what moves (below), the evidence to the user (approved 2026-12-10), re-recorded: the golden records (`make verify-record APPROVED=1`), the times, the pace's parts, `separate`'s shares | done |
| 4 | The picture: the front (`ItemView::front`, `held_from` saved), the liquid clear over it and as hazy as it was held up under it; the flocs drawn falling under it as two more sources of 233's lattice (a body's vec4 11, `FLOCS_DRAWN`), their clock 256 times slower and crossfaded; the play `data/plays/flocs.json`; the demo's record made again (no reading moved) | done (1d1b291f) |
| 5 | The user's first look (2026-12-10): failed, "nothing changes visually, until suddenly a black bottom appears". Two causes, both fixed (below) | done |
| 6 | Docs; the user's second look (2026-12-10): failed, "bubbles can stop abruptly … the transition from colored to transparent and animating is very much not smooth and abrupt". The user chose zone settling (below) | done |
| 7 | Zone settling: hindered fall (Richardson and Zaki), a network's drainage (Kozeny and Carman), D 2.2 and the cap 0.995 mm recalibrated, a bulky sludge that packs (`Item::bed_share`), the haze thinned as it clumps; the test `flocs: zone settling: a cloud's top sinks steadily …` every 5 s | in progress |
| 8 | The records again (the evidence judged on the runners: 66 of 77 within resolution); the user's third look (2026-12-10): failed, "far from smooth … unrealistic". Causes: the 60x the tutorial asks for; births resetting the front (fixed); a sludge drawn as a powder heap. The user chose **the full column profile** (below) | done |
| 9 | The column profile: a precipitate as its solids' share φ(z) over Stage 47's column layers (design below); the user's fourth look (2026-12-13): failed, "flickers from 1 layer to 3 layers … the solids cone grows larger, becomes smaller". The cause: the layer cells chatter (below). The user chose **Kynch's zones in one cell** | done |
| 10 | Kynch's zones: a vessel's suspension as a clear zone over a cloud at one share over a bed, their fronts saved, in place of the layer cells (design and what was built below) | done |
| 11 | The fifth look (0.1x, the cone's edge jumping): water's vapour drawn as bubbles, the long-wave row in float, and Stage 440's halving for any history with points (below) | done |
| 12 | The sixth look: a settled sludge drawn level across the floor, its top the bed's front (the cloud resting on it); the cloud's colour T-LIQ-19 (Stage 457) | done; signed off by the user 2026-12-14 |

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

## The second look and zone settling (phases 6 and 7)

The user saw the cloud clear abruptly: "the transition from colored to transparent and animating is very much not
smooth and abrupt", and bubbles that "stop abruptly" in the precipitate beaker.

- **The cause: a runaway.** With one floc size, differential settling's rate grows as `k^((D+1)/D)` (π d² v, v as
  `d^(D−1)`): past 1, it blows up in a finite time (Smoluchowski's own gelation for a kernel that steep). The flocs
  grew 1 → 20 µm in four minutes and 20 µm → the 1.9 mm cap in seconds, then fell freely at some 4 mm/s: the cloud
  went in seconds after minutes of nothing. The bubbles seen were the flocs, drawn as bubbles are, going with it (a
  reaction's gas there is some 3e-7 bubbles a cm³, nothing to see).
- **Zone settling (the user's choice).** Crowded flocs settle together:
  - their free fall hindered to `(1 − φ)^4.65`, φ their own share of the liquid under the front, `φ_s (d/d₀)^(3−D)`
    (Richardson and Zaki, Re < 0.2); near filling it, as their network drains, Darcy's speed through a Kozeny–Carman
    bed of their mesh (`ε` 0.37, the mesh `d₀ φ_s^(−1/(3−D))`) weighted `φ^4.65`; the faster of the two
    (`flocs::settling_m_s`). They meet by falling at that speed, so a crowded cloud's runaway is slowed by its own
    crowding. Every speed is continuous in the floc's size: a 1 % larger floc settles at most 6 % faster.
  - the suspension's concentration is that under its front (`held_from`), not its mean over the liquid.
  - what comes to lie is a sludge at the flocs' own share `(d/d₀)^(D−3)` (`flocs::sludge_share`), mixed with what lay
    by bulk, and packs as its network drains (`flocs::packed_share`, closed form: its top `h = S/φ` falls at `w(φ)`),
    to a heap's 0.5 at most. `Item::bed_share` (saved since 316, not digested: the lab reads its solids, not their
    bulk), `ItemView::bed_share`. Drawn as the heap its bulk makes, its liquid in its pores.
  - the haze thins as its grains clump: a floc of D over 2 shades its own disc, `(d/d₀)^(2−D)` of its grains'
    (the scene, to a hundredth in the exponent). The instruments read the grains, as before.
- **D 2.2, the cap 0.995 mm.** At 2.1 the cap at the shear's 1.9 mm was calibrated to a free fall; settling together
  at Guerra's 100 mg/L the flocs are hindered, and D 2.2 (reaction-limited aggregation's 2.1 to 2.2) with a cap of
  0.995 mm gives iron's 1.42 mm/s hindered (aluminium's 0.66, within its 0.29 to 1.61).
- **What it looks like** (the precipitate bench, 10 mL of base, every 5 s; `flocs: zone settling: a cloud's top …`):
  the cloud stands for some four minutes while its haze thins 60 → 39 /cm as its flocs grow 1 → 9 µm; its top then
  sinks over some 2.5 minutes (at most 0.084 of the depth in 5 s; 0.17 mm/s once at the cap) onto a sludge some 7 mm
  deep (0.8 % solid), which packs to 6 % in 20 minutes; the haze thins at most 18 % in 5 s. The 5 mL cloud clears in
  10 minutes (its flocs past 0.1 mm at 9); the 25 mL in 15 (half settled at 8).
- The runaway is slowed, not gone: the flocs still grow 20 → 600 µm in some 30 s before they settle, the haze halving
  over it. What is seen moves steadily (the front, the haze), so it was kept.

## What the golden records say again (phase 8)

On main's records (taken whole after merging main), zone settling's build, `make verify-check` on the runners: 66 of 77
within resolution; the same experiments as phase 3 beyond it, by much the same, and one more.

| Experiment | Most moved (resolutions), phase 3 → now | What moved | Why |
|---|---|---|---|
| alum | 92.5 → 119 | its ice bath: 1.2 g more ice of some 460 g at step 28 | a clock, as before |
| magnesium_oxide (new) | 105 | the crucible at step 17 "Dry", 422.9 → 412.4 °C; the warning's clock 803.3 → 801.0 s | its oxide's water dried 2.2 s sooner (its solids now settle hindered, not freely), read while the crucible heats at some 5 °C/s: the timing of a moment a check ends |
| copper_cycle | 15.9 → 15.9 | the funnel's filtrate's temperature | as before |
| sulfate | 12.7 → 14.1 | the crucible at step 25, 60.05 → 61.46 °C as it cools | as before |
| ammine | 10.4 → 11.0 | its ice bath | as before |
| freezing_point, freezing_ideal | 8.85 → 8.85 | the bath | as before |
| precipitate | 7.63 → 7.51 | the beaker's water +0.08 g of 70 g; 0.028 g of hydroxide still blue at step 5 | as before |
| gravimetric | 5.80 → 5.80 | the crucible's water as it drains | as before |
| quota | 1.58 → 1.55 | the beaker 37.15 → 36.99 °C | timing |
| rates | (not comparable, as before) | | as before |

## The column profile (phase 9: the user's choice, 2026-12-10)

The user asked "wouldn't it be more proper to model the precipitate as a layer with a gradient?" and chose the full
model over a drawn gradient. A settling suspension is its solids' share by volume φ(z, t), moved by a conservation
law, ∂φ/∂t + ∂(φ v(φ))/∂z = 0, v the hindered settling speed at φ (Kynch 1952); where its flocs fill the liquid, as
their network drains (Bürger and Concha's sedimentation-consolidation, here by Darcy's speed through the network,
as phase 7). The front, the cloud under it, the sludge and its packing are one profile: no front, no heap, no
`bed_share` of their own.

**K1, the kernel's settling flux** (`strata.cpp`, the column's step, in place of "solids sink to the lowest liquid"):
across each interface between two liquid layers, the solids go down by Godunov's flux of f(φ) = φ v(φ) (the upper
layer upstream), F = A × G(φ_upper, φ_lower) × dt, and an equal volume of the lower layer's liquid goes up (the
layers' volumes stand: a front sinks through them, not a cloud fading in place). Sub-steps hold each layer's
Courant number under a half. The same share of every solid of a layer moves (they settle as one mixture). Each a
`transfer` along the column's edges: conserved and checked as any other.

**K2, the law from the lab**: v(φ) is a column's table (`CellMeta::settling`, speeds at φ on a fixed grid, set by
whoever holds its flocs: the lab, each step, from `lab/flocs.hpp` at the vessel's floc size, as it sets `stirring`).
None set: every solid sinks at once, as before (a speed without end: the knob M7 off is that limit).

**K3, a suspension's weight**: a layer's density for overturning and for the work of mixing is its suspension's,
its solids' too. A sludge is stable over clearer liquid; a stirrer lifts it only as far as its work pays (Stage
49's law), which replaces the lab's share held up by a swirl (`holds_up`).

**K4, resolution**: a column whose liquid holds solids that settle grows its layers and splits its liquid into
equal layers (to 32), and two layers of one cloud do not merge while it settles; clear layers merge as before.
The front is resolved to a layer or two, blurred as real fronts are by their flocs' spread of sizes.

**L1, the lab**: `Item::suspended`, `held_from`, `bed_share` and the share carried by a pour give way to the layers:
a pour takes its top layer first (Stage 47: decanting), a burner heats the lowest (the sludge), what is born is born
in the layer where it is made (a precipitate where the base meets the solution; an oxide from a cooling solution
through the clear liquid). The flocs stay a vessel's (one size, grown at the concentration of its cloud). What a
bench sets out lies: its solids at the packing in its lowest layer.

**R1, the picture**: each layer's band its own haze (its solids' extinction, its flocs clumped); a sludge a dense,
cloud-coloured band, a packed powder's band opaque; no front of its own (the bands are the profile).

**Phases**: 9a the kernel (K1-K4) with chem_tests (Kynch's front speed for a constant law, a Richardson-Zaki batch
settling's front at v(φ0), conservation, a sludge at most the packing, the off limit) and ASan; 9b the lab (L1)
with the time-series test; 9c the picture (R1); 9d the cost, the records, the user's look.

### As built (9a-9c, 2026-12-11)

- **The law and what is held up.** The lab gives each column its law from its flocs as they are (fine flocs' fall
  at each φ, hindered; coarse grains' own fall, hindered), to a thousandth in its logarithm, each step with its
  stirring. What its view calls held up, lying, the cloud's concentration and the sludge's packing are read from the
  layers (`cloud_of`): the layers from the floor up whose solids fill the gel share of their flocs (half a heap's
  packing where none floc) lie, and so does a lowest layer its law lets them fall through within a second.
- **A few crystals are each whole.** A layer's solids part between layers (by a resolution split, the mixing's
  exchange or the settling flux) only where they are many grains (a thousand or more): a seed stirred stays one
  crystal (`knobs: with crystals bred by stirring off`).
- **What a bench sets out lies** (`Simulation::lay_solids`): its sinking solids laid in its lowest layer at a heap's
  packing, with the liquid of their pores, where they are grains its column parts for (`Lab::Impl::parts_for`: slower
  than its finest layer a second). Faster grains lie under the liquid as one cell holds them, as before: laid in a
  thin layer of their own, the rate experiment's 75 µm oxide used up its pores' acid faster than diffusion from the
  liquid over it brought more, the still beaker fell behind the stirred one by 0.06 g, and the experiment took longer
  (`experiment rate`: stirring hardly matters, Stage 41). Its moves are no step's (`World::set_out`): left in the ledger, the world
  read as mid-step, and the knobs' pass at the first step was refused (a bench's own knobs on its vessels lost).
- **M7 off**: no law (they lie at once) but while the stirrer turns: what the turning holds up is the grains'
  balance with it, not settling's lag.
- **Held up by a second** (`held_up`): a layer's solids want a profile where they take more than HELD_S (1 s) to fall
  through it at its share, never by the step's length (at short steps every grain was held up, the column grew layers
  and its layers held its steps short). A column resolves to RESOLVED (16) layers of its depth at the finest, a
  stirred one's grains its stirrer alone holds up to STIRRED_RESOLVED (4).
- **What a stirrer lifts (K3).** Holding a layer's solids up takes their weight in the liquid times their law's speed
  (`chem::lifting_w`); a stirrer's work lifts MIXING_EFFICIENCY (0.2, Stage 49) of what it dissipates. A stirred
  column parts where its stirrer cannot hold all of a cell's grains up and they are slow enough to want a profile;
  grains that fall through a quarter of its depth within a second do not part it: they lie under the liquid it mixes
  as one cell (its view: `cloud_of` holds up the share the stirrer's work pays for, the rest lies). A parted column
  whose stirrer's work would hold all its solids up mixed through (the whole as one) is mixed through again: it parted
  as its stirrer came up to speed. Before this, 12.5 g of the blue salt (0.17 mm crystals) tipped into stirred water
  parted as the stirrer spun up and stayed layered by its own brine: 309 steps for ten seconds and a third of the salt
  left undissolved, against main's 131 (`guided`, Stage 175); now 109, and the salt as main's (1.67 g left).
- **A stirred settling column's mixing work** a step is no more than it does while its grains fall through its depth
  (a long step's whole work lifted them all), where a layer holds a suspension.
- **A drained sludge.** A layer drained from under (a filter's paper) to under half the liquid of its pores at a heap's
  packing joins the liquid over it, which passes through it as through a filter's cake: the outlet lies under liquid
  again (a funnel's sludge, left dry under 26 mL of water, drained 3 g in half an hour; `filter`). Two such cakes one
  over the other are one, and no cake is split again as a suspension (a drained funnel's cake stood as two halves, and
  "tip in the solid" took one: `experiment separate`, `yield`).
- **No profile while an open outlet drains it** (a funnel on a flask, a tap open): its solids lie on the paper or
  the tap at once, as before (the paper hides its column). Parted, a draining funnel's sludge merged and parted
  again every step: the separate experiment took 978 steps against its record's 852, its pace under the floor
  (`pace_separate`, `pace_yield`); as one cell it drains in 35 s, its record's steps again.
- **A vessel's volume in its view** is its column's (a jar laid out with a sludge took its layer's share from its top).
- **What the view calls lying agrees with what the kernel parts for.** A column of one layer whose grains fall through
  its finest layer (a sixteenth of its depth) within a second is never parted: they lie (a stirred cuvette's 75 µm
  flocs, let go, cleared in 20 s, then read held up again for good as the last of the swirl died: `spectro lab`). One
  stirred layer of grains slow enough to part it reads them held up until it parts (the kernel's state: mixed
  through), so a dying stirrer's powder never reads more held up a step later (`vortex`).
- **No item without a cell is read for its settling** (a supply's view read the meta of cell −1: a bus error one run
  in three, `verify`).
- **A lump is no suspension** (`chem::lump`: a solid of fewer than SETTLING_GRAINS grains in its cell, a granule,
  turnings). It sinks to the lowest liquid at once through a settling column, the stirrer's exchange carries none of
  it, and a layer's solid share, weight and lifting leave it out. A zinc granule beside the iron its reaction made fell
  with the powder a share a step, and the stirrer lifted it again with the powder's share: activity series' tubes took
  911 steps a sample where main took 141, and its granule, laid in a thin sludge, ran its tube's ions short and the
  tutorial waited six minutes longer (`pace_activity_series`; now 1487 steps, its record 1529).
- **A column whose grains fall through its whole depth within a second lies** (the whole column as one,
  `column_lies`): its alike liquid layers are one, solids and all, and it is never split to resolve them, as such
  grains part no column. Iron filings in a thin layer a pour had left under a stirred tube's copper sulfate ran its
  copper ions short: a tenth of main's copper came out (`activity_series`, its reading at step 7). Judged a layer at a
  time, it stranded a trace of 995 µm flocs over a packed sludge that no split brought down (`vortex`); judged at a
  sixteenth of the depth, it sat on the view's knife edge for flocs at their cap.
- **A stirred layer is split only where its stirrer cannot lift it** (K3, as a column parts): a quarter of a stirred
  tube's depth with a trace of iron filings in it was halved, its halves merged by the mixing again, and the trace's
  reaction, halved and doubled, held the steps to 120 to 180 a second.
- **The guide** judges a settling column (`settles`, more than one cell) as one: its temperature and the heat its
  layers' reactions hid, each over the column's capacity (a precipitate's thin layers, turning black as it cooled,
  held its steps to a few hundredths of a second: `pace_precipitate`'s most 227 steps a sample against 135; now 108).
  Its top cell joins the group only there: from 9c a layered liquid's top joined it too, and the layers bench's
  overflow ran over in other lengths (`over_brim`).
- **A tip from a layered vessel** takes each layer's share of each solid (it took the top cell's alone: the copper
  cycle's precipitate stayed in its beaker's layers, `experiment copper_cycle`); **a command's pour** from one counts
  what left it, not what its drain was given (its top layer, thinner than a step's run, ran short: 1.37 mL stayed
  over the copper, the free run's "the liquid poured" never came).
- **A decant stirred up** (`pour: by hand, a liquid is decanted …`): its share of the oxide with each drop while the
  stirrer holds it all up (the first 1.5 s, to 1 %); as the pool grows shallow its swirl holds less (K3: what a
  shallow pool's swirl holds pays for less than 12 g of oxide's lifting), some settles, and the rest runs with less
  than its share (2 % less over 5 s).
- **The per-pixel source grew** by its heights' read (`held_at`): the beam passes' and the screen's SPIR-V 2.4 % and
  2.1 % larger (`tools/pass_budget.json` written again).
- **A pour's stream shears the flocs.** What lands in a liquid from a stream leaves half its mass times its landing
  speed squared turning there (`Item::jet_j`, saved), given up over SWIRL_SECONDS as the swirl is: the shear its
  flocs grow in as a base pours in and mixes. Without it a fresh precipitate grew by Brownian meetings alone for four
  minutes, then ran away in half a minute (the "suddenly" of the third look); with it the flocs form in the first
  minute (10 mL of the base: 75 µm at 50 s, the cap at 65 s), and the cloud then settles by height for five.
- **The picture by height** (R1). A vessel's held-up solids are drawn at HELD_SAMPLES (64) heights from its floor to
  its level, each a share of their mean (`ItemView::held_by_height`, in its set's BANDS_ROW from HELD_AT, to 3 % in
  the logarithm; MAX_BANDS 133 → 111; after Stage 455's six entries a band, 64 → 55, a column's 32 layers within it); the per-pixel source reads them by the pixel's height (`held_at`, in place of
  the front). What lies is drawn as the sediment, its bulk at its sludge's packing, as before.
- **The time series** (`flocs: zone settling`): 16 heights of the precipitate bench's liquid down its middle,
  every 5 s for 20 min after 10 mL of the base: at most 3 of the 16 change by more than 10 on the eye metric in any
  5 s (where the cloud's top passes); clear at 6.3 min; the sludge at 3 % of its bulk, packing to 6.6 %.

### The golden records that moved beyond resolution (9b-9c, after main's 403-409)

`make remote-check RE='^(verify_golden|verify_keys)\.'` on the merged branch: 12 experiments move a reading past its
resolution, 31 move within it, the rest are the same digest for digest. Every report's answer is within its
resolution in all 12 (the copper recovered, alum's and ammine's yields and waters, the chloride's and the sulfate's
concentrations, the heat to melt a gram of ice, the cryoscopic constant, MgO's formula). What moved:

| experiment | most | what moved, and why |
|---|---|---|
| alum | 350 | the dish's temperature as "until the trihydrate is gone" is met (495 → 530 °C, a heating dish); its bath's ice by 0.34 g |
| magnesium_oxide | 144 | the crucible as "dry, and the hydroxide gone" is met a second sooner (423 → 408 °C): its wet powder settles, the step in 2467 steps where it took 1411 |
| gravimetric | 95 | the crucible's cake holds its pores' liquor (0.96 g of water where 0.66 g drained): its washes leave more of it (200 µS/cm against 104, pH 3.41 against 3.69) |
| ammine | 21 | its ice bath's ice by 0.21 g at "dry" |
| rates | 18 | "stirred up" (95 % held) is met as the oxide is tipped in (a falling cloud, all held); the blank holds every grain where it held 95.5 %, and the last 4.5 % no longer adds 0.013 to A after it: each run's 0.050 comes a third later (the whole 620 → 862 s), its cuvettes cooler at their ends (by up to 1.8 °C) |
| heating_curve | 16 | "all of it melted" later (3678 steps against 3333): the cubes beside it warmer by then (12.5 → 14.0 °C) |
| copper_cycle | 15 | the funnel's temperature (35.1 → 36.5 °C): a tip takes each layer's share, a pour counts what left |
| precipitate | 13 | 0.12 g less water boiled away by "flame off" (a bed of the black oxide on the floor) |
| freezing_point | 7 | its bath's ice and salt (K3: a stirrer holds up what its work pays for, the rest lies on the floor) |
| freezing_ideal | 4 | the same bath (0.04 g of ice, 0.016 g of salt) |
| sulfate | 2 | the crucible at "until it is dry" (88.6 → 88.4 °C) |
| demo | 1.4 | the beaker's water by 0.014 g |

Approved by the user (2026-12-12) and re-made (`make verify-record APPROVED=1`).

**Again over Stage 404** (each wait ends where it is met), which landed meanwhile and made every record again too:
`make remake` found 11 beyond both sides' records on the merged build. Against main's (404's), on the runners:

| experiment | most | what moved |
|---|---|---|
| magnesium_oxide | 145 | the crucible at "dry" (423 → 408 °C), as above |
| heating_curve | 16 | the cubes at "all of it melted" (12.4 → 13.9 °C), as above |
| precipitate | 11 | the beaker's water at "flame off" by 0.1 g, as above |
| separate | 9.4 | the filtrate's water at "until filtered" (40.58 → 40.68 g): the funnel's solids settle by the column profile, and 404's wait ends where that is met (within resolution over the old waits) |
| alum | 8.6 | its bath's ice by 0.09 g (404 took the dish's 350 away) |
| copper_cycle | 7.4 | the funnel (69.1 → 68.4 °C), as above |
| freezing_point, freezing_ideal | 5.4 | their bath's water by 0.05 g, as above |
| gravimetric, sulfate | 1.2 | the wash water's conductivity (0.760 → 0.765 µS/cm; 95 against the old main's) |
| demo | 1.1 | the flask's water by 0.011 g |

Approved by the user (2026-12-12) and re-made on the merged build (`make records APPROVED=1`).

### The demo's record (9b-9c)

The demo's session moved within resolution (`chem_tool bench data/sessions/demo.json --check`: 637 readings moved,
the most by 0.918 of one): its beaker's and flask's water by 0.009 g (0.918 of a balance's 0.01 g), the flask's conductivity by 0.064 of one, the
pentahydrate left by 0.027 of one. Re-recorded (`make sessions`); the pressure session is as it was.

### The GPU's picture (9d, 2026-12-12)

`make screenshots` (O4: the GPU's settled picture against the truth) on this branch and on main at 73e28e6b, the same
Mac: each shot's largest difference and visible pixels are main's to within one or two (both fail O4 at the demo's
flask: 3_pour_panel 4 visible, 4_infrared 6-7, 14_held 5; its frames themselves part between double and single
precision there, main's own, not this stage's). One run's 4_infrared had 126 visible at the receiving beaker's floor
and the next none: a drop landing as it settled.

`haze_back` read the exact form `1/tau - u/(1 - u)` from a haze of 1e-3: two terms near 1/tau, a half apart, so single
precision lost 6e-8 of 1/tau in each (4e-5 of the half at 1e-3 on the CPU's float, more on a GPU's log). Below a haze
of 0.39 (tau 0.49) it is now its series to tau^5 (1e-8); above it, the exact form, well conditioned.

### The third look (2026-12-12): a cone that jumped, a clock that flickered

The user: the solids' cone changes abruptly (a size, or gone), and "keeping 1/112x" flickers at any speed.

- **The cone.** The kernel's layers change smoothly; the view's split of them into what lies (the cone) and what is
  held (the haze) did not: whole layers from the floor up, the lowest one lying where its grains fell through it within
  a second at its own share. Its share rising, hindered settling slowed them and it stopped lying; the lowest layer
  held up to 17 % of the solids. Played frame by frame on the precipitate bench (10 mL of the base), what was held
  stepped 0.53 → 0.62 in a quarter second at 78 s, and 1.00 → 0.82 at 59 s.
  Now (`cloud_of`) what lies is what is under the height at which the column's share first falls under the bed's
  (the flocs' network: their gel point), each layer's share read at its middle and between middles linearly, the line
  through the lowest two carried to the floor (and the highest two to the top); within a layer, its own solids by the
  part of it under that height. It is continuous in the layers' shares and in the bed's (which falls as the flocs
  grow), and a layer parted or merged moves it little. Two rules tried first failed: the excess over the layer above
  (a layer parted into two alike halves had none: the cone lost 8 % at 47 s), and a part linear in the share from
  three quarters of the bed's (the vortex's cloud stands at 84-91 % of its gel point: most of it lay).
  Played again: the cone grows by at most 2.5 % of the solids a quarter second (while the flocs run away, 57-65 s:
  the bed's share falls 25-fold), and what is held rises only where a bed consolidates (its top's share falls under the
  bed's again): 2 % over 7 s on the precipitate bench, 0.02 % in the vortex's; test_vortex's "held never rises" allows
  a thousandth a second. What lies takes the volume of its own share or the bed's, whichever is the more
  (Σ rests / max(share, bed)): a cone's part of a clear layer is not a layer's whole liquid (flocs_lab's bulk, where
  the grown flocs' bed falls to 0.4 %).
- **The records again** (the cone's rule on main through Stages 426, 429 and 352), against main's on the runners: the
  same 11 as over Stage 404, for the same reasons. magnesium_oxide 144, rates 20 (the a45 cuvette's end 39.4 → 37.4
  °C), heating_curve 16, separate 9.4, precipitate 9.2 (the beaker's water at "acid" 90.23 → 90.32 g), copper_cycle
  7.4, freezing_point and freezing_ideal 5.4, sulfate 2.0 and gravimetric 1.2 (the wash water's conductivity 0.761 →
  0.769 µS/cm), demo 1.1. alum is within resolution. Approved by the user (2026-12-12) and re-made (`make records
  APPROVED=1`). Checked again with a stir's lift paid by the mains (below), on main through Stage 435: the same 11,
  each by the same most; the other 76 within resolution or the same. Re-made on that build.
- **The clock.** A frame runs whole steps, each a frame's span at the speed at most (D1), in a 3 ms budget. The
  precipitate bench's step costs 1.6-2.5 ms here against main's 0.5 (its 10-18 layers' cells: per step, check 0.6-0.75
  ms, stratify 0.25-0.35, react 0.25-0.35, equilibria 0.2-0.27; the Pitzer excess the hottest, each layer's
  composition its own). One step fits a frame; a frame longer than 1/60 s loses its rest: "keeping 1/112x" is a frame
  of 18.7 ms. The user's choice (2026-12-12): a speed stage after this one. Asked why settling needs 18 cells where a
  gradient across two would do, the user chose (2026-12-12) that stage to replace the layer cells with Kynch's zones:
  one liquid cell (its liquid is alike from top to floor; only its solids' heights differ), clear over a cloud at its
  own share over a bed, their fronts' heights saved and moved at Kynch's speeds by the law of the step (the cloud's top
  at its hindered fall, the bed's top by the flux's jump), the haze by height and the cone read from them.

### A stir's lift after Stage 426 (2026-12-12)

Merged over Stage 426 (a column's potential energy in the ledger), `lab_tests.vortex.6` failed T2: a stirrer
starting under 3 g of copper oxide lifts it through 150 mL of water in its first step, and 426 took the rise
(0.44 mJ) out of the liquid's heat: the world's entropy fell by 1.5 µJ/K. 426's own stirred case passed only by the
mixing of its two solutions' entropy; a solid lifted mixes nothing. A stirrer's work is not booked as heat (§20), so
its lift cannot come out of the heat either. The user's choice (2026-12-12): from the mains. A world with a column
has a reservoir of the stirrers' work beside gravity's (`World::stirs_cell`, WORK_KELVIN, made by `weigh_columns`,
an edge to gravity's); a stirred column's rise crosses from it to gravity's, its cells' heat untouched, its row
(`Weighed`) the stirrers' reservoir's alone; a fall, stirred or not, warms the cells as in 426. 426's stirred test
holds it (gravity takes Linden's 20 µJ, each row the stirrers'), and the reservoir test that a column's world has it
and a world with no column (a conduit's) does not. Saved as a cell's `stirs` (state's since 316). Every world with a
column has one cell more, so every digest moves: the records made again on main through Stage 435 (below).

## The fourth look and Kynch's zones (phase 10, 2026-12-13)

**What the user saw.** "It just flickers from 1 layer to 3 layers, to 2 layers, back to 1, the solids cone grows
larger, becomes smaller." From their save (the precipitate bench at 233 s), played frame by frame at 1x: the column
parts and merges its layer cells several times a second (7, 8, 9, 7 …: a layer parted for resolution, its halves
merged again as alike), and each time what lies moves by 3 % of the solids (held 34.0 % → 37.1 % → 34.0 % in half a
second) and the bed's share with it (1.02 % ↔ 1.12 %: the lowest layers merged or parted). Its profile is not
monotone either (a 2.35 % layer over two of 1.18 %), so the cone's rule ("what lies under the height where the share
first falls under the bed's") jumps by whole layers as the bed's share crosses one of theirs. The layer cells are the
cause, and the step's cost (the third look's clock) with them.

**The user's choice** (2026-12-13): Kynch's zones in place of the layer cells, in this stage.

**The design.**
- **The kernel as main's.** A column's sinking solids go to its lowest liquid at once (Stage 47); 316's settling
  between layers goes (`Simulation::settle`, the parting for resolution, `CellMeta::settling`, `lay_solids`), and a
  settling vessel is one liquid cell again. The stirrers' work's reservoir stays (a stirred column's rise, the user's
  choice: Stage 426's mixing of two liquids is still a rise).
- **The zones are the vessel's** (`Item`, saved and digested, as Stage 32's held-up share was): a profile within its
  one liquid cell, which the pours, the picture and the flocs read. Of its sinking solids (those of many grains; a
  lump lies whole), `held_m3` are held up in the cloud, the rest lie in the bed. Heights are volumes from the floor
  (its liquid's and solids' bulk under them): the bed's top is what lies over the bed's share (`bed_share`, the
  flocs' gel point, packing as it drains), the cloud's top `cloud_m3`; the cloud holds `held_m3` at one share
  φc = held / (cloud − bed); clear liquid over it.
- **Each step** (the lab's, after the kernel's), at its flocs' law v(φ) (`law_of`, as phase 9):
  - the cloud's top sinks at v(φc) (the shock between clear liquid and the cloud: f(φc)/φc), the bed's top rises by
    the shock between the cloud and the bed, the bed taking f(φc) φb/(φb − φc) of solids a unit of area a second;
    where the cloud's top meets the bed's, all lies;
  - solids born (a precipitate, a powder poured in) join the cloud; where there is none, a cloud through the whole
    liquid (its top at the level: as thin as they are few, so its haze grows from nothing);
  - solids lost (dissolved) leave the cloud and the bed by their shares;
  - the level falling past the cloud's top (a pour, evaporation) takes the cloud's top with it;
  - stirred (K3): the cloud's top at the level, and the bed lifted into it as far as the stirrer's work pays
    (MIXING_EFFICIENCY of it against the cloud's `lifting_w`), as fast as the liquid turns; what the work cannot
    hold settles back by the law.
- **A pour from the top** takes the solids of the slice it takes: none of the clear zone, φc of the cloud, φb of the
  bed; a drain from the floor takes the bed first.
- **The picture** reads them: the held-up solids by height (0 under the bed's top, φc over their mean between the
  fronts, 0 over the cloud's top: each sample its height's mean, so a front moving by a hair moves a sample by a
  hair), the cone what lies at the bed's share. Every one of those is continuous in the fronts, and the fronts move
  continuously: nothing parts or merges.
- **What is given up**: a profile inside the cloud (Kynch's rarefaction under it: one share from the bed to its
  top), §20; and the column's weight of solids settling within one cell (Stage 426's books what crosses between
  cells: a precipitate's settling, some microjoules, is not booked), §20.

**What was built** (phase 10). As designed, with what the tests found:
- **The kernel is main's** but for the stirrers' reservoir, `landed_kg` and `MIXING_EFFICIENCY` shared; the settling
  law's helpers moved to `lab/flocs.hpp` (`Law`, `settling_speed`), `lifting_w` and `many_grains` gone (a lump is a
  species of fewer than 1000 grains, per species), `test_settling.cpp` with them.
- **`lying_m3` below 0 is "all of it lies"**: an Item's default, so a bench set out, a dry vessel and a save older than
  the zones all lie without a step at open; a clear liquid's is 0 (a precipitate born in it is a cloud); dry or empty, -1
  again. Saved whenever it is 0 or more, so a save and its load go on bit for bit.
- **The cloud is mixed to its level while its liquid turns** (a stirrer, and its swirl dying down: as before, what it
  holds settles toward what the turning pays for) **or while a stream landing in it holds all it holds up**: the first
  build left the cloud's top where the precipitate was first born while the pour went on raising the level (clear
  liquid over it during the pour). And with a dying swirl the cloud fell faster than M7 off's (`knobs_rates.8`); now
  both hold what the turning pays for. A stream lifts nothing off a bed (a decanting pour into a beaker with a
  sediment stirs none of it up).
- **Traces born with no cloud lie** (under a millionth of the solids, as a thinning cloud's last does): after the cloud
  had settled, the equilibrium's last nanomoles born every few frames made a whole-depth cloud that vanished again 13
  frames later (invisible, a flicker all the same; the frame test found it).
- **The flocs form in some 15 s under the pour's stream** (8 µm at 5.7 s, 125 µm at 10 s, the cap at 15.7 s: the
  stream's shear, G 30-170 s⁻¹, at 0.25 % solids, orthokinetic), against 65 s in phase 9, whose pour landed as a
  layer on the copper solution and made its precipitate at their interface. The precipitate bench with 10 mL of base:
  the cloud's top sinks 0.84 → 0.41 of the depth over 85 s while the sludge rises to 0.36 to meet it at 110 s, the
  sludge at 0.6 % packing to 6.4 % in 20 minutes; with 25 mL the cloud reaches its gel point and lies as a network that
  sinks under half its depth at 4.75 minutes, under a quarter at 10.75. Played frame by frame at 1x for four minutes
  (25 mL, `flocs: Kynch's zones played frame by frame`): held up moves at most 0.024 % of the solids a frame, what lies
  0.014 %, its seen top one of 64 samples, nothing back and forth, at most one of sixteen heights' colour changing in a
  second.
- **The stirred, tilted beaker** (`pour.3`) holds up 99.1 % of its oxide, not all: the stirrer's work at its settling
  law's speed (K3), not Stage 32's Stokes grains.

**The records** (phase 10, against main's at 57fcd34e, `make verify-check` on the runners). Every strict run passes;
eight moved beyond their resolution, each by the stirrers' reservoir (a stirred column's rise is the mains' work, not
its heat, so a stirred ice-salt bath melts and dissolves otherwise):

| Experiment | Most moved (resolutions) | The reading |
|---|---|---|
| freezing_point | 541 | step 14 ("all ice", above 9.9 g): the record's water fully frozen at -3.75 C, now met with under 0.1 g still liquid at 0.00 C, so its pH reads 5.41 (none before); its bath 1.7 g more ice, 0.56 g more salt undissolved |
| alum | 199 | its ice bath, some 2 g of ice at step 19 |
| freezing_ideal | 41.8 | its bath's ice, +0.42 g |
| copper_cycle | 16.4 | the funnel 34.72 -> 36.36 C |
| heating_curve | 15.9 | the cubes 12.35 -> 13.94 C at step 12 |
| ammine | 5.18 | its bath's water, -0.05 g |
| precipitate | 3.21 | the beaker's water, +0.03 g |
| demo | 1.22 | the flask's water, +0.012 g |

`rates` is not compared command for command (its "Stirred up" steps pass at once: 26 commands, not 30), as in phase 3;
its time moved (about 25 min). Approved by the user (2026-12-13) and re-made (`make records APPROVED=1`, `make sessions
APPROVED=1`: the demo's session within resolution of the moves above, the pressure session's within it); no golden
record moved past its shares; the shares' smoke passed on the runners.

**The cold compile** (the user, 2026-12-13: "did you make the shader compile time worse? … optimize your
additions"). Measured on the GPU (`make compile-cost`, main at 57fcd34e): 195 s summed over the passes against main's
183 s (+6.6 %), 64 s against 56 s on the clock (four side by side). Each pass's written-out size (`pass_compile.py
--print`, what the device compiles) was +8 to +13 % against main before the trims, +5 to +7 % after the first (one
call of the flocs' lattice, `held_at`'s scale read once); a third trim gives `bubbles_seen`, `animated_at` and
`haze_along` the caller's `held_at` (it was written out in every inlined copy of `bubbles_seen`: 52 in the screen's
pass), 0.9 to 1.4 % more: SCREEN 375852 → 393852 (+4.8 %), BEAMS_LEAN 136222 → 144268 (+5.9 %), CORRECT 267636 →
283370 (+5.9 %). `make pass-ab` against the commit before it: every mark of the 13 plays the same bits in double
precision; in single, the bench play from its ninth mark 88 pixels of 32400 not the same bits (9 over 1.0 on the eye
metric, the worst 1.72, none visible: a history's rounding, as the first trim's).

## The fifth look: the cone's edge at 0.1x (phase 11, 2026-12-13)

**What the user saw.** "Smoother, but there's still this strange solid cone size flicker … as if the size grows
suddenly and then immediately shrinks back to be slightly larger than before. This happens with a 10x slowdown. Below
that it's consistently smaller, and above that it's consistently larger." From their save (the precipitate bench at
56 s, 0.1x), played frame by frame: the lab's zones and the composed scene grow smoothly (the heap's height by
0.012 px every 8-9 frames). The pass, on the CPU as the GPU runs it (single precision), over a column through the
beaker: the bed's pixels were started again every 2-4 frames, and each time showed their fixed estimate alone for a
frame, 12 % of the light from the truth at the bed's edge (it reads the held-up solids where its beam enters the
beaker; its corrections read them along the bent rays, a row lower). At 0.1x one frame in six or so; faster, every
frame (consistently one way); slower, few. Three causes:
- **Water's vapour drawn as a gas's bubbles.** The hydroxide's slow dehydration (`hydroxide_dehydration`, Cu(OH)2 →
  CuO + H2O(g)) made a quantum of water vapour every other step, and `bubbles_into` drew it as a reaction's gas leaving
  in bubbles: the beaker's bubble row on and off every frame, its tag with it. A vapour of the vessel's own liquid
  condenses in it under its boiling point (`condenses`): no bubble of its own; what boils is the heat's.
- **The solids' long-wave row summed in float**: a mixture of like reflectances (hydroxide and oxide, 0.1 each)
  moved its last bit as the masses moved, and the beaker's tag with it, every few frames. Summed in double, as the
  visible reflectance is.
- **The first frame of a restarted history** (the cause of what was seen). The bed grows by a 64th of a pixel every few
  frames (Stage 431's grain), and its pixels' rays move with it: Stage 440 halves a settled history whose estimate
  did not move, but these never settled. Now a young one (under 128 points) that has taken a batch since its rays last
  moved (half a point: the heap's height and its lying shape move on neighbouring frames), its fixed estimate moved by
  under a hundredth on the eye metric, keeps what its corrections found at one point's weight (half of one where it was
  re-keyed the frame before), and the next frame's fresh points outweigh it (GAME_SPEC §12.2). The test `flocs: a
  settling bed's edge at a tenth of the clock`, over 240 frames of the pass on a column through the beaker: a row's most
  from one frame to the next 1.6 % of the light (10 % with the old rule), the worst 1.6 % from the truth (unsettled
  pixels' noise, both ways; 9.5 %), 32 histories started again (8,068). O12 (`test_kept`: the picture with beams kept
  against none kept) holds, its worst 3.58 (the bound 4); `pass-ab`'s tubes carried, 7 pixels visibly from the truth
  against main's 6.
- **Tried and given up**: any history with points halved, settled or not (the bed 0.8 %, but a carried tube's
  neighbours, re-keyed at every frame, kept corrections found along rays that had moved: `pass-ab`'s tubes, carried,
  42 pixels visibly from the truth against 19, Stage 77's ghost); a bound on the estimate's move alone (a hundredth, a
  twentieth: the carry's estimates move as little); the batch's rule with a twentieth's bound (O12 broken, kept beams
  5.2 on the eye metric from none kept in the bench's play, its bound 4) or a thousandth's (the bed's re-keys move its
  estimate by more: 909 started again); what the pixel sees of its layers unchanged (the carry's pixels
  see theirs unchanged too); the beam's rays within a 16th of a pixel of its record (the bed's did not hold, and it
  added code to every pass). What tells the two apart is a batch taken between re-keys: the bed's pixels take one
  every few frames, a carried tube's neighbours none.

The user's other note, "a lighter green-blue layer at the bottom which appears suddenly with significant thickness",
is not in the save's moment (the truth across the beaker there: the bed's rows as light as the cloud's); a save at
that moment is asked for.

## The sixth look: a clear band under the cloud, and the cloud the sludge's colour (phase 12, 2026-12-14)

**What the user saw.** The flicker gone; "is it expected for there to be a clear section both above and below the
cloud? Also, with the cloud, the cone cannot be seen through it"; then "the cloud has the exact same color as the
cone, so it looks like they aren't different at all … wouldn't it be possible to see some light through the edges of
the cloud near the edges of the vessel?"

- **The clear band under the cloud is the drawing's.** The lab's zones are level: the bed from the floor to its front
  (`Zones::bed`, the solids lying over `bed_share`, across the vessel), the cloud from there to its top, clear over it
  (Kynch: nothing clear between a cloud and its sediment). The drawing drew the bed's bulk as a dry powder's cone
  (35°, `REPOSE`) of the same volume: beside it, under the bed's front, nothing (clear), and in the middle its peak in
  the cloud. A precipitate born through its liquid rains onto the whole floor, and a floc sludge flows level: it is
  drawn level, its top the bed's front, so the cloud rests on it. A powder put in at a place keeps its cone.
  **Built (phase 12):** `contents::lying` takes the pile's `slope` (a dry powder's repose by default; 0, a flat
  section alone), and the scene gives a sludge of flocs (`bulky` over 1) none, in the traced shape and in the fixed
  estimate's heap (its foot past any vessel, `SLUDGE_FOOT_PX`). The lab's pour reads its solids as a heap's, as it read
  their bulk: no digest moves. The precipitate's beaker at 55 s, 120 s, 600 s: the cone (26, 38, 24 px high) became a
  layer (5, 12, 4 px), the cloud on it with nothing clear between; seen through the glass the sludge is its solid's
  own pale blue (a ray from the wall meets it with no liquid crossed: the cone, behind liquid, looked deeper). The bed
  test: drawn anew in 7 frames of 240 (a level rises slower than a cone's peak), no history started again, a row's
  most from one frame to the next 0.8 % of the light, the worst 1.3 % from the truth.
- **The cloud opaque is right.** Copper hydroxide from a classroom's amounts (some 1 mmol in 20 mL, its solids 0.15 % of
  the volume), grains of a micron across a beaker: an optical depth of 100 to 200 (some 40 with its flocs' clumping,
  `(d/d₀)^(2−D)`); a shape is made out through one under 3 to 5. Opaque to images, a fresh precipitate is.
- **The cloud the sludge's colour is not.** Its grains throw most of their light forward (g some 0.85 for a micron):
  its transport depth across the beaker some 4, so a quarter of the light from behind comes through diffusely, and a
  finite cloud absorbs less than a deep sludge: a real one is lighter and paler than its sediment, palest at the walls.
  The pass's haze is single scattering: what it scatters is lost from the ray and the room's light, coloured by the
  solids' reflectance (a deep powder's, its many scatterings already in it), is put in its place, so a cloud a few
  depths thick returns what the sludge's surface does. Kubelka and Munk's two fluxes would give it, their deep limit
  today's picture: a stage of its own, the user's choice (T-LIQ-19, Stage 457, `docs/roadmap/ROADMAP.md`).

## The train (2026-12-14)

The first train (run 49283380394) failed `lab_tests.verify.9` (Stage 299: a strict run in parts from points in a
step's wait joins digest for digest). Not the lab: a frame-by-frame comparison of the whole run's saves and the
resumed part's found none apart. In rates' tutorial "Stirred up" waits for its grains held up past 95 %; with grains
born held up the wait is met as the oxide goes in, so the tutorial passes it with the step before and the strict run
writes no line for it (the records made again at phase 12 have 25 lines a run, not 29). A point's `lines` was its
step's index, one past the record's lines after it, so every part after it was compared one line off. `verify.cpp`
now counts the lines written (`lines`, from a part's first line), and the test holds `lines` to its step or under it.
Every verify entry passes; no digest or record moves.


## Open

- (Found at the train) What a vessel's solids are (`grain_m`, `fine_share` and the rest: a cache) is refreshed by a
  step's settling and by a view; a pour reads it through `carried` and `zones_of` before the step's settling, so a pour
  in a lab's first step after loading reads none where the run it was saved from had the last step's. Not met by any
  experiment's parts; refreshing it in `zones_of` would move what a pour carries by a step's change of the solids.

- **One floc size.** Real flocs span sizes, and a settling cloud has a blurred top and a range of fronts (Kynch's);
  here one share from the bed to a sharp top, and the vessel's one floc size. A population of sizes would
  take the runaway's last quarter minute away (now in the first minute after the pour, as the flocs form).
- **A pour from a command lands in one step**: its stream's energy is given up over SWIRL_SECONDS after it, as a
  hand's pour's over its seconds; the flocs grow alike to within the first minute.
- **One share a zone.** The cloud is at one share from the bed to its top (Kynch's rarefaction under it, where the
  share rises toward the bed's, is not drawn), and the bed at one, its mean (a sludge is packed deeper than at its
  top). Each front is sharp; what a range of sizes would blur is the open item above.
- **The solids' weight settling within one cell is not booked** (§20): Stage 426 books what crosses between a
  column's cells; a precipitate's settling, some microjoules, stays in the liquid's heat.
- **A cloud drawn as a deep powder** (the sixth look): its haze single scattering, so a cloud is its sludge's colour;
  T-LIQ-19, Stage 457 (two fluxes).
- **A floc's turbidity for the instruments.** The haze drawn thins as its grains clump; the spectrophotometer still
  reads the grains (it moves `rates`' readings through a settling cloud), so a stage of its own.
- **One floc size, like meeting like**, grows by its own falling past some 20 µm faster and faster (15 s from 75 µm
  to the cap), where flocs of every size would grow over a longer while.
- **One floc size a vessel**: a sediment of sand and a fresh precipitate settle at their volume's mean speed.
- **Tambo and Watanabe's (1979) floc density function** for aluminium flocs and Jarvis's (2004) ferric flocs' fractal
  dimensions could not be read (scans, a 403). D is design; the cap is calibrated with it to the measured fall.
