# TDD 1492: a heap drawn as its grains (Stage 1492)

GAME_SPEC §12 (the optical pass: what a ray takes for a sediment, Stages 30, 473, 490, 891), §9 "Sizes" (Stage 509), §11
"Drawn as drops" (Stage 441: dew and frost, the texture this one is modelled on), §12.3 "A crystal's face is a mirror"
(Stage 584); invariants `SM1`, `O9`, a new `O54`. The track "Material textures" (the user, 2026-12-21), its first stage.

| Phase | What | Status |
|---|---|---|
| 1492.0 | This design, the failing tests, the code map | Written 2026-12-25 (this document; `native/tests/game/test_grains.cpp`) |
| 1492.1 | The mock-up asked of the inbox (§9), before any code | Owed: the stage opens with it |
| 1492.2 | Habits fetched and gated (`data/grains.json` "habit", `docs/DATA_SOURCES.md`, `data/sources.json`) | Owed (§2.2) |
| 1492.3 | The scene's grain block (a set's grains: size, habit, faces' index); the pass's `grain_seen` and the truth's | Owed (§3, §10) |
| 1492.4 | Frame cost measured; records made again; the user's look | Owed (§5, §8) |

## 1. The request

The user (2026-12-21), the track: "Material textures: some materials should have textures, for example beads could have
some texture to them, or crystals, etc. These should mainly be physical property textures over existing geometries,
like dew and frost."

The order agreed with the inbox: (1) grains: a heap or a sediment drawn as a lattice of its grains, their size from
GAME_SPEC §9 "Sizes", their shape from each species' sourced crystal habit, their faces as Stage 584's mirrors; fine
powder near flat; (2) crusts and residue on glass (a later stage); (3) beads (a later stage). This stage is (1).

Today a heap or a sediment is one flat colour: its set's `SOLID_ROW` (the mass-mixed reflectance of its solids,
`add_powder`, `wet_powders`), shaded as a whole by the room's light (`body_does`: `colour * through * l.solid`). Its
outline is physical (a cone at the angle of repose over a level, its strata each their own set: Stages 316, 473, 476,
500), its grains are not drawn: a heap of rock salt and a heap of icing sugar of one salt look the same.

## 2. The physics

### 2.1 Grain size

Each solid already carries what the texture needs: its count of equal spheres and its amount (GAME_SPEC §9: the mean
size "derived: the solid's volume shared equally among its particles, as spheres"; `SubstanceView::size_um`,
`particles`), and each stratum its grains' mean diameter by volume (`ItemView::Stratum::grain_um`, Stage 500) and each
solid's count in it (`Stratum::grains`). Sizes of several classes (Stage 509, up to eight a cell) are kept by the
kernel; what reaches the view is one mean a solid. The texture is drawn at **one size a set** (a stratum's set, or the
vessel's own): its Sauter mean (volume over area, the size by which a face is tiled: `Σ n d³ / Σ n d²` over its solids),
not the mass mean, since a face shows grains by their area. A size distribution within the set is drawn by each grain's
own growth (dew's `coat_growth`, a hash a cell): the lattice's spread is its own (±4 % today's dew; for grains, the
spread a sieved salt shows, §11 Q3), not the kernel's classes.

What the benches set out, at the bench's scale (`glass::PX_PER_CM` 11.75 at 1x; the view 1x to 16x, a bench's first
view fitted, at most 4x):

| Bench | Solid | Grams, particles | Mean diameter | Pixels at 1x / 4x / 16x |
|---|---|---|---|---|
| lab | sodium_chloride | 20 g, 1e6 | 260 µm | 0.31 / 1.2 / 4.9 |
| hydrate, standard | copper_sulfate_pentahydrate | 10 g, 2e6 | 161 µm | 0.19 / 0.76 / 3.0 |
| carbonate | malachite | 10 g, 2e6 | 136 µm | 0.16 / 0.64 / 2.6 |
| demo | malachite | 5 g, 2.5e6 | 100 µm | 0.12 / 0.47 / 1.9 |
| activity_series | zinc, copper, magnesium, iron | 0.5 g, 3 / 20 / 60 / 3000 | 3.5 / 1.75 / 0.97 / 0.34 mm | 4.2 / 2.1 / 1.1 / 0.4 at 1x |
| seed | copper_sulfate_pentahydrate | 10 mg, 1 | 2.0 mm (one crystal) | 2.4 at 1x |
| specific_heat | aluminium, iron, copper, lead | 30 to 100 g, 1 | 2.8 cm (one block) | 33 at 1x |
| strata tests | copper_oxide | 20 g, 2000 | 1.4 mm | 1.7 at 1x |

So most heaps are under half a pixel at 1x (flat, as today, §3.3), show their grains from 4x, and are plainly grains at
16x: the zoom is where this stage is seen. The last rows are no heap of grains at all but a few pieces, or one: §3.4.

### 2.2 Crystal habits: what the lab has heaps of, and where each habit comes from

The solids a bench sets out by their grams (every `data/benches/*.json`, `data/species.json`'s phase `s`; the third test
lists them again from the data) and the precipitates the lab makes that lie as sediment. A habit is three numbers, the
few-parameter profile of a grain's shape (the user's rule: cells with few-parameter profiles, one general model):

- **shape**, one of `cube`, `prism`, `plate`, `needle`, `rhomb`, `round` (the family of the faces it shows lying on a
  heap: what decides how many faces, at what turn, a grain shows);
- **aspect**, its length over its width (a needle's over 1, a plate's under; 1 equant);
- **faceted**, 0 to 1: a rounded grain's (an aggregate, a ground powder) to a crystal's flat faces (what share of its
  face is one mirror, §3.2).

| Species | Mineral | Habit expected (to be checked against the source) | Candidate sources |
|---|---|---|---|
| sodium_chloride | halite | cube, 1, 1 (cubes; rock salt cleaves to cubes) | Handbook of Mineralogy "halite" (Habit); CRC Handbook "Physical constants of inorganic compounds" (form "wh cub cry"). **To be fetched** |
| copper_sulfate_pentahydrate | chalcanthite | prism, ~1.5, 1 (short prismatic to thick tabular, triclinic) | Handbook of Mineralogy "chalcanthite"; Mullin, *Crystallization* (4th ed.), habits of hydrates. **To be fetched** |
| malachite | malachite | round, 1, ~0.2 (synthetic basic carbonate: spherulites of fine needles) | Handbook of Mineralogy "malachite" (natural: acicular, botryoidal); a synthetic powder's SEM (literature). **To be fetched** |
| copper_oxide | tenorite | round, 1, ~0.3 (a ground or a precipitated powder, irregular) | Handbook of Mineralogy "tenorite"; the supplier's form (wire, powder). **To be fetched** |
| sodium_bicarbonate | nahcolite | prism, ~2, 1 (monoclinic prisms, tabular) | Handbook of Mineralogy "nahcolite". **To be fetched** |
| sodium_acetate | (none) | prism, ~2, 1 (monoclinic prisms, of the trihydrate) | CRC Handbook (form); PubChem "Physical description". **To be fetched** |
| calcium_hydroxide | portlandite | plate, ~0.3, 1 (hexagonal plates) | Handbook of Mineralogy "portlandite". **To be fetched** |
| calcium_carbonate | calcite | rhomb, 1, 1 (precipitated calcite: rhombohedra) | Handbook of Mineralogy "calcite"; precipitated CaCO3 SEM. **To be fetched** |
| potassium_nitrate | niter | needle, ~4, 1 (orthorhombic prisms, acicular) | Handbook of Mineralogy "niter". **To be fetched** |
| potassium_chlorate | (none) | plate, ~0.4, 1 (monoclinic tablets) | CRC Handbook (form "col mcl cry"). **To be fetched** |
| potassium_hydrogen_phthalate | (none) | plate, ~0.4, 1 (orthorhombic plates) | the standard's supplier sheet; literature (KHP crystal growth). **To be fetched** |
| ammonium_chloride | salammoniac | cube, 1, 1 (cubic; sublimed: dendrites) | Handbook of Mineralogy "salammoniac". **To be fetched** |
| sodium_carbonate | natrite (anhydrous) | round, 1, ~0.3 (soda ash: a granular powder) | CRC Handbook (form "wh hyg powd"). **To be fetched** |
| copper_sulfate | chalcocyanite (anhydrous) | round, 1, ~0.3 (a powder dried from the hydrate) | CRC Handbook (form). **To be fetched** |
| manganese_dioxide | pyrolusite | round, 1, ~0.2 (a black powder) | Handbook of Mineralogy "pyrolusite"; CRC Handbook. **To be fetched** |
| iodine | (none) | plate, ~0.2, 1 (orthorhombic flakes; its deposits Stage 584's needles stand) | CRC Handbook ("bl-blk orth cry"); Stage 584's source. **To be fetched** |
| magnesium, zinc, copper, iron, aluminium, lead | metals | round, ~1 (ribbon, turnings, granules, filings, shot: the supply's form, not a crystal's) | the supply's own form, by bench; **the user's choice** (§11 Q4) |
| ice | | habit_none: drawn as a bed seen through (Stage 490), no opaque heap | |
| pmma, polystyrene, nylon_66, pet, polypropylene, polyethylene | plastic beads | habit_none: the track's third stage (beads) | |
| Precipitates made in the lab: barium_sulfate, silver_chloride, copper_hydroxide, calcium_carbonate, lead_ii_chloride, magnesium_hydroxide, iron_ii_hydroxide, zinc_hydroxide, aluminium_hydroxide, gypsum, brochantite | barite, chlorargyrite, spertiniite, ... | precipitates: round, fine, faceted low (their flocs and fine grains, under a pixel at any zoom but the coarsest) | Handbook of Mineralogy (the `grains.json` indices' source already: one more of its fields); precipitate SEM literature where the mineral's habit is not the precipitate's. **To be fetched** |

The Handbook of Mineralogy (Anthony, Bideaux, Bladh and Nichols; already `grains.json`'s indices' source, `anthony2026handbook`)
gives each mineral's "Crystal Data: Habit": the one source for most rows, its licence "facts" as the indices'. Where a
precipitate's or a laboratory chemical's habit is not its mineral's, a measured description (SEM of the precipitate, the
CRC Handbook's form) is preferred; a habit set by eye is declared in `docs/DATA_SOURCES.md` as calibrated, as Stage
584's k was. The aspect and the faceted share are rarely given as numbers: they are read from the source's words ("short
prismatic" 1.5, "acicular" over 4, "tabular" 0.3) by one table in `docs/DATA_SOURCES.md`, the gate test reading the words
back (§6).

The habits go in `data/grains.json` (beside each precipitate's index, already a grain's optical data), a table
`"habit": {species: {"shape", "aspect", "faceted"}}` and `"habit_none": {species: why}`; every number in it an entry in
`data/sources.json` (`grains.json/habit/<species>`, ctest `data_sources`); embedded as `grains.json` already is
(`native/CMakeLists.txt` 276 to 279, `lab/grains_data.hpp`), read where its indices are (`mie.cpp`, `index_of`).

### 2.3 What a grain's face does with light

A grain on a heap's face is a small body lit by the room: its faces turned every way about the heap's slope (a crystal on
a heap lies on a face: the turn of its largest face from the slope's normal is narrow, a needle's or a plate's narrower;
an equant grain's wider), each face sends:

- **its diffuse share** as the set's colour row does today, by the cosine of its face to the room's light (the room's
  light from above and the front, as the heap is lit as a whole: `body_does`'s `room`), its shadowed side darker;
- **its mirror**: Fresnel's reflectance of the grain's index at the angle the face is met (`metal_reflectance(1, n, 0,
  cos)`, the dielectric case of Stage 584's; `n` from `grains.json`'s index, or a metal's n and k from its own table),
  showing the room's light along the mirrored way (Stage 584's walk where it is affordable, the room's mean otherwise:
  §5, §11 Q2). Salt's 1.544 gives 4.5 % at normal incidence: a heap of salt glitters faintly in the room's light, more so
  under a lamp (T-BURN-12b);
- **between grains** the heap's pores (its packing 0.5, `contents::PACKING`): seen as the gaps' shadow, the light that
  reaches them twice turned aside.

Whatever the texture moves about, it makes no light: over many grains its mean is the flat colour of today (energy kept,
O54, §6). The pores' darkening and the lit faces' brightening are normalised to that mean by a factor a habit has,
computed at build time (§4).

## 3. How the grains are drawn

### 3.1 Where, modelled on dew and frost

Dew and frost (Stage 441, `lab/coat.hpp`; the pass's `coat_drops`, `coat_crystals`, `optics_pixel.glsl` 1031 to 1580)
are the pattern, and their code is reused, not copied:

- **A lattice on the face, nested in octaves.** A place on the screen is taken back to the vessel's frame (cm over its
  foot, across from its axis; `coat_local`, its turn with a pour), then onto the face it is on: round its arc by `s` (cm
  along the face at that height, `s = r φ`, `φ = asin(x / r)`) and up it by `y`. For a sediment the face at a height is
  the heap's cone (its radius at that height: `MORE z (1 − (y − level) / (top − level))`) or, under its level, the
  vessel's wall: `r(y)` the smaller of the two. One mapping for the heap seen from the front, a level seen through the
  glass, and the place a traced ray ends in the sediment (Stage 30's slot).
- **Grains at sites** (`coat_site`, `coat_hash`, `coat_unit`: one hash, the frost's and the floor cells', Stage 891), a
  site a cell, the cells a grain's size wide; each site a grain of the habit, turned by its hash, its size its own (a
  hash's spread about the mean).
- **Octaves for growth**: a grain's size passes through octaves as it grows or dissolves (a seed crystal growing, a salt
  dissolving: McCabe's law, all grains by one length), and as dew's drops do, each of the next octave's cells keeps one
  of its four children's sites (its winner), the losers fading over `COAT_FADE` of the octave: four grains become one
  twice as wide with no pop (SM1).
- **Under a pixel, the mean** (dew's `w = clamp((big px − 0.5) / 1.5, 0, 1)`): a grain under half a pixel is drawn as
  its mean, today's flat colour bit for bit; from half a pixel to two the texture comes in by that ramp. Fine powder is
  flat at every zoom (a 12 µm powder is a quarter of a pixel at 16x): no record of a fine heap moves.

### 3.2 What each grain is

A grain is drawn in the face's own measure: a superellipse (`|u|^p + |v|^p = 1`, `p` from 2 at faceted 0 to 8 at 1: a
rounded grain to a crystal's square section), stretched by its aspect along its long axis, the long axis turned from the
slope by its hash (a needle's or a plate's within a narrow cone of lying flat, an equant's any way). Within it: its faces,
a face to each quadrant of the superellipse (a cube's three seen faces from the front; a needle's two long ones), each
with a normal turned by `SHEEN_TILT`'s cone (Stage 584's: 30°, design) about the heap's normal there, from two more of
the site's hashed numbers, as `print::deposit`'s needles. A face's light is its diffuse share by its normal against the
room's light, plus its mirror (§2.3); its rim's outer fifth a pore's shadow (a drop's rim's white, `COAT_EDGE_*`, its
counterpart).

What the pass gets from the grain at a place is one achromatic number and one mirror: `shade` (what multiplies the set's
colour row: the face's diffuse share over the habit's mean, so its mean over the lattice is 1) and the face's normal for
its mirror (`fshare`, `flit` as Stage 584 keeps a face's). The colour stays the set's spectrum (everything physical is
spectral: no colour is painted; a grain only redistributes the solid's own reflectance).

### 3.3 Parameters a set carries (the scene's grain block)

In each set's `TEMPS_ROW`, after its sediment's table (free between `SEDIMENT_AT + SEDIMENT_TABLE` and `TEMPS_HOTTEST`),
`GRAINS_AT` (390), six floats:

| At | What |
|---|---|
| 0 | its grains' Sauter mean diameter, cm, quantised to a 64th of an octave (`exp2(round(64 log2 d) / 64)`), so a heap growing by a hair re-traces nothing until its grains pass a step (Stage 347's lesson; the history's key is the set's rows) |
| 1 | shape (0 to 5, `cube` ... `round`), its solid's whose area in the set is the most (a mixture: §11 Q1) |
| 2 | aspect |
| 3 | faceted |
| 4 | its faces' index (`grains.json`'s, else 1.5; a metal's: its n at 550 nm, its k in 5) |
| 5 | the habit's mean shade (the build's, §4): what the texture is divided by |

A set with no habit (a species in `habit_none` or none given) writes 0 in 0: no texture, its flat colour. A stratum's
set (a copy of the vessel's, Stage 476, `optics_scene.cpp` 3170) has its own grains written after its colour is copied:
a black heap of copper oxide over a blue sludge of copper hydroxide each shows its own grains, or none. The block is in
the body's signature (`optics_scene.cpp` 3404 hashes the sediment table: it is widened to `GRAINS_AT + 6`).

### 3.4 A handful of pieces is no heap

A lattice tiles a face that holds many grains. Where a grain is not small beside its heap (three zinc granules; one block
of aluminium of 2.8 cm in a beaker), the lattice would draw a heap of grains that is not there. By the heap's own
geometry, not by species: the texture's weight also ramps by its heap's foot radius over its grain's size, full at 4 or
more, none at 2 or under (`clamp((r_foot / d − 2) / 2, 0, 1)`); a piece is drawn as today (the track's third stage, beads,
draws pieces). The ratio is design, the user's to judge (§11 Q5).

### 3.5 Smooth over time (SM1)

Nothing in the texture reads the frame's time; it changes as the lab's state does:

- **The heap grows, settles, is tipped**: the lattice is fixed in the vessel's frame, so grains stay where they are while
  the heap's outline moves over them (its pixels at its edge come in by the outline's own sub-pixel cover, as today); a
  heap that goes (Stage 701, drawn going) uncovers nothing new; a pour turns the frame with the vessel (`coat_local`).
- **The grains grow or dissolve**: by octaves (§3.1): no site is placed anew (test 2).
- **The view zooms**: the ramp from half a pixel to two (§3.1); the octave's level from the grain's size alone (cm), not
  from the view: a zoom never reshuffles grains.
- **A solid poured in of another size**: the set's Sauter mean moves by the step it does; its 64th-of-an-octave steps
  are within SM1's tile threshold (to be measured: a step's share of the texture's contrast, as test 2 bounds 3 %).

## 4. Precomputed at build

`native/datagen` (datagen.cpp) reads `data/grains.json`'s habits and computes, for each, the mean of its shade over its
faces' turns and its pores (a Monte Carlo of the shader's own grain at 4,096 sites, in double, by the reference's
compiled source), embedded beside the habit (`GRAINS_AT + 5`): the pass divides by it, so O54 holds by construction and
is tested as measured. Nothing about a habit is computed at run time but the hash's lookups.

## 5. Frame cost

The per-pixel source grows by `grain_seen` (a lattice's nine cells round the place, two octaves where one fades: about
`coat_drops`'s cost, some 120 lines). It is called once a pixel for the slot its view ends in a sediment (not once a
wavelength: the shade is achromatic, kept in the `Layer` as `grain`: a field more on each layer, which the source's own comment prices at 0.1 ms, `optics_pixel.glsl` 114), and only where the set's size is
not 0 and its grain over half a pixel (a fine heap and every pixel with no sediment pay one branch).

- `tools/shader_budget.json` raised in the open (ctest `shader_budget`): its lines, its functions, `layer_at` and
  `slot_does`'s copies (`check_shader_budget.py --table step_pixel` before and after, in this document).
- `shader_compiles` (ctest; the Mac's GPU) and `make compile-cost`: the compile's time before and after.
- The frame: `make pace-parts`/`times-record` on the Mac (timing records are the Mac's), the lab bench at 1x (nothing
  textured: the cost of the branch), and the lab bench's salt at 16x (most pixels textured). **Budget: under 3 % of the
  frame at 1x, under 10 % at 16x on the salt** (design; a breach is told at the look with its number, not loosened after,
  the inbox's rule "limits set before numbers").
- The mirror: walking each face's mirror ray as Stage 584 does (a `FACE_MET` slot) is the costly part; the cheap form
  reads the room's light along the mirrored way from the wall's table (no ray). Both are measured; the stage builds the
  cheap one first, the walked one only if the look asks it (§11 Q2).

## 6. Invariants

- **O54 (new, §18): a texture keeps its solid's colour on the mean.** Over a face's lattice (4,096 places at random, a
  grain 2 to 20 pixels), the mean of the grain texture's shade is 1 within 1 %, and at a grain under half a pixel it is 1
  exactly (`lab::check_O54`, by the pass's own source: `optics_grain(block, x, y, out)` beside `optics_coat`). Self-test:
  the shade scaled by 1.05 (a texture that adds light) fires; one that darkens its pores without its faces' brightening
  fires. The same check holds the bubbles' texture (`optics_bubble_weight`, "its mean over the lanes and the phase is one",
  Stage 233) and may later hold dew's.
- **SM1**: walked as every stage's (on main, after the land): a heap growing (seed), dissolving (lab's salt), tipped
  (prepare), zoomed into (a person's zoom on the lab bench). Test 2 holds its kernel natively.
- **O9** (the pass's rays are the truth's): the truth's tracer (`optics_trace.cpp`'s sediment, 436 to 460, its floor
  cells `covers` the pass's bit for bit) gets the same grain at the place its ray ends, by the same hash: the pass and the
  truth agree pixel by pixel on a textured heap (test 4).
- **A data gate**: `docs/DATA_SOURCES.md` "Crystal habits (Stage 1492)", each row the source's words and the numbers read
  from them; a gate test reads each habit's words back to its three numbers by the one table (§2.2).

## 7. Tests

`native/tests/game/test_grains.cpp` (written now; the first three fail on today's code, reasoned below: lab_tests is not
built tonight). Each names `(Stage 1492)`.

| Test | Holds | Why it fails today |
|---|---|---|
| a heap of salt grains five pixels across shows them; the same salt as a powder far under a pixel is as flat as before, its mean the same | 20 g of salt dry in a 250 mL beaker, its grains sized to 5 px at the view the bench opens with, against the same 20 g as 12 µm powder (1e10 grains): the RMS second difference along rows 5 px apart, over a window half the heap's height up and a third of its foot either side of its axis, is over 0.02 (sRGB luminance) and ten times the powder's; the powder's under 0.002; the two means within 3 % (O54) | Today every heap is its set's flat colour, the same for both (the colour row does not read a grain's size: salt has no index in `grains.json`, so `wet_powders` changes nothing, and dry, no bed): the coarse heap's contrast is the powder's, both next to nought. The two contrast checks fail; the powder's and the means' pass (they guard what must not move) |
| grains grown by 3 % move the heap's face by little against their own contrast | the same heap at d and 1.03 d (one mass): the RMS of their pixels' difference under 0.35 of the texture's contrast | Its REQUIRE on the contrast (over 0.02) fails today, nothing being drawn to move |
| every solid a bench sets out has its crystal habit in data/grains.json, or is told there as drawn no grains, with why | each solid species a bench sets out by its grams: a `habit` (shape one of six, aspect over 0, faceted in [0, 1]) or a `habit_none` reason | `data/grains.json` has no `habit` table: every solid set out is missing (some 29) |
| (owed, with the build) O54's check and its self-test | `test_invariants`-style, `optics_grain` at 4,096 places | needs `optics_grain` |
| (owed) the pass's textured heap is the truth's | `optics_pixel` against `optics_truth` over the coarse heap's window, as `test_strata_lab.cpp`'s cream: within the eye metric of O9's other heaps | needs the truth's grain |
| (owed) a stratum's grains its own | copper oxide's coarse heap under copper hydroxide's fine sludge (`test_strata_lab.cpp`'s bench): the oxide's band textured, the sludge flat | needs the grain block per set |
| (owed) a handful of pieces is flat | three zinc granules in a tube (activity_series): no contrast | passes today; kept as the build's guard of §3.4 |
| (owed) the habit's words read back | the DATA_SOURCES gate (§6) | needs the data |

Thresholds (0.02, 0.002, 3 %, 0.35) are design, set before the numbers (the inbox's rule); the build runs the tests on
today's code first and records here what each reads (`make check LSF=test_grains.cpp` on a machine where lab_tests
builds within the five minutes, or `make remote-check AREA=lab`), so each is seen to fail for the reason given.

A risk to check first: the pass's own per-pixel scatter (Stage 1346) is in `optics_pixel`'s reading; the powder's
contrast (under 0.002) measures it. Should it be larger, the window's rows are averaged before the second difference.

## 8. Records

- **No digest of a fine heap moves**: under half a pixel the texture is today's colour bit for bit (§3.1).
- **Those that move**: the benches whose heaps' grains pass half a pixel in their recorded views: lab (salt, 1.2 px at
  4x), hydrate and standard (copper sulfate, 0.76 px at 4x), carbonate (malachite, 0.64 px), activity_series and
  copper_cycle where metals lie (by §3.4 most are pieces: flat), the strata tests' copper oxide. To be listed by
  `verify-record` after the build (digests made on GitHub's runners, the Mac's timing records); a moved reading beyond its
  resolution goes to `make approvals`.
- `bench/o4/screenshots.json` (O4) where its shots hold a textured heap: the user's look decides.
- The pace and times records of the frame (§5): the Mac's.

## 9. The mock-up, asked of the inbox before code

The user judges looks, colour judged blind. The stage opens with a picture, not code:

- **The bench and the view**: `data/benches/lab.json`'s salt (20 g, 260 µm) in its beaker, zoomed about the beaker to 4x,
  8x and 16x; beside it the same beaker with the salt set out three ways: a 12 µm powder (icing-sugar fine), the lab's
  table salt, and rock salt (2 mm). A second pair: copper sulfate pentahydrate's blue prisms (hydrate.json, set out at
  1 mm) and copper oxide's black powder (1.4 mm, the strata tests' grains: its glints show most against black).
- **Before**: each as the pass draws it today (the CPU's own source: `lab::optics_pixel` over the window, or a `make run`
  screenshot from the stage's worktree), flat.
- **After (mocked)**: the same picture with the grain texture over the heap's own pixels, made by a throwaway script that
  evaluates §3.2's grain on the lattice of §3.1 at the bench's real sizes (the set's colour multiplied by the shade; the
  faces' glints of the room's light at Fresnel's 4.5 %), not by the pass: it shows what is proposed, nothing is landed.
  Kept out of the repository but for the pictures in the ask's EVIDENCE.
- **The question with it**: whether the grains read as salt, as crystals, as powder at each zoom; whether the glint is too
  much or too little; whether the fine powder is right to stay flat; then Q1 to Q5 below.

## 10. Where it goes

Line numbers at main 5e6c022252.

| File | Where (lines) | What the build does there |
|---|---|---|
| `data/grains.json` | its `note`, after `placed_in` | the `habit` and `habit_none` tables (§2.2) |
| `data/sources.json` | `given`, after the `grains.json/grains/*` rows (1196 to 1214) | an entry a habit (`grains.json/habit/<species>`) |
| `docs/DATA_SOURCES.md` | after "Grains' indices (Stage 457)" | "Crystal habits (Stage 1492)": each source's words, the words-to-numbers table, the gate test |
| `native/CMakeLists.txt` | 276 to 279 (`grains.json` embedded) | nothing new: the habits ride `grains_data.hpp`; the datagen's mean shade (§4) a new generated header beside it |
| `native/datagen/datagen.cpp` | a new pass | the habits' mean shade (§4) |
| `native/game/include/lab/mie.hpp`, `native/game/src/mie.cpp` | `index_of` (mie.cpp 103) | `habit_of(species)`: the three numbers, or none |
| `native/game/include/lab/optics_scene.hpp` | 220 (`TEMPS_ROW`), 243 to 244 (`SEDIMENT_AT`, its static_assert) | `GRAINS_AT = 390`, `GRAINS_SIZE = 6`, the static_assert widened (`SEDIMENT_AT + SEDIMENT_TABLE <= GRAINS_AT`, `GRAINS_AT + GRAINS_SIZE <= TEMPS_HOTTEST`); 812 (`optics_coat`): `optics_grain(block, x, y, fine, out)` beside it |
| `native/game/src/optics_scene.cpp` | `struct Grains` 653, `add_powder` 663 | the habit and the grain's area kept with each solid's grains (`Grains::habit`, `area` = n d²) |
| | the vessel's solids, 1970 to 2000 | the set's Sauter mean and its leading habit, written to `GRAINS_AT` of its own set |
| | the heap, 3048 to 3074 | nothing of its shape changes; its foot radius (`MORE z`) is what §3.4 reads |
| | the strata's sets, 3170 to 3185 | each stratum's set its own grains (`ItemView::Stratum::grain_um`, `grains`), after its colour is copied |
| | the signature, 3404 | hashes `GRAINS_AT`'s block too |
| `native/game/shader/optics_pixel.glsl` | 75 (`SEDIMENT_SETS`), the layout's constants | `GRAINS_AT`, `GRAINS_SIZE` (kept to the header's by the layout test) |
| | the coat texture, 1031 to 1580 (`coat_hash` 1071, `coat_unit` 1077, `coat_site` 1153, `coat_local`, `coat_drops` 1200) | `grain_seen(body, start, p, fine)` after `coat_seen` (1574): the face's `r(y)`, the lattice, the octaves, a grain's superellipse, its face's normal; returns `shade` and the face |
| | `struct Layer` (112 to 120; its comment: "a field more on each layer cost the pass 0.1 ms") | `float grain` (the shade, 1 where none); the face's normal packed with it or read again where a mirror is walked (§5: the field's 0.1 ms is part of the budget) |
| | `layer_of` 1582, the heap's solid 1762 to 1769 | where `l.solid > 0`: `l.grain = grain_seen(...)` once a pixel |
| | `body_does` 3550 | `colour * l.grain` in `b` and `r` where it takes `colour * through * l.solid` |
| | `slot_does` 9504 to 9530 | a slot ended in a sediment (`slot.y > 2.5`, 9516): its place's grain, as `layer_at`'s |
| | `print_face` 427, `FACE_MET` 6859, `metal_reflectance` 4841 | the face's mirror reuses them (the cheap form first, §5) |
| `native/game/src/optics_trace.cpp` | the sediment, 436 to 460 (`covers`) | the truth's grain at its ray's end, the pass's hash bit for bit (O9) |
| `native/game/src/optics_reference.cpp` | 216 (`optics_coat`) | `optics_grain`, by the pass's own source compiled as C++ |
| `native/game/include/lab/optics_scene.hpp` | beside `check_O52`, `check_O53` (1342 to 1346) | `lab::check_O54(block)` and its self-test |
| `GAME_SPEC.md` | §12.3 after "A crystal's face is a mirror" (5843); §11 "Drawn as drops" (4375) names it; §18 after O53 | "A heap drawn as its grains"; the O54 row |
| `tools/shader_budget.json` | | raised, in the open |
| `docs/ARCHITECTURE.md` | the game's optics lines | the grain block, `grain_seen`, O54 |
| `native/tests/game/test_grains.cpp` | new | §7 |

**Streams (Chem's Stage 1522, 2026-12-26):** this stage textures heaps and strata only, picking no stream by name. Once
1522 is in, a vessel's solid stream is the body `<id>~grains` and `<id>~stream` stays the liquid's: grains in a falling
solid stream (a later stage, or this one if it reaches them) select `~grains`. Whichever of 1492 and 1522 lands second takes
the other's lines in `ui_compose.cpp`.

## 11. Open questions for the user

1. **A mixture of powders**: salt and copper oxide stirred together dry. This stage draws one texture a set (its leading
   habit, the mixed colour): a grey heap with grains. A speckle of each solid's own grains in its own colour (white and
   black) needs a set a species in a mixture (the strata's sets, up to `SEDIMENT_SETS`). Now, or a later stage?
2. **The faces' glint**: the room's light along the mirrored way from the wall's table (cheap, §5), or Stage 584's walked
   mirror ray a face (costly, exact)? Recommended: the cheap one; the walked one when lamps come (T-BURN-12b).
3. **The spread of sizes in a heap**: one mean a set, each grain ±4 % by its hash (dew's), or the sieve's spread (a
   lognormal of some 30 %, a fetched figure) drawn by the hash? The kernel's classes (Stage 509) are not passed to the view.
4. **Metals**: magnesium ribbon, zinc granules, copper turnings, iron filings: their shape is the supply's, not a
   crystal's. Habits by the bench's supply form (a `form` per bench solid), or one `round` for all metals until pieces
   are drawn?
5. **A handful is not a heap** (§3.4): flat under a foot-to-grain ratio of 2, grains over 4. Right, or should a few large
   pieces wait for the beads stage and stay flat whatever their count?
6. **Under liquid**: a wet sediment's grains (darker, its colour its wet one) drawn the same way, as this design does; or
   dry heaps first?
