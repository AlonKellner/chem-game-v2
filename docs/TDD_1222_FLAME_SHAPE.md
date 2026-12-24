# Stage 1222: a salt flame's shape, its salt load and a room light dimmer

The user's look at Stage 1195: "The flames look almost unchanged", and potassium "is still almost invisible. Is that
expected? Why?" A potassium flame is faint but visible, lilac, in a real Bunsen flame. The user asks for three things
together:

- **(a) the real shape and the real brightness**: a flame drawn translucent, the metal's light where the flame is hot,
  at its measured radiance against the room's light, not a flat column at the display's brightest;
- **(b) the salt in the flame from a cited flame-test source**: one amount for every salt;
- **(c) a room light dimmer**, so that a faint flame shows in a dim room, as it does in a real lab.

This document's first section is the design, written and shown in pictures before anything is built. The tests (for
the dimmer, person-paced ones) come after the design is answered.

## 1. The design

### 1.1 What the game draws now, read from its own truth

The flames bench's burner, wide open, a drop of each salt's 0.1 M solution, as Stage 1195's test shoots it
(`~/Library/Caches/chem-game-v2/evidence/stage-1222/`, the truth before the display, in shares of the room's white):

| | Its own light at the flame's middle (the most of any pixel) |
|---|---|
| the wall | 0.73 |
| the plain flame (its inner cone) | 0.285; its mantle 0.014 to 0.10 |
| Na | 24.4 |
| Ba, Sr, Cu, Ca, Li | 59.5, 15.7, 11.1, 6.5, 2.1 |
| K | 0.0051 (4 % of the plain mantle's light where they overlap, 2.5 % of the whole flame's) |

So every salt but potassium is many times past the display's white. Each pixel is scaled down by its brightest
channel (Stage 82), and the whole column is drawn at one colour, at full value: the "flat, extreme" look. The metal's
light is already where the mantle is (`flame_field::MANTLE`), but at that brightness its shape cannot show. Stage
1195's chromaticity moves (up to 0.06 in u'v') happened inside that clipped column, which is why the flames look "almost
unchanged". Potassium is the reverse case: at a fiftieth of the plain flame's own light, nothing shows it.

### 1.2 The sources

| What | Number | Source (access) |
|---|---|---|
| A lab's light | 500 lx maintained (300 lx least, 500 lx at a workstation) | EN 12464-1 via DIALux's table; BG RCI's laboratory guideline (snippets only: the standard itself is paid) |
| A wall's reflectance | 0.5 to 0.8 | EN 12464-1 via Trilux (snippet only) |
| The room's white | 159 cd/m² (500 lx on a perfect white, E / π); the game's wall at 0.73 of it, 116 cd/m² | arithmetic on the above |
| A solution's feed into a flame | 2 to 6 mL/min of solution into 6 L/min of air | Jenway PFP7 flame photometer manual, specifications (full text) |
| What reaches the flame | as much as 95 % never does (5 %) | Harvey, *Analytical Chemistry 2.1*, §10.4 (open textbook; a statement, not a measurement) |
| A loop's drop, the check | 10 µL, a 4 mm platinum loop; a 1 µL loop delivering 50 % to 150 % of it | Leica's calibrated loops (catalogue snippet only); Albers and Fletcher 1983, J. Clin. Microbiol. 18, 40 (abstract) |
| A line's radiance | Planck's law at the flame's temperature times the line's equivalent width (a line can be no brighter than a black body at that temperature, LTE) | physics: the lines' A, g and E already in `data/flame.json` (NBS's), each line's f from its A |
| The eye opening in a dim room | the cones' threshold t(L) at an adaptation luminance L, eq. 4; the display's scale t(L_display) / t(L_world), eq. 3 | Ferwerda, Pattanaik, Shirley and Greenberg 1996, SIGGRAPH 96, 249 (full text) |

Not found, and asked as gaps (none is guessed into the game):
- **The plain Bunsen flame's own luminance** (cd/m², its inner cone and mantle). Its light is Stage 82's calibration
  (0.285 of the room's white, 45 cd/m², at its cone). Whether potassium's lilac shows over the blue depends on it. Absolute
  CH* and CO2* chemiluminescence of a premixed methane flame at 1 atm is the source to read next (Kathrotia et al., Appl.
  Phys. B 2012, not yet read).
- **How long a loop feeds a flame**: `fade_s` stays the calibrated 3 s.
- **The lines' collisional broadening in a flame at 1 atm** (Voigt's damping). With a Doppler line alone (`kept`, Stage
  1195) a thick line's equivalent width grows as the square root of ln τ. Its wings would make sodium's D lines some 3
  times brighter at a drop's column.

### 1.3 The salt in the flame (b): one amount for every salt

A flame test's flame holds its salt as a flame photometer's does: its solution's feed, of which a share reaches the
flame, in the burner's gas.
- The salt's share of the flame's cold gas: uptake × η / air = 4 mL/min × 0.05 / 6 L/min = **3.3e-5 L of solution per L of
  gas**, the same for every salt. Atoms in the hot gas: n = 3.3e-5 × M × N_A × 293 / T: at 0.1 M and 2200 K,
  **2.7e14 /cm³** (every atom free and neutral: ionisation and an element's own share of free atoms are not modelled,
  §20).
- The check, from a loop: 10 µL fed over the drop's 3 s into the Bunsen's own 16 L/min (its methane and primary air) is
  1.3e-5 L per L, 2.6 times less. The two agree to within what either source is.
- The flame test keeps its gesture (a drop carried into the flame, fading over `fade_s`), but what it sets is this
  concentration, not a number of moles: `per_mol` and `drop_ml`, both calibrated by eye, go.

### 1.4 The radiance (a): Planck's law times each line's equivalent width

- Each atomic line's radiance is B_λ(T) × W, its equivalent width W = Δλ_D √π τ₀ `kept`(τ₀) (Stage 1195's Doppler
  curve of growth). Its depth τ₀ comes from first principles: its f (from A, g_k and g_i), its Doppler width at T and the
  atoms' column N = n × path. The depth no longer needs potassium's colour to set its scale (Stage 1195's
  `taken_back`). Meyerriecks and Kosanke's colours stay as the tests (Table 3, at their 0.1 M flame).
- A molecule's bands keep their measured share of sodium's light (Stage 1195), so they are as bright as sodium's
  radiance times that share. No absolute band radiance is in the sources.
- What this gives at the flame's middle (N = 3.2e14 /cm², 1.2 cm of flame):

| | Planck × equivalent width | The game now |
|---|---|---|
| Na | 2.3 room whites, 360 cd/m² | 24.4 |
| Li | 0.27 | 2.1 |
| K | 0.0037, 0.6 cd/m² | 0.0051 |

  Sodium is ten times dimmer than now and still brighter than the wall. Potassium is about as it is: a physical
  potassium flame is far dimmer than a lit wall (0.6 cd/m² against 116). In a lit room it does not show, in the game or
  in a real lab.
- **Where the metal glows**: the mantle's column (`flame_field::MANTLE`, where the stream burns), as now. Each pixel's
  column of the salt is N at the flame's middle times the mantle's share there. A line's radiance is not proportional
  to its column (a thick line grows as √ln N), so each burner's glow is made at four columns, a factor 4 apart, and a
  pixel interpolates between them in ln N. Its shape follows: bright where the flame is thick, translucent at its edges
  and up its plume.
- Later, only if the pictures ask for it: a fifth channel, the burnt stream's column weighted by Boltzmann's factor at
  2 eV (where it is hot, not where it burns). The hot-gas channel (`HOT`) cannot serve: its column is nearly the same all
  the way up the box (a plume, 0.0125 to 0.0143 from the mouth to the top), which would draw the salt's light as a column
  to the top of the box.

### 1.5 The room light dimmer (c)

- **The control**: the top bar's lights become a dimmer. It is dragged over 1 % to 100 % in its logarithm and still
  steps 100, 30, 10, 3, 1 % on a click (Stage 90's). It eases (SM1: a change of the lights is drawn over 0.25 s).
- **What it scales**: the room's light, as now. That is the walls, the bench and the ambient light (the pass's `level`).
  What emits light of its own (a flame, a lamp, a glow) is untouched.
- **The eye**: the display's exposure stays Stage 90's meter and time constants, a declared eye adaptation. Its most open
  is no longer a fixed 8 times: it is the cones' opening at the room's level, t(L_full) / t(L_full × level) from Ferwerda
  et al.'s eq. 4 (L the wall's luminance, 116 cd/m² at full). That gives 1, 2.7, 5.5, 10.2 and 15.7 at 100, 30, 10, 3 and
  1 % (8 now). The rods (mesopic vision below 5 cd/m²) are not modelled (§20).
- **The display transform is unchanged** (scaled by the brightest channel, OKLCh into sRGB), and so is the Bezold-Brücke
  stage planned after 1195.

### 1.6 The pictures

`~/Library/Caches/chem-game-v2/evidence/stage-1222/`, made by `scripts/proto2.py` from the game's own truth (each metal's
light remade as §1.4 draws it, the room scaled by the level, the eye's gain metered over 120 px blocks):
- `flames-blind-lit.png`, `flames-blind-dim.png`: 1152's layout (none, Na, Li, K, Ca, Sr, Ba, Cu, no labels), the room
  lit and at 1 %;
- `flames-before-after.png`: per salt, the game now (lit, its own picture; at 1 %, its eye) beside the design (lit; at 1 %).

Seen:
- **Lit**: the flames are translucent and paler. The inner cone shows through lithium's, calcium's and copper's. Sodium
  is still a full orange column, as a real one is against a lit wall. Barium and strontium are bright. Potassium does not
  show.
- **At 1 %**: the room is dark grey. The plain flame is a clear blue, its cone and mantle tall. Potassium's flame is
  lavender beside the plain flame's blue: red up by 20 of 255 at its top, 9 lower down. It shows side by side; on its own
  it would read as a violet-blue flame. The other salts are bright and saturated again (the eye opens on them), and their
  shape shows: the cone through them and the taper.
- The game now at 1 % already shows most of potassium's tint (red up 14). What potassium needs is a dim room and an eye
  that opens. More violet weight is not what it needs.

### 1.7 The cost

- **The generator**: none (the mantle's channel as it is; the 170 rungs are not solved again).
- **The shader**: a burner's glow becomes four spectra (4 × 401 floats instead of 401). A flame sample reads two of them
  and blends them by its column's logarithm, two reads instead of one, on the flame's bodies alone.
- **The CPU**: four glows a frame for each burner whose flame holds a salt: some 100 lines × 4 curves of growth (`kept`, a
  table read). The lab's counted instructions change only in a flame test.
- **The dimmer**: a control and a table of the eye's opening (in the shader's `exposure_target`, `level`'s clamp).

### 1.8 What to build first

1. The radiance and the salt's concentration (§1.3, §1.4). This is what makes the flames translucent and shaped. Its
   tests:
   - sodium's and potassium's radiance against Planck × W by hand;
   - Meyerriecks and Kosanke's colours still within Stage 1195's limits;
   - the flat column gone: the flame's light falls from its middle to its edge across the picture.
2. The dimmer and Ferwerda's eye (§1.5), with person-paced tests of the control (drag, click, ease).
3. Then, if the pictures ask: the Boltzmann channel; Voigt's wings (a damping source); the plain flame's absolute
   luminance (a source).

## 2. What was built

### 2.1 The brightness and the salt load (§1.3, §1.4)

- **Planck × W** (`lab::flame`, `taken().per_mol`): sodium's lines at a loop's drop at the burner's 2200 K, each line
  B_λ(T) × Δλ_D √π τ₀ `kept`(τ₀, a), over the room's white at 560 nm (D65 at `ROOM_WHITE_CD_M2`, 100 cd/m²; the
  design's tables used 159 cd/m²). It replaces `per_mol` (1.2e8, set by eye). Every element's light stays
  `brightness()` times it, so the bands keep their share of sodium's light (`band_light`, still calibrated: no absolute
  band radiance is in the sources).
- **The depth is the feed's** (inbox request 1217, the user's (1)). First built, the depth stayed Stage 1195's fit to
  potassium's measured colour, 0.0037 of the feed's atoms, and potassium did not show (§2.4). Now every line's τ₀ is
  0.02654 f N / (√π Δν_D), N the feed's column: Jenway's 4 mL/min of 0.1 M, Harvey's 5 % reaching, 6 L/min of air at
  20 °C, all free and neutral at the burner's temperature, through the bench bore's 13 mm (3.5e14 atoms/cm² at 2200 K;
  potassium's 766.5 nm line τ₀ 2,812, held by hand to 3e-5). No salt's colour sets it.
- **Voigt wings** (`kept(τ, a)`): so deep a line grows as the root of its atoms only through its collisional wings.
  van Trigt, Hollander and Alkemade's measured a' (read in full): sodium 0.41 at 2389 K, potassium 0.78 and lithium 0.29
  at 1964 K, as T to the −1.2; the other metals take sodium's (§20). The curve of growth is tabled at 14 dampings (0,
  then 1/16 to 4 by √2), each in ln τ a tenth apart, made at first use; read between dampings in log-log (W goes as √a
  deep). Sodium's drop: 7.697 W/m²/sr against 7.691 by hand (each D line's Voigt integral, the test's own), 0.08 %.
  The open factor of 2 (Hofmann and Kohn's cross sections, quoted only) would make sodium 1.41 and potassium 1.27 times
  as bright (§20 `flame_test_drop`).
- **Potassium's grain, a real one, fixed.** At the feed's depth potassium's red pairs are so taken back that its 693
  and 580 nm lines carry about a hundredth of what the eye sees of it. Under Stage 498's rule (a line cut only if over a
  thousandth of the light or a fiftieth of what is seen) they were left to the pass's points: a pixel 24 from its
  neighbours (eye metric) at a drop, 50 at two (limit 1.5). Probed on the runners at four settings: cut where the eye
  takes a thousandth, at most 8 pairs, 6.5 and 12.1; at most 12 pairs (each run split at its nanometres), 1.19 and 1.49,
  and sodium's unchanged (4.34, limit 4.5). Built so: `spikes` cuts a line the eye takes a thousandth of, twelve pairs by
  default, their 24 cuts the pass's `MAX_CUTS`. A pixel through a flame and a lamp may lose the lamp's cuts. A K flame's
  pixels read 25 bands, not 17.
- **A loop's 10 µL** (`drop_ml` 0.01, Albers and Fletcher). The flame's load halves (0.1 M: 1 µmol); the tutorials'
  checks (0.3 and 0.05 µmol) still hold. The chloride's reference is a loop of 0.2 M: 4 µmol.
- **The shape**: the glow is the light where the mantle's column is thickest. `ui_compose` divides it by that path
  (the mantle part's scale times the field's largest mantle column), so each pixel's light is the glow times its column
  over the most, at any zoom. A single column, not the four planned (§1.4, §1.7): linear in the column (a thin edge's
  lines are not taken back the less), declared in §20. No new shader cost.
- **Readings** (`test_flame_brightness.cpp`, on GitHub's runners): sodium's drop 40.3 room whites (4,030 cd/m²; at
  1195's depth 1.76). The brightest pixel of a sodium flame's own light 33.6, its glow at the middle 34.1 (limit 25 %).
- **Known wrong, a limit set beforehand that failed**: "at least half a sodium flame's pixels within the display". It
  read 281 of 2632 at 1195's depth, 0 at the feed's. In a lit room a sodium flame is 1.5 times a white page at its middle, its red some 3, so its core
  is scaled pixel by pixel to the display's brightest and drawn flat. The cause: physical radiance past the display's white,
  with no roll-off yet. It is printed and not held (WARN, KNOWN WRONG), its limit kept as written: inbox request 1193,
  the user's C. The soft highlight roll-off for emitted light is a stage of its own, built with the Bezold-Brücke rule
  (both after the spectrum in the display transform), so the records move once.

### 2.1.1 Every salt against its Stage 1195 limits

On GitHub's runners (`test_flame_colours.cpp`), u'v' from each reference, at 1195's tip and now (the depth the feed's,
Voigt wings). Limits as 1195 set them: a salt's light within 0.02, drawn on dark within 0.03.

| Salt | 1195's tip | Now | Drawn, 1195 → now | Held |
|---|---|---|---|---|
| sodium | 0.0068 | 0.0069 | 0.0011 → 0.0012 | yes |
| lithium | 0.0005 | 0.0066 | 0.023 → 0.024 | yes |
| calcium | 0.0226 | 0.0239 | 0.0001 → 0.0030 | past its listed 0.023: awaiting the user |
| strontium | 0.0163 | 0.0239 | 0 → 0 | past 0.02: awaiting the user |
| barium | 0.0059 | 0.0160 | 0 → 0 | yes |
| copper | 0.0204 | 0.0204 | 0.0130 → 0.0130 | yes (known wrong at 1195, listed 0.021) |
| potassium, both pairs | under 0.002 (fitted) | 0.073 ((0.581, 0.194) in x, y) | — | known wrong, request 1217 |
| potassium, 766.5 : 769.9 | 1.14 | 1.38 (100 : 78 within a fifth) | — | yes |
| potassium shows (off the plain flame) | 0.0076 | 0.0160 (floor 0.005) | — | yes |

### 2.1.2 Known wrong, awaiting the user

Each warned (WARN, its limit as written), none folded into an earlier mark. With the user's word already: potassium's
colour (request 1217) and sodium's pixels within the display (request 1193).

| Check | Before (1195's depth) | Now | Limit |
|---|---|---|---|
| calcium's light from its reference (`test_flame_colours.cpp`) | 0.0226 | 0.0239 | 0.023 (known wrong, listed) |
| strontium's light from its reference (same) | 0.0163 | 0.0239 | 0.02 |
| strontium's bands' share of its light (`test_flame.cpp`, Stage 1195's pin) | 0.99 | 0.976 | 0.99 ± 0.5 % |
| sodium's drop, room whites (`test_flame_brightness.cpp`) | 1.76 | 40.3 | under 10 |
| Stage 82's sodium pixel shown, its red (`test_flame.cpp`, two drops) | 1.0 | 0.965 | 1 ± 1 % |
| Stage 90's sodium pixel shown, its red, at exposure 1 and 0.25 (`test_exposure.cpp`, two drops) | 1.0 | 0.984 | 1 ± 1 % |
| potassium's flame's name, by its light's chromaticity (`test_flame_names.cpp`, Stage 1152) | red | purplish red | "red" |

### 2.2 The eye adapts to the room's light alone

- The display's exposure no longer follows the meter's brightest block (Stage 90): `exposure_target(level)` is the
  room's alone. The wall beside a barium flame is shown as bright as beside none (0.55203 both). The host's meter pass
  still runs and its sums are cleared; nothing reads them. Its removal is left to a later stage (the pass list, its
  timing slots and `tools/pass_times.py` name it).

### 2.3 The dimmer and Ferwerda's cones (§1.5)

- The lights button is a dimmer. A drag along it moves the level a decade per button's width (110 px), right brighter,
  from where it was set at the press, to a whole per cent, between 1 % and 100 %. A tremor of 4 px is no drag. Let go
  where it was pressed, it is a click and steps 100, 30, 10, 3, 1 % as Stage 90's did (the next stop under where it is
  set). The button and the tutorials read where it is set (`Ui::room_level`). The room is drawn at a level that follows
  it in its logarithm (τ 0.08 s: 95 % in 0.24 s, settled within 0.6 s; SM1), and the screen is not at rest while it
  follows.
- The eye: the room is shown at level × t(100) / t(100 level), t the cones' threshold, Ferwerda et al.'s eq. 4
  [@ferwerda1996adaptation], 100 cd/m² the room's white. That is 1, 0.78, 0.52, 0.28 and 0.14 at 100, 30, 10, 3 and 1 %
  (Stage 90's 1, 1, 0.8, 0.24, 0.08). The rods are not modelled. Down to 79 % of full (log L ≥ 1.9, eq. 4's Weber branch) the eye makes up
  all of it: the room's picture is the same. The test first asked for a dimmer picture at every step down from 99 %; that
  contradicted eq. 4 itself, so it now asks for the same picture above 79 % and a dimmer one below.
- The per-pixel source grows by Ferwerda's threshold, one function: `tools/shader_budget.json` 10,416 to 10,428 lines
  of code, 455 to 456 functions (the exposure's pass alone calls it, once a frame). (The design's 1.5 took the wall's 116 cd/m² as the
  adaptation; built, the room's white, as the pass's unit.)
- Tests (`test_exposure.cpp`): Ferwerda's figures by hand; a click eased frame by frame, each frame under a third of
  the way and never at once; a drag at 2 px a frame (a person's pace) giving 10 % at a button's width, held at 1 %,
  staying where let go, and 3 % from 1 % at 56 px.

### 2.4 The pictures, as built

`~/Library/Caches/chem-game-v2/evidence/stage-1222/built/`, made by `scripts/built.py` from the game's own truth on
GitHub's runners (each salt as 1152's test shoots it). The room-lit part is scaled by the level; the flame's own light is
as it is; the exposure is Ferwerda's at the room's white alone; then the display's gamut map.
- `flames-blind-lit.png`, `flames-blind-dim.png`: none, Na, Li, K, Ca, Sr, Ba, Cu, unlabelled, the room lit and at 1 %.
- `flames-before-after.png`: per salt, 1195's tip (lit; at 1 % with its meter and 8× eye) beside the build (lit; 1 %).

Seen (the depth the feed's, Voigt wings, twelve cuts; the first build's, at 1195's fitted depth, kept in
`built-fitted-depth/`):
- **Potassium shows**: at 1 % its flame is a lavender beside the plain flame's blue, plainly told apart blind. Lit, it
  is still a pale flame like the plain one, as a potassium flame beside a lit room is.
- **Lit**: sodium, strontium and barium are flat, brighter than the display's white (known wrong, request 1193), and
  lithium's and calcium's cores now nearly so; the inner cone shows only at lithium's and calcium's foot and through
  copper's edge. At the fitted depth they were translucent: the feed's atoms make every line deep and bright (sodium 40
  room whites). The roll-off of request 1193's stage is what would bring the shape back in a lit room.
- **At 1 %**: the wall stays a dark grey beside every flame (at 1195's tip it went black beside sodium, strontium and
  barium). Every salt's flame is saturated and flat; the plain flame's and potassium's show their cones.
- No grain over any flame at either level.

### 2.5 Records

- `flames` made again on GitHub's runners (`make verify-record ID=flames`). 3,362 readings moved, the most by 1.19 of
  their resolution, so the list waits for the user (`make approvals`; land first, approve after). The moves are the
  solutions' pH after their flame tests, 0.011 to 0.012 up (5.566 to 5.578 for strontium's; calcium's 5.643 to 5.654).
  A loop now carries 10 µL, not 20, so less of each solution leaves with it. `qualitative` and `metal_unknown` stand as
  recorded (`verify_golden` on the runners).
- After the feed's depth and Voigt wings (request 1217), `flames` made again on the runners: no digest moved (its
  readings are the bench's chemistry, which the flame's light does not touch).
