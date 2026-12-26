# Stage 1293: a salt's glow follows the flame's heat

## 0. The revival (2026-12-25, in progress)

The user's decision (2026-12-25, through the Inbox): "revive Stage 1293, the salt flame's edges at the measured 0.8
decades per mm", built on main now that Stage 1275 (the display's roll-off, Bezold-Brücke, whitening) and Stage 1332 (the
eye's glare on the GPU, on by default) have landed. Stage 1332 measured real salt flames on linear light
(`docs/TDD_1332_GLARE.md` §5): about 0.8 decades a millimetre at their side (0.5 to 1.3), against the game's 1.45; the
camera makes at most about a quarter of that softness; flicker adds about 1 mm at the tip only; glare makes the halo but
leaves the edge crisp. §1 to §2 below are the parked stage's (2026-12-25 morning), kept as they were.

### 0.1 What changed

- **Main merged** (Stages 1275, 1332, 1346, 1296 and on): only `GAME_SPEC.md` (written again from the merged
  simplifications) and `docs/DATA_SOURCES.md` met by hand; the flame and optics code merged by itself (1296's free
  atoms now beside the glow column in the salt's light entry).
- **The rate is data**: `data/flame.json` "field" "salt_edge" (`decades_mm` 0.8, `least_decades_mm` 0.5,
  `most_decades_mm` 1.3), its `data/sources.json` entry citing the photographs (`skyr2024sodium`, `skyr2024lithium`:
  Wikimedia Commons, CC BY 4.0) and the measurement's method (Stage 1332 §5). The declared "about a decade a millimetre"
  is gone.
- **In the solver** (`glow_side`, `src/flame_solve.cpp`): each row's glow column past where it falls to 60 % of the row's
  most, outward, falls at the measured rate from there (a profile of three numbers: its most, that place, its rate); its
  cycle's harmonics there taken down with it where it is the less, never raised. The box's 1e-5 rule then reaches as far
  as the softer side needs. `SOLVER_REVISION` changed: every rung solved again.
- **The same method on both**: the gate measures the drawn truth's linear image as `photo_fall.py` measured the
  photographs: each row's luminance less its background (its 5th percentile), the log10's least-squares slope where the
  light stands between 3 % and 60 % of the row's peak, walking out from the peak until under 3 %.

### 0.2 Tests (limits written before any number was read)

- `test_salt_glow.cpp`: the drawn side's fall, sodium and barium, lit and at 1 %, the median over the flame's middle
  rows and both sides: 0.8 decades a mm within a fifth (0.64 to 0.96; the photographs' tone curve alone puts a fifth on
  their slope). SM1: as the load fades and as the lights are dragged, no pixel of a row across the edge moves by more
  than SM1's `moved` in a frame, its 3 % place by no more than half a pixel. At a person's pace: the sodium dipped by the
  hand (four pixels a frame) and the lights dragged to 1 %, the same, from the frame the salt is in.
- `test_flame_glow.cpp`: the field's own side, the same slope, the same limit.
- One rung solved here before the runners (the Bunsen wide open, free): its grid's side at five heights 0.67 to 0.86
  decades a mm over two or three of its 16 cells (0.75 mm each).

### 0.3 Found, before records: the salt's light rises too far

That rung's glow column is 0.9 of its most up to 120 mm over the burner and a tenth of it at 257 mm; its box is the
domain's whole 312 mm (main's mantle at 1 %: about 210 mm). The photographs: Skyr's sodium's colour falls from 58 % of
its peak to 5 % in some 100 px over its top and is the background's by 150 px (Na: rows 450, 350, 300); lithium's the
same (rows 650, 550, 500): 13 to 25 mm at 6 to 12 px a mm, its coloured length 450 to 600 px (40 to 100 mm) over the
rod. So the game's salt light reaches some 2.5 to 6 times as far up as a photographed one. A lead, not yet proved: the
solver's burnt gas does not cool up its plume (its hot channel, 1 - rho, is 0.99 of its most at 260 mm; its temperature
is its mixture's alone, no heat lost), and its stoichiometric sheet (the mantle) still stands at 4 % at 180 mm. To be
found (the axis's mixture fraction and temperature by height, a solve with a diagnostic) before any record is made.

### 0.3b Found: main's drawn side already falls 0.8 by the photographs' own method

Main's truth (5e6c022252, the flames bench, zoom 2, 2.894 px a mm), measured as `photo_fall.py` measures a photograph
(the evidence test, run here before Torch stopped it for its slots: the first three flames only): the 1st (plain)
0.18 lit, 0.15 at 1 %; the 2nd 0.80 lit and at 1 % (0.65 to 0.99 over 50 sides); the 3rd 0.79 lit, 0.80 at 1 %. Stage
1332's 1.45 for main was not this method (its 90-10 % width, 1.7 mm, is about 0.56 decades a mm by slope), so by the same
method on both, main's salt flames already stand at the measured 0.8. What the revival changes is then the shape beyond
the side (the plume, 0.3) and the light's place (the stream's glow, not the mantle's sheet), not the side's rate: to be
put to the user before this stage goes on.

### 0.4 Owed (stopped 2026-12-25 23:35 UTC by Torch: one solve tomorrow, with QA's and Chem's data)

- The rungs: solved ONCE, with (Torch, from QA and Chem's audit) ethanol's diffusivity 1.29e-5 m2/s (species.json's
  ethanol vapour, which its sources entry already claims); the fuels' boiling points worked out where the data is built
  from species thermo (dG = 0 between liquid and vapour: 351.16, 337.38, 355.07 K), not typed; walls.json's air
  viscosity and diffusivity taken into the solve the same way (QA's ledger Q-19); the fuels' molar masses derived at
  build from elements.json and each fuel's formula (CH4 16.043, C2H6O 46.069), `model/mass` and the code near
  flame.cpp:251 left to QA. Each a sources entry or a derived note; what moves: the alcohol flames' columns, what a
  spirit lamp heats.
- The dip ramps in (the user's word, through Torch): by the bead's own physics, the salt's feed rising as the loaded
  wire heats in the flame, its time constant cited or declared in sources.json; a test shows the flames walk's dip rows
  gone, frame by frame (today a salt arrives at once: the flames SM1 record's dip rows).
- The plume (0.3): found and mended or declared before records.
- The pictures (eight flames by position, lit and at 1 %, glare on, before and after, edge crops), the records moved,
  the GPU cost, one remote check on the final tip.


The second half of inbox question 1259's plan (`docs/TDD_1275_FLAME_EDGES.md` §1.5, fix 1). The user's look at Stage
1222: "their edges look too sharp, especially in dim lights and with the salts". Stage 1275 built the display's half
(the shoulder, Bezold-Brücke) and found the edges as sharp as before: the salt's light itself fell some three decades a
millimetre, because it was spread as the mantle's reaction sheet is (§1.3, cause 2). This stage gives the salt's light
its own field. Flames are named by their position in the blind strip (1st to 8th), never by their colour.

## 1. Design

- **One law for what glows by heat** (`thermal`, `src/flame_solve.cpp`): an emitter's density times the Boltzmann
  factor of its light, exp(-hc/(lambda k T)) over its value at 2000 K, at the gas's temperature (a methane flame's
  measured one by its mixture, Stage 535's, falling to the room's at a cold wall). The soot's channel was already this
  law at 0.6 um (Stage 313); it is now written once, and the soot's bits are as they were.
- **The fifth column, `GLOW`**: the burner's stream glowing by the same law at sodium's 589 nm, its density the gas's
  density times its share of the gas (the mixture fraction Z: the stream's share, conserved, carried and diffused as the
  solver carries it). A salt fed through the burner (Stage 1222: a photometer's feed through the bore) rides that
  stream, so wherever the stream is and the gas is hot its atoms glow: inside the sheet (hot products of the inner
  cone), across the outer mixing layer, up the plume. Its cycle's harmonics as the other channels' (Stage 314); a
  Meker's merged gas as its hot gas's (Stage 595).
- **What stays**: the flame's own chemiluminescence (CH*, C2*, the mantle's light) in the reaction sheet, its window in
  ln phi times its scalar dissipation, as before; the metals' lines and their brightness (Stage 1222: Planck's law times
  each line's equivalent width where the column is the most, each pixel's share of it as its column is of the most).
- **Its box**: the solver's box reaches where the glow's column passes 1e-5 of its most, as well as where the others pass
  1 % of theirs (a sodium flame at 1 % is some 570 display whites: cut at 1 % its edge would be a step of five whites).
- **On the screen**: a salt's light is a body of its own over the flame's box (`flame_glow`, in front of the flame's own),
  its field the flame's, its channel the fifth; the pass reads four channels a cell (a vec4), so the scene writes that
  body's field with the fifth in the first's place (`optics_layout::FIELD_GLOW`). The flame's own body, one layer with
  its soot and inner cone (the inbox's q359 A), no longer carries the metals' light.
- **Every rung solved again** (`SOLVER_REVISION`; `make flame-fields` on the runners, once).
- **The edge's width** (`data/simplifications.json` "flame_salt_edge"): no measured profile across a seeded flame's edge
  with the air was found. Thorin, Paiva and Schmidt 2023 (Anal. Chem. 95, 1140; its full text read) image atomic
  potassium within a nitrogen-shrouded flat flame, within 14 mm of the axis of an 18 mm flame: no profile crosses its
  edge with the air. Declared from the law: a 2.1 eV line's light falls a decade for some 300 to 400 K near 1800 to
  2200 K, so about a decade a millimetre across a Bunsen's mixing layer of a few millimetres; held within 0.5 to 1.5.

## 2. Tests (limits set before the numbers were read)

`native/tests/game/test_salt_glow.cpp` (the screen: the flames bench, a loop's drop of sodium and of barium, the view at
2x its first view and at rest, the row 200 px over the burner's mouth; the flame's own light the truth less the wall's,
the shown light through Stage 1275's display) and `native/tests/game/test_flame_glow.cpp` (the Bunsen's field at its
valve wide open and half open, at half its box's light's height). The screen's test builds on Stage 1275's tip and was
run there first (`run/stage-1293-tip`); the field's needs the fifth channel.

On Stage 1275's tip the screen measured 2.894 px a mm (view 4.93x). The view must be at rest and its scene made at it
before `Ui::eye_deg_per_px` is read: read before, it is the scene's last view's (the test's first runs read 0.59 px a mm,
the bench's first view's).

### The numbers (run/stage-1293-tip/10650def6 before, run/stage-1293/0af7f17cb after; 2.894 px a mm both)

| | before: decades a mm | before: shown 90-10 % | after: decades a mm | after: shown 90-10 % | limit |
|---|---|---|---|---|---|
| sodium, lit | 1.77 | 4.41 px | 1.08 | 3.75 px | 0.5-1.5; >= 3 px |
| sodium, 1 % | 1.77 | 1.48 px | 1.08 | 1.85 px | 0.5-1.5; >= 3 px |
| barium, lit | 1.77 | 2.04 px | 1.08 | 2.17 px | 0.5-1.5; >= 3 px |
| barium, 1 % | 1.77 | 1.62 px | 1.08 | 2.26 px | 0.5-1.5; >= 3 px |

The field (`test_flame_glow.cpp`): open 1, the glow 1 % at 4.95 mm, the mantle's at 5.15 mm (fails: the glow's reach
past the mantle's); 0.87 decades a mm (holds). Open 0.5: 0.5 decades a mm, the glow's 1 % at 9.75 mm past the mantle's
9.55 (holds).

The light now falls at the declared rate; its shown edge stays under 3 px. At 1 % the light is 2000 to 4000 room whites
at its most, and the display's 90 to 10 % ramp spans some 0.7 of a decade of it: a decade a millimetre is 2.7 px at this
view, so the shown edge is under 2 px whatever the field does.

### The look (8 flames by position, the bench's first view, lit and at 1 %)

The edges do not look soft. Before and after are alike at every position; the row profiles overlap. At the bench's first
view a millimetre is 0.59 px, so a decade a millimetre is under 2 px of light and the display's ramp under 1 px.
Potassium's flame at 1 % turned lilac (its light now shows beside the burner's blue: `test_flame_colours.cpp`'s
known-wrong check fires to be taken off).

### Regressions owed if the stage goes on

- `test_flame_floor.cpp` (Stage 648, light in most of the box's rows; a narrow flame's box under a body): the glow's
  box, at 1e-5 of its most, is taller than the plain flame's light, and under a body it passes the body's bottom.
- `test_flame_colours.cpp`: potassium's known-wrong check (an improvement: off the list).

## Re-scoped (q1558, 2026-12-26 ~00:45 UTC, answered by the inbox on the user's behalf: "(a), as recommended")

The edge: main already falls at the photographs' 0.80 decades/mm by their own method (photo_fall.py: the log10 slope
between 3 % and 60 % of each row's peak), so it is held there by the test at that method and the limit written
before reading, 0.64-0.96 per mm. 1332's "1.45" was a 90-10 % width, a different measure; the comparison was wrong
(corrected here and in TDD_1332 §5).

The stage becomes **the plume's height**: why the salt's light rises 2.5-6 times too high, mended in the solver's
physics (simulationist, nothing fitted), with QA/Chem's data fixes (Q-19) and the dip's ramp (SM1 made smooth, never
recorded) in the same single solve.

**The height's limit, written before any try's numbers are read.** Measured the same way on the photographs and on
the game's truth image: on the flame's axis column, from the flame's top (the height where the flame's own
non-salt glow falls to 10 % of its axis peak; in the game, the same burner's plain flame) to the height where the
salt's light falls to 10 % of its own axis peak. The photographs give 13-25 mm. **Limit: 9-33 mm**, the photographs'
range with a tolerance of one third named now for the camera's share (TDD_1332 §5 found the camera makes at most a
quarter of what is seen) and the photographs' few flames. Widening it after the numbers is the user's. The script
that reads the photographs reads the game's image too, and both readings go in the TDD. The ask carries before/after
side-by-sides for a blind look.

## R. The re-scoped stage, built (2026-12-26, Torch's brief after q1558)

Main merged first (0dad929b34, main 8a2e1cf397). Every measurement below is of main's drawing unless it says otherwise.

### R.1 The edge: main's, held

- **Taken back**: the glow column (`GLOW`, the fifth channel), `glow_side`, its `SOLVER_REVISION`, the salt's light as a
  body of its own, `test_flame_glow.cpp`, and `data/flame.json` "salt_edge" with its sources entry (no test read it: the
  limit is the test's own). The photographs' references (`skyr2024sodium`, `skyr2024lithium`) are kept, cited by the
  test's comment. The solver and its data are main's: the build took 170 rungs from the cache and solved none.
- **The reading** (`salt glow: a salt flame's light falls at its side 0.8 decades a millimetre ...`, photo_fall.py's
  method on the drawn truth at 2.894 px a mm): median **0.800 decades a mm** (50 sides of 31 rows, 0.65 to 0.99), for
  sodium and barium, lit and at 1 % alike (the side is the mantle column's shape, whatever its colour or brightness).
  Limit 0.64 to 0.96: holds.

### R.2 The plume's height: read on both by one script, and what makes it

**The script** (`evidence/stage-1293/height/scripts/height.py` in the cache; the test's `axis_of` and `top_of` are the
same steps): each row's axis (its most luminance smoothed over 15 px), its linear R, G, B averaged over +-3 px there,
each less the row's background (its 5th percentile); the flame's own glow is the blue, the salt's light the red; each
top where its profile, walking up from its axis peak, first falls under 10 % of that peak. The game's truth is dumped
(`CHEM_PLUME_DUMP`) and read by the same script: it agrees with the test to 0.1 mm.

| image | flame's top | salt's top | height | at 6 to 12 px a mm |
|---|---|---|---|---|
| Skyr's lithium (photograph) | row 727 | row 572 | 155 px | **12.9 to 25.9 mm** |
| Skyr's sodium (photograph) | row 620 | row 364 | 255 px | 21.3 to 42.6 mm (its blue inside the yellow is the saturated core's whitening: B 0.7 to 1.0 at rows 650 to 950) |
| Skyr's strontium (photograph) | row 942 | row 622 | 320 px | 26.7 to 53.3 mm |
| main, sodium, one image (its own blue) | 119.7 mm over the mouth | 146.9 mm | | **27.3 mm** (2.894 px a mm) |
| main, sodium over the plain flame's blue (the limit's text) | 90.0 mm | 146.9 mm | | **56.9 mm** |

So the photographs by this method are not all 13 to 25 mm (lithium's is; sodium's and strontium's read higher, sodium's
blue spoilt by its clipped core), and the game reads 27.3 mm by the photographs' own one-image method and 56.9 mm by
the limit's text (its flame top the plain flame's). The limit, 9 to 33 mm, is unchanged: the second reading fails it.

**What makes the game's height (main).** A salt's light is drawn where the flame's mantle is, each pixel its share of
its light as its mantle's column is of the most (Stage 1222). On the axis the mantle's column (the drawn rung, the
Bunsen wide open) falls slowly with height: 0.218 at 2 mm, 0.124 at 11, 0.089 at 39, 0.059 at 85, 0.043 at 113, 0.028
at 140, 0.020 at 158, 0.013 at 177, 0.007 at 204 mm; a tenth of its most at about 154 mm, where the sodium's light's
top is read (147 mm). The flame's own light is brightest at its foot (its inner cone and the mantle's foot: the plain
flame's blue peaks at the mouth's row, 0.676) and is a tenth of that by 90 mm. So the two tops differ because the salt's
light has the mantle's shape while the flame's own glow has the cone's peak, not because anything in the salt's light
rises: no temperature, no cooling and no atom enters it. In the sodium image the flame's "own" blue holds the salt's
own share of blue, which lifts its top to 120 mm.

**Why the column taken back reached 257 mm** (its rung, 2026-12-25): it was the stream's density times its mixture
fraction times the Boltzmann factor of 589 nm at Burke and Schumann's temperature, a function of the mixture alone. On
main's rung the axis's hot column (1 - rho across the line of sight) does not fall from 2 to 213 mm (0.0125, 0.0134 at
39 mm, 0.0140 at 113, 0.0143 at 213): the burnt gas does not cool within the domain (no heat lost by radiation; the
air drawn in dilutes the core slowly), so the Boltzmann factor, which falls a decade for some 300 K near 2000 K, stays
near its flame value 25 cm up. A real flame's burnt gas cools by the air it entrains and by radiation, and its sodium
binds as NaOH as it cools: the photographs' light ends some 13 to 26 mm (lithium's) over the blue.

**A choice the user's decision does not settle** (asked, not taken here): the height can be mended only by giving the
salt's light the physics that ends it, which main's model has none of:
- (a) the salt's light as its free atoms' thermal emission in the burnt gas (the stream's density times its mixture
  times the Boltzmann factor, Stage 1296's free share) with the burnt gas made to cool as it rises (radiative loss of
  its CO2 and H2O, or a methane flame's measured temperature by its mixture, Stage 535's, in place of the adiabatic
  one): the glow column q1558 declined, and a change to the solver: every rung solved again;
- (b) main's kept, the height declared known wrong (56.9 mm against 9 to 33);
- (c) the limit's method read as the photographs' (one image, its own blue): main's 27.3 mm holds; a change of method
  after the numbers, the user's.
The gate (`salt glow: a salt's light rises 9 to 33 mm over its flame's top ...`) is written to the limit's text and
fails on main (56.9 mm); QA's data audit (Q-19) is held for the one solve the choice decides.

### R.3 A dipped salt comes in as its loop heats

A flame test's drop went into the flame's load at once (the flames walk's SM1 rows 8, 16, 19, 22, 25, 28, 31: each a
dip's frame). Now it goes onto the loop (`Item::flame_bead`, saved as `flame_bead`) and passes into the flame's load at
a 1/e time of 1 s as the loop heats (`data/flame.json` model `loop_heat_s`, estimated in `data/sources.json`: its 10 uL
take some 26 J to warm and boil, and the loop and its drop take some 20 to 30 W from the burnt gas, Hilpert's
correlation for a 0.5 mm wire); what is in the flame fades by its 3 s as before. In the flame after t: M tf / (tf - tl)
(e^(-t/tf) - e^(-t/tl)), its most 0.58 M at 1.6 s (before: M at once). A burner's `flame_umol` reads both, so a
walk's "in the flame" check is met at the dip as before.

### R.4 Where it stopped (2026-12-26, the day's usage spent)

- Built: the loop's feed (R.3), its paced test watching from the frame before the hand lets go (the edge and the flame's
  body, lit and at 1 %), `test_flame.cpp`'s Stage 82 checks taken to the feed. Not yet read: the paced test's first run
  (at the bench's first view the bottle's `locate` stays at its home while carried; the body's rows are then chosen over
  the burner, not over the vessel), its cost (some 800,000 truth reads: to be thinned), the other flame tests a slower
  rise reaches (`test_flame_brightness`, `test_flame_colours`, `test_flame_names`, `test_glare*`, `test_display_paced`:
  each reads its flame some frames after a dip), the flames walk's SM1 rows.
- Held for the one solve: QA's data audit (Q-19 a to d), which the plume's choice (R.2) decides with it.
- Not made: records, the pictures, the remote gate.
- The paced test's first run (read after the stop): it fails, lit (the most a frame: 32 at the edge, 77 in the body; the
  3 % place 14 px) and at 1 % (67, 72; 2.3 px). Not yet told apart: the flame's rise from the carried bottle going back
  over the watched rows (the hand still busy as the watch began; `locate` gives the bottle's home while it is carried).
  To do first next time: watch with the bottle back home, or the flame's own light (the truth less the plain flame's),
  and print `when` as a string (it printed a pointer).

## The height's reading (q1604, the user, 2026-12-26 ~09:25 UTC: "recommendation approved = (c)")

The limit, 9-33 mm, is read by the photographs' own one-image method (§R.2's script: each top where its profile,
walking up from its axis peak, first falls under 10 % of that peak, the flame's own glow the blue, the salt's light the
red, on ONE image). Main's sodium reads 27.3 mm and holds. The text's second clause (the game's flame top from the plain
flame) is struck: a photograph has no plain-flame twin, so the two could not both hold. 1293 = the edge test (0.800
decades/mm, 0.64-0.96), the dip's ramp (the loop heating, 1 s), and QA's data fixes (Q-19 a-d) in one solve. The
burnt gas's cooling by radiation and entrained air, with sodium binding as it cools, is its own T-BURN stage next
(every rung solved again; it moves the plume and the heat above a flame, its records in that stage's ask).

## F. Finished (2026-12-26, Torch's brief after q1604)

Main merged first (bb9b6a2f23; the generated files after it, 5804d482d3).

### F.1 The height read in one image

`salt glow: a salt's light rises 9 to 33 mm over its flame's top, measured on its axis in one image ...`: the sodium
flame's own blue at 10 % of its axis peak is the flame's top, its red at 10 % of its own the salt's, in the one image
(q1604), the limit unchanged (9 to 33 mm). The plain flame's twin is gone from the test.

### F.2 QA's data fixes (Q-19 a to d), worked out at build

`data/flame.json` no longer types what the tables hold. Each fuel names its species (`species`, and a liquid fuel its
`liquid`); `chem_datagen` (`native/datagen/datagen.cpp`, `flame_worked_out`) works the rest out at build, writes
`generated/flame.json` and embeds it as `lab/flame_data.hpp` (the CMake `configure_file` of `flame_data.hpp.in`
retired); `chem_flamegen` reads that file (`tools/flame_fields.py`, `tools/flame_study.py` the build's too, and the
store's key holds `datagen.cpp`, `species.json`, `elements.json`, `walls.json`). `flame.json` model/mass and the code
near `flame.cpp`'s fuel rows are left to QA.

| what | typed before | worked out | from |
|---|---|---|---|
| (a) ethanol's diffusivity in air | 1.2e-5 m²/s | 1.29e-5 | species.json `ethanol_vapour` air_diffusion (298.15 K) |
| methane's diffusivity | 2.2e-5 | 2.21e-5 | species.json `methane` (the others' equal their species' already) |
| (b) boiling points: ethanol, methanol, propan-2-ol | 351.4, 337.8, 355.5 K | 351.16, 337.38, 355.07 K | species.json thermo: dG = 0 between liquid and vapour, each c_p constant |
| (c) the air's kinematic viscosity at 300 K, its power of T | 1.6e-5 m²/s, 1.7 | 1.576e-5, 1.702 | walls.json air (at 300 K; the least-squares slope of ln nu on ln T, 300 to 1000 K) |
| (d) molar masses: methane, ethanol, butane | 16.04, 46.07, 58.123 | 16.043, 46.069, 58.124 g/mol | elements.json's weights by each species' formula (methanol's, propan-2-ol's, propane's unchanged) |

The species' diffusivities are at 298.15 K and the solve takes its at its air's 300 K, as the typed rows did (some 1 %).
What moves: every Bunsen and Meker rung (methane's diffusivity and molar mass, the air), the spirit burners' (ethanol's
diffusivity and each alcohol's boiling point: the vapour's density at its wick), the cartridge's (butane's mass, the
air); so the alcohol flames' columns and what a spirit lamp heats.

### F.3 The rungs, solved once

`make flame-fields` (run/stage-1293/beb9d57dc, 83 columns, 199 runner-minutes): 170 rungs, all new to the store
(refs/store/flame-rungs-2). The records are not yet made (F.5).

### F.4 The dip: moved to Stage 1575 (Torch, 2026-12-26)

The user's q1604 (2026-12-26 ~09:25 UTC): "recommendation approved = (c)", and with it 1293 = the edge test, the dip's
ramp (the loop heating, 1 s) and QA's data fixes in one solve. Built and read, the ramp did not hold (run/stage-1293/
633d378ed, 5fe709dba), and Torch moved the dip to a stage of its own, **Stage 1575** (worktree `salt-dip`): a feed that
starts from nought, the flash and the fade, what the colour checks read at the light's most and the flames lesson's
viewer are a design of their own, and the plume's height and Q-19 should not wait on it. The ramp (R.3: `flame_bead`,
`loop_heat_s`, its sources entry and simplification, the conditions' and the save's reading of the loop) and its paced
tests are taken back here: the dip is main's (all of the drop in the flame at once, fading by 3 s), no record rows added.

What the reading found, for 1575:
- **The hand's dip watched from the frame the hand is free and its vessel home** (15 frames after it lets go): lit, the
  most a frame 0.59 at the edge and in the body, its 3 % place 0.006 px; at 1 %, 0.51 and 0.99 (limits 4, 0.5 px). The
  first run's 32 / 77 and 14 px were the carried bottle going home across the watched rows.
- **The same dip watched from its first frame** (a command, no vessel in sight): lit, 33 at the edge and 32 in the body
  at its first frame, its 3 % place 13 px; at 1 %, 43 and 54: the flame itself steps once, as the light first comes.
  The loop's feed (two first-order steps, solved exactly over a step) starts at its fastest: the first frame puts 1/60
  of the drop into an empty flame, and a line's light is far past thin there, so that frame brings a large share of
  the light's most. Any feed that starts at a finite rate steps so; the light comes in smoothly only where the feed
  starts from nought and rises by decades over many frames (the salt leaving its wire by its vapour pressure as the
  wire heats, say).
- **The peak**: the flame holds at most 0.58 of the drop (at 1.6 s), against all of it at once. Three tests it moved:
  copper's chloride blue in a salted drop's flame 0.075 against `test_flame.cpp`'s 0.1 (Stage 498); calcium's light
  0.0201 from its measured colour against `test_flame_colours.cpp`'s 0.02 (Stage 1195), both at the light's most; and
  the flames lesson (`test_flames.cpp`): the step after the dip asks for a gesture, so the lesson holds the lab's clock
  with the drop still on its loop, and the viewer lists no lines.

### F.5 The pictures

The eight flames by position, before (main 7621f87) and with the ramp (at its light's most), lit and at 1 %:
`~/Library/Caches/chem-game-v2/evidence/stage-1293/final/` (`lit-`, `dim-before-top-after-bottom.png`). Alike in shape
and colour; lit, the ramp's a little more translucent; at 1 %, the whitened cores of the 2nd, 5th and 6th shorter.
With the ramp taken back, what this stage changes in a flame's picture is Q-19's alone (its rungs).

### F.6 Records

`make verify-record` on the runners (the tip with the dip taken back, on main 8a2e1cf397's records): every record made
again. What burns a flame or a spirit lamp moved within its readings' resolutions: `flames` at most 4e-5 of a
resolution, `combustion` 0.003, `combustion_ideal` 0.023, `oxygen_chlorate` (the crucible's temperature) 0.005,
`specific_heat` 6e-6, `heating_curve` 0.034. The readings past their resolution in that run were all conductivities
(uS/cm: `quota`, `alum`, `rate`, `boiling_point`, `entropy`, `solubility` and others), against which main's records
moved on their own as main landed (they differ from main's newer records as much): not this stage's, and none was
listed for approval. The records were not committed: main moves them faster than a branch can hold them, and the train
makes them again on its merge (both sides). No golden other than the digests changes; no approvals list from 1293.

Sessions (`make sessions`, this Mac): `pressure` made again, 135 readings moved, the most by 0.587 of its resolution
(the flask's pressure, water and temperature under the burner: methane's molar mass and the air worked out); `demo`'s
digests moved, none of its readings. The gate's `pressure_session`,
`chem_tool_tables_in_play` and `chemsim_run` read that record.

### F.7 The train's failure: a bath's first bubbles under a tube (O48, `lab_tests.lay.3`)

The train (runs 51965598953, 51965653527; 1293 alone on main 54797ec82) failed "lay: mixtures, seen close" (Stage 553) at
frame 11558: pixel (1188, 420) went on as it was and did not show what it would were it read again (by 1.4e-4 of the
room's white, O48 holds 1e-5). Branches without 1293 passed it.

Found (diagnostics on the runners, taken out): the pixel looks through the water bath (body 0, its own line in the bath's
gas over its liquid: no haze there) and a tube stood in it (body 2, which bends its view). At frame 11554 the bath's
first bubbles appear (its vec4 6, the steam's extinction 0.0513 a cm); the pixel is read. Two frames later the
extinction steps by its 3 % (0.0529) and nothing in the pixel's key moves: a body's bubbles are in no signature of its
own, a pixel keys what its own line crosses of them by its haze, and this one's own line crosses none, while the rays
the tube bends do. The pixel waits idle, stale; at frame 11558 a level creeps (only what lies moved), the pixel goes on
by the lay (correctly for the lay), and O48, reading it again, finds the stale bubbles. A scene table with only that
one number as it was at frame 11554 passes. The flame's data (Q-19) moved the burner's heat a little, so the bath
began to boil within the lay's frames; on main it did not, by timing alone. The hole is main's.

The mend, at the cause (what keys a pixel, not O48 or the test):
- `optics_pixel.glsl` `bubbles_told`: a body's bubbles (its vec4s 6 and 8, each quantised, so they stand while a boil
  stands) as a number of the key's small part; `path_of` sums it over the pixel's layers and, where a vessel bends its
  view, takes it into the key's x: such a pixel is read again at each step of any of its bodies' bubbles.
- `optics_scene.cpp`: the same bubbles in the signature of what stands behind a body (SET's z) and in its look (Stage
  518's, which says a moved key stood): a pixel whose rays reach a body behind its vessel is read again at a step of
  that body's bubbles, not gone on by.
- `tools/shader_budget.json` raised by what that adds (10 lines, one function).

Cost: pixels of a bent view through or before a boiling vessel are read again at each 3 % step of its bubbles, as its
own line's pixels already were.
