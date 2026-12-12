# TDD 382: iodine sublimes, and a gas is seen by what it absorbs (Stage 382)

The user's ask (2026-12-09, after boiling water in Stage 369 and seeing nothing): "Shouldn't steam appear in the vessel
itself as a layer before leaving through the mouth to the outside? ... Perhaps we need some experiment with a darker
steam/smoke cloud so it's more evident. What about iodid or something like that?", then "Please do".

So this stage gives the tables iodine as a solid and as a gas, lets the solid sublime (GAME_SPEC §8), and draws a gas
by what it absorbs wherever it is: the headspace a vessel holds, and the plume its mouth sends out (§11, §12). Iodine
is the first coloured gas the tables have; any later one (nitrogen dioxide, bromine, chlorine) is an entry in the data.

**Bit:** a behaviour change only where iodine is: new species, and a new reaction whose rate the crystals' surface sets
(§2; the surface law's new branch takes no other reaction of the tables). Every digest moves all the same (a
digest is the save's JSON, and the save lists every species of the table and each cell's amount of each), so every
session is made again by its readings (`make sessions`: each within its instrument's resolution of its record; §7). The
headspace and the plume are pictures of the state, never state.

| Phase | What | Status |
|---|---|---|
| 382.1 | The data: `iodine` I2(s), `iodine_vapour` I2(g), `iodine_sublimation`; the vapour's spectrum, the crystals' colour; sources, gate tests | Done |
| 382.2 | The kernel: a sealed cell saturates, an open beaker loses its iodine, a cooled cell takes crystals back | Done |
| 382.3 | The pass: a vessel's headspace absorbs by its gas (`GAS_ROW`, a layer's `gas_cm`), the GPU's and the truth's alike | Done |
| 382.4 | The plume: what a mouth sends absorbs as it rises and spreads; the buoyant exchange counted whole; a tint's rows widen with the height | Done |
| 382.5 | The experiment "Iodine sublimes"; a person-paced screen test | Done |
| 382.6 | The user's look (§6): a vessel stood in another within its walls; sublimation at the rate its vapour leaves the crystals through the air (§2); the flask stoppered | Done |
| 382.7 | The GPU's cost (§6): a kept beam keeps the gas its rays crossed; pixels with no kept record (a close view past the pool) stepped in turns under the rays' budget | Done |
| 382.8 | Docs, records: every golden record, pace part and time made again on the merged build (`make records`), none beyond its resolution | Done |

## 0. Seen before built (the user, 2026-12-10: "make better judgement as we add more smoke like features")

Stage 369's fog was white on a pale wall: some 1 to 3 grey levels. A gas that absorbs is seen against anything bright.
Before any code, the saturated vapour's transmission across a 100 mL beaker (7 cm), from the two sources of 382.1 (the
vapour pressure by JANAF's ΔfG, the cross-section Saiz-Lopez et al.'s at 10 nm means), its light against a wall of
200 grey:

| Over its crystals | Vapour pressure | Through, at 530 nm | Red, green, blue through | The wall's 200 grey seen |
|---|---|---|---|---|
| 20 °C | 26.8 Pa | 0.86 | 0.99, 0.88, 0.97 | 198, 175, 194 |
| 25 °C | 41.2 Pa | 0.80 | 0.98, 0.82, 0.95 | 197, 164, 191 |
| 40 °C | 138 Pa | 0.49 | 0.95, 0.54, 0.86 | 190, 107, 172 |
| 50 °C | 289 Pa | 0.23 | 0.90, 0.29, 0.74 | 181, 57, 149 |
| 60 °C | 580 Pa | 0.06 | 0.82, 0.09, 0.58 | 165, 19, 117 |

So a beaker of iodine on the bench is faintly pink-violet, and one warmed on a water bath to 50 or 60 °C deep violet:
tens of grey levels at room temperature, a hundred and more warm. (Sealed, it reaches these; open, its headspace holds
what its crystals give against what the mouth's exchange takes, §2: a fine powder's near these, a few crystals' pale.)

## 1. The data

- **Thermochemistry**: NIST-JANAF (Chase 1998), I-024 I2(cr) (the reference state) and I-027 I2(g), at 298.15 K:

  | | ΔfH (kJ/mol) | S° (J/mol K) | Cp (J/mol K) |
  |---|---|---|---|
  | I2(cr) | 0 | 116.142 | 54.436 |
  | I2(g) | 62.421 | 260.685 | 36.887 |

  The tables' constant-Cp form gives, against what was measured or tabulated:

  | | The model | The source |
  |---|---|---|
  | 298.15 K | 41.15 Pa | JANAF ΔfG 19.325 kJ/mol: 41.15 Pa |
  | 312.0 K | 125.6 Pa (0.94 mmHg) | CRC: 1 mmHg at 38.7 °C |
  | 346.35 K | 1338 Pa (10.03 mmHg) | CRC: 10 mmHg at 73.2 °C |
  | 350 K | 1672 Pa | JANAF ΔfG 11.910 kJ/mol: 1669 Pa |
  | 386.75 K (it melts) | 12.33 kPa | JANAF's melting point; 12.07 kPa at the triple point |

- **Its spectrum**: Saiz-Lopez, Saunders, Joseph, Ashworth and Plane 2004 (ACP 4:1443), measured at 295 K and 760 Torr,
  4 cm⁻¹ resolution, 182 to 750 nm, the supplement's table. The peak, 533.0 nm, σ = (4.24 ± 0.50) × 10⁻¹⁸ cm². The pass
  reads 1 nm rows, so the table is the mean over each nanometre, as L/mol/cm (decadic): ε = σ N_A / (1000 ln 10); 750 to
  780 nm by the last 10 nm's mean, falling to nought (design).
- **Its diffusion in air**: Takahashi 1966 (J. Nucl. Sci. Technol. 3:401), by a diffusion tube in dried air at room
  temperature, "about 0.08 cm²/sec"; the temperature's exponent 1.75, Fuller, Schettler and Giddings's. (Langmuir's
  1918 reading of Morse's iodine sphere, 0.053, which he took to be hindered, and its 2009 re-reading, 0.072, agree.)
- **The crystals**: grey-black with a violet sheen, a reflectance calibrated to the colour (as every solid's in
  `media.json` is); density 4.933 g/cm³ (CRC).

## 2. The kernel

`iodine_sublimation`, I2(s) → I2(g), the heat of sublimation (62.4 kJ/mol) from the cell. What a mouth's exchange
carries out it carries out (D, convection: §6), and the crystals make it good as fast as they can.

**How fast** (382.6; first built on the equilibrium law, §8, as every evaporation is, which the user's look undid: an
open beaker's air held the table's 572 Pa however few its crystals, and its plume rose violet a metre and more). By the
surface law (§7), its two resistances in series, `1/r = 1/s + 1/t`, times the crystals' area:

- **The surface** `s`, Hertz and Knudsen's flux off a crystal into vacuum with a sticking coefficient of one, `P_sat /
  √(2π M R T)`, as the law's `prefactor e^(−Ea/RT) (1 − e^(−|A|/RT))`: `P_sat` JANAF's (ΔH 62.421 kJ/mol, ΔS 144.543
  J/mol K) and the root at 298.15 K, `5.6432 × 10¹⁰` mol/m² s, `Ea` the ΔH. No sticking coefficient measured for
  iodine was read; it does not matter, as follows.
- **The air** `t`, a new branch of the surface law for a reaction with nothing dissolved and no driver, one gas among
  its terms: that gas carried through the cell's gas round each grain by diffusion, Maxwell's law for a sphere in still
  gas (Sh 2), `2 D / d × |c_eq − c|` per area, `c` its concentration in the cell's gas, `c_eq = c e^(A / ν R T)` the
  equilibrium's at the surface (an ideal gas's activity its fraction: the table's pressure over the crystals; an
  absent vapour read from one quantum's worth), `D` the measured one (Takahashi's, §1). The way it goes is the
  affinity's: a supersaturated gas deposits on the crystals by the same law. Stage 111's branch is the same law with
  the gas a driver taken at a surface that holds none of it (magnesium burning).

The surface step is 4000 to 18000 times faster than the air's, so the rate is Maxwell's: a sphere's `2π d D (c_sat −
c)`, in proportion to its diameter, which Morse 1910 found for iodine spheres in still air (Proc. Am. Acad. 45, 363;
its numbers too few for a gate: no temperature, no times). The crystals' number and so their size from the bench's
`particles` (one lump without it); none there, the vapour deposits on nothing (no nuclei form in the gas).

Tests (`native/tests/test_iodine.cpp`): the table's vapour pressure against JANAF's ΔfG at 298.15, 300 and 350 K
(0.5 %), the CRC's 1 and 10 mmHg (8 % and 3 %: their rounding), the triple point's 12.07 kPa (3 %); the diffusion
coefficient; the spectrum's 1 nm means against the measured peak. A sealed cell, 2.5 g of iodine in 20 crystals with a
quarter of a litre of air at 25 and 60 °C (a quarter-second step): its first step's rate Maxwell's (at 60 °C to 0.1 %,
234.52 µg/s against 234.55), half the table's pressure no sooner than 5 s, ten minutes on the table's at its cooled
temperature to 1e-3 (at 60 °C 569.70 Pa against 569.74), entropy rising, its totals kept, nothing moving after (D3).
0.5 % of iodine in 1.2 L of air at 25 °C (twelve times saturation) over 20 crystals: deposits at Maxwell's rate (81.21
µg/s against 81.45), an hour on 44.4 Pa at 25.3 °C (the table's 42.2 there) and the crystals grown, the cell warmed;
with no crystals the vapour stays; a milligram in a litre at 60 °C, one crystal, all sublimes.

On the bench (`native/tests/game/test_iodine_lab.cpp`), 2 g of iodine in a 250 mL beaker at 60 °C, a second on, then
two minutes open:

| The iodine | Its air, a second on | The table's there | Lost in two minutes |
|---|---|---|---|
| A powder, a million grains (75 µm) | 433 Pa at 56.1 °C | 441 Pa | 262 mg, cooled to 45 °C |
| One lump (9 mm) | 0.80 Pa at 60.0 °C | 572 Pa | 2.3 mg, cooled to 48 °C |

The mouth's exchange of the kernel (Stage 89's diffusion and buoyant convection) carries the warm gas out some 40 mL a
second: a powder's surface keeps up with it, a lump's a thousandth of it does not.

## 3. The pass

A vessel's headspace is the path in it neither through liquid nor through what lies on its floor. The pass draws a gas
there by its absorption, the cell's gas's `Σ ε_i c_i ln 10` (c the gas's moles over the gas's volume, to 0.2 % as a
liquid's) in a row of its own (`GAS_ROW`, the set's tenth; `ROWS_PER_SET` 11, the temperatures' row kept the last: a
body's colour tag is made of the rows before it) and a layer's path through the headspace (`gas_cm`: from the top of
its contents, or its floor, to its rim, times its chord; an upside-down vessel, pouring, none). What the gas takes is
added to the optical depth wherever a layer's is taken (`gas_depth`: `shade_layer`, the beam's `body_does`, a layer
read along a bent ray, the relay), so the GPU's pass and the truth's (`exact_through`) are one source; the flat drawing
fills the headspace with its colour where it takes any light. What it takes it gives back at the contents'
temperature, as a liquid's does (Kirchhoff, Stage 53's `heat.x`).

The powder's beaker above (§2), 0.104 mmol/L of vapour, 0.218 per cm at 533 nm; a pixel half way up its headspace,
against the same beaker of air, by the truth's colour: red 1.02, green 0.31, blue 0.82 (violet). A ray through it at
450, 533 and 650 nm, the pass against the truth: 0.6239 and 0.6237, 0.1631 and 0.1616, 0.6656 and 0.6656 (through air
0.729): the pass's beam reads the chord at its corners, which shows where the vapour is darkest, some 0.002 of the
room's light. (On the equilibrium law, a second on: 0.206 mmol/L, green 0.11.)

The source grew by 9 lines and one function (`tools/shader_budget.json`); each pass's SPIR-V some 0.3 % more
instructions (`tools/pass_budget.json`).

## 4. The plume

Stage 369's cloud (`lab/cloud.hpp`) is a plume with a tracer on it: the share s of what rises on each point of its
mixing line, and a fog where that line passes a vapour's saturation. A gas that absorbs light is a second tracer on the
same plume, seen whether or not anything condenses:

- **What it is**: each gas the mouth sends whose optics are `absorb` (`chem::optics::Kind::Absorb`), its fraction in
  what rises over the room's (`Rise::tinted`); the mouth's gas a second carries it as it carries the vapours (sent over
  the excess, summed with theirs).
- **Its column**: the mixture's moles a litre along the line, `s P / (R T(s)) × 10⁻³`, over the plume's Gaussian width
  as the fog's extinction is (`2 ∫ c(s₀ e^(−u²)) du`, no fog's edge: its whole width), tabulated by the share on a line
  of sight's nearest point; a cell's column times its plume's width in cm, in mol/L cm, the grid's second channel
  (MANTLE), its puffs' harmonics as the fog's.
- **What it takes**: `Σ ε_i ln 10 x_i` at each nm (`Cloud::absorb`, a share of its most, `absorb_most`). On the screen a
  second Cone over the cloud's box and field ("vapour"), `field_absorb` its gas row and `field_scale` its most, `MORE.y`
  5: the pass reads its column into the layer's `gas_cm`, so what the headspace's gas takes (382.3) the plume's takes,
  by the same `gas_depth`, the GPU's and the truth's alike; the flat drawing fills its outline with what half its most
  column takes. A cloud with no fog draws no "steam" body.
- **What it rises by** (a fix to Stage 369's count, every cloud's): the mouth's buoyant exchange swaps as many moles of
  the vessel's gas out as of the room's in; its heat over the room's and its lightness are its whole gas's,
  `n c_p,in (T_in − T_room)` and `n (M_room − M_in)`, and each gas sent adds only what diffusion and settling send of
  it. Counted by the gases sent out on net alone (Stage 369's), the warm air an iodine beaker's mouth sends out was not
  counted and its iodine, 8.8 times as heavy as air, made the plume sink: none drawn.
- **Near the balance**: a plume that sinks is not drawn yet (Stage 369's), and at the balance the plume's flux falls to
  nothing, so the share on its axis at the mouth is one: a tint would appear at full strength as the balance is
  passed. A gas heavier than the room's air is weighed by the plume's net buoyancy over its gross, `H / (H + heavy)`
  (heavy: its gases' heaviness as heat, `−light c_p T`), from nothing at the balance to one far from it. Steam is never
  heavy: one.
- **Its rows widen with the height** (`Cloud::foot`, the body's `field_foot`, the pass's `FORM.z`): a strong absorber is
  seen far up, where its plume is wide (a box some 1.5 m wide and high over a 60 °C beaker), and the grid's 16 cells
  across it left the mouth a cell or two. A tint's row at a share h of its height spans the box's width times
  `foot + (1 − foot) h`, the narrowest straight widening that holds each height's width (a plume's own is straight);
  a fog's rows as wide as its box, as before.

Tests (`native/tests/game/test_iodine_lab.cpp`), a 250 mL beaker of 2 g of iodine powder at 60 °C, a second on (§2:
its air near the table's; a lump's sends a five-hundredth of it):

- What it sends: 3.2 mg of iodine a second; the plume rises by 2.23 W (its warm air's), 2.9 mmol/s of its gas at 56 °C;
  no fog. Its box 137 cm wide, its foot a fifth of it, 150 cm high (the most a cloud is followed). On its axis, of the
  green at its most: 0.16 taken a centimetre over the mouth, 0.13 ten centimetres up, 0.08 half a metre up. What it
  takes is the vapour's spectrum: most at 520 to 560 nm, under a tenth of that at 650 nm and a fifth at 420. At the
  room's 20 °C the same beaker sends its vapour by diffusion with nothing to lift it: none drawn.
- R-LIQ-8 (400 steps each, its mean and two phases): what is sent, from nothing to twice 60 °C's, at most 0.0096 of the
  green a step; the mouth's temperature over the room's, a tenth to twice 60 °C's, 0.0075. Before the fade was squared
  (by the net over the gross alone) the tint came in at the balance by 0.057 in one step: a plume barely rising is its
  mouth's gas a long way up. The time: a 200th of a cycle, 0.0001.
- On the screen at a person's pace, 20 s: the "vapour" body drawn in every frame, made again 286 times (the beaker
  cooling, `cloud::rounded`'s key); a pixel 3 px over the mouth on its axis, the pass and the truth the same to the
  bit at 450, 533 and 650 nm, 533 nm 0.617 against 0.730 without it.
- The steam's tests (Stage 369) pass with the exchange counted whole.

## 5. The experiment

"Iodine sublimes" (`data/benches/iodine.json`, `data/experiments.json`; a showcase with no tutorial, as "mercury" and
"layers": no golden record, its shares `unmeasured`): a water bath of 1000 g in a 2000 mL beaker (ISO 3819's low form, 130 mm across, §6) at 80 °C with a
burner; a 250 mL conical flask with a gram of iodine (50 crystals, some 2 mm each) at the room's 20 °C; a 250 mL
beaker with two grams (100 crystals) at 60 °C; a stopper for the flask. The trust page's simplifications
`iodine_sublimes` (the model) and `coloured_gas_drawn` (the picture), §20 written from them.

A person's pace (`test_iodine_lab.cpp`, the experiment): a second and a half before each gesture; the burner dragged
under the bath, its valve half open; the stopper put in the flask; the flask carried onto the bath and stood in it,
drawn within the bath's walls (§6); the clock at 10×; 9 s of the screen. The flask at 79.1 °C, its headspace at 533 nm
by the truth 0.085 of the light against 0.726 at 20 °C; the open beaker, cooled to 49 °C, 0.602: its crystals give
the vapour slower than its mouth lets it out, its plume drawn in every frame and faint. (On the equilibrium law, the
flask open: 0.079; the beaker's plume a violet haze a metre high, §6.)

## 6. The user's look (2026-12-10)

"When the flask stand in the bath it protrudes out of the bath, creating overlapping and intersecting geometries. Also,
the iodine plumes high above the vessels in a faint pink purple haze, which is impossible ... because it's heavier
than air, right?" Approved: the three below.

- **Standing in a vessel** (`Ui::Impl::rect`, `place` "in"; Stage 71's): the first stood a little left of the outer's
  middle (28 % of its width), the second right of it, whatever their widths: a 85 mm conical flask in a 1000 mL
  beaker's 105 mm stood through its wall by some 13 mm (Dumas's flask in its bath alike). Now each keeps its place
  where it fits and is held where its sides clear the outer's inside at every height it stands to (its own outside
  there against the outer's inside there); one wider than that stands at the middle. First built against the
  inside's narrowest alone, with the inner's widest: the train's `lab_tests.rekey.2` found Le Chatelier's three test
  tubes in a beaker squeezed into one another by the beaker's rounded corner at its floor (a tube's round foot clears
  it), and the rule went height by height. The iodine lab's check of it reads the same way (the flask's outside within
  the bath's inside at 31 heights); its row's outline check takes each side's mean over two pixels, as one point
  there is one ray's (the truth's own points dip to 0.8 alone where the flask, now 21.5 px off the bath's middle,
  meets the bath's lens a little aside).
- **A larger bath** (the user, on the next look: "The bath doesn't look large enough for the flask"; then "find
  official large bath shapes and use those"): ISO 3819's 2000 mL low-form beaker, 130 mm across, at most 188 mm high,
  a least wall of 1.4 mm (its table read again in Wikipedia's reproduction of ISO 3819:2015), taken 185 high as the
  1000 mL's is 3 mm under its most; in the palette as `beaker_2000ml` (580 g of glass, the 1000 mL's 350 by its area
  and wall). The bath 1000 g of water in it, as deep round the flask as 600 g was in the 1000 mL beaker; the flask
  38 and 41 px clear of its walls. A crystallising dish (a wide, shallow bath; DIN 12337) was begun and set aside: its
  maker's table could not be read (the page refuses automated reading); a candidate stage of its own.
- **The vapour's rate** (§2): on the equilibrium law an open beaker's air held the table's pressure, its mouth sending
  out 3.9 mg a second; with its rate the air's, two grams in a hundred crystals at 60 °C keep the air pale. Its plume
  is a little warm air with a trace of iodine in it, as is a real one: the haze the user saw had no source.
- **The experiment**: the flask stoppered before it goes in the bath (the violet kept in, as a demonstration's); the
  open beaker beside it shows how little leaves an open vessel.

- **The violet seen through the bath's water** (the user, on the next look: "the refraction done by the liquid stretches
  the image of the flask, and the haze is refracted with it, but ... is cropped to the width of the flask as it looks
  outside of the liquid"). A complex's members (the bath and the flask stood in it) were each read where the ray met
  the complex (the pass: `where_best`; the truth: where the line as it came crosses each one's plane), so the flask's
  gas came from its flat layer there: violet across its own outline, none past it, whatever the bent ray did. Now a
  member standing in another takes the gas its traced way crossed (`g_gas`, beside `g_chord`: what lies in it, the
  gas over that; a plain core of air at the ray's row, all of it), the pass's group trace and the truth's
  (`trace::GroupLanding::gas`) alike; the outermost, and a body alone, as before. Under the water a row a quarter up
  the flask: the violet from 12 to 104 px of its 117, and on each side of its outline its wall's bright edge (rays
  from the water meet the glass aslant and are all turned back at the air inside), no step at the outline. Before:
  violet from 2 to 114 px, a step at each side. The shader 37 lines more (`tools/shader_budget.json`: 8087 lines,
  353 functions).

- **The crop again, by the speed** (the user, on the look after: "the crop is still an issue ... with a 100x speedup
  the color looks correct ... with a 100x slow down the color appears as if there is no refraction. When on 1x it
  flickers"). The fix above reached a ray read alone (`ray_shade`: a pixel's corrections, and a probe's point) but not
  a pixel's beam, its fixed estimate: `beam_shade` read each body's layer where its middle ray met it, and the flask's
  gas there was again its flat layer's. Settled, the corrections take a pixel to its rays' mean and the picture was
  right; what a pixel shows while its history starts again, or while its corrections wait, is mostly its beam, so
  how cropped it looked hung on how often each history started again (the speed, the governor's budget). Measured on
  the CPU's frames (`OpticsFrames`), the iodine bench's row a quarter up the flask: the first frame, its beams alone,
  violet out to the flask's outline (green over red 0.56 at it, 0.22 four pixels in; the truth's 1.01 and 1.00, its
  wall's bright edge); settled, the most apart from the truth 9.7 on the eye metric, at that edge. Now a beam keeps
  the gas its middle ray crossed at each node, as it keeps its chords (`Beam`'s `gas0`, `gas1`: `RayMet`'s `gas`; -1,
  the layer's), read between the nodes by their weights; its record two vec4s more (`KEPT_GEOMETRY` 48, `KEPT_VECS`
  and `CG_OPTICS_KEPT_VECS` 66), held by Stage 377's `kept_as` too. The first frame: clear at the outline, violet from
  12 to 104 px as the truth; settled, the most apart 4.2 (6.1 in single precision). `test_iodine_lab.cpp`'s
  experiment holds both.

- **Why the violet is not stretched with the flask** (the user, on the look after: "the flask shape is refracted, but
  the iodine cloud is not"). It is the physics, and the truth draws it so. Seen from afar through a round bath, a ray
  keeps its angular momentum about the axis, n times its distance from it times the sine of its angle with the radius
  (Bouguer's law). A ray that enters the water h from the axis passes h/n from it, so the flask's outside, radius a,
  is seen out to n·a: stretched by the water's 1.33. Inside the flask's air the same ray needs n sin θ = h/a under one,
  that is h < a, or it is turned back at the wall: the air, and its violet, is seen out to a, its own width. Between
  the two the wall shines by total internal reflection: an empty test tube in a glass of water looks silver at its
  sides. The bench's numbers: the flask 117 px wide where it stands, its violet under the water 107 px at its foot (the
  rest its wall's thickness and its rounded corner), its glass seen some 150 px wide. `data/plays/iodine.json` (a
  play: the experiment set going, pictures at 1x, slowed, sped up and closer, LAB_SHOTS) took the GPU's: as the
  truth's, slowed or not (the frames' flicker at 1x before this was the beams' crop above).

- **The GPU's cost of the flask in the bath** (the user: "Fix the GPU cost within this stage"). Measured by pass
  (`make pass-times PLAY=data/plays/iodine.json`, M3 Pro; GOVERNED=1 a player's frame), against the freezing point's
  play (`data/plays/nested.json`, a complex of the same kind) and four of the play's own variants (no flame; the flask
  beside the bath; the warm beaker taken away):
  - *Zoomed in* (the play's "close", the view at six times): a frame's mean 620 ms ungoverned, 598 governed, its worst
    1.6 s; Godot's fence timed out. The freezing point's alike (311 ms), so not iodine's. The cause: the bath's and
    the flask's rectangles, 1.29 million pixels on the screen there, are past the pool of kept beams (384 MiB, 381,000
    records, given to a rectangle whole or not at all), so they keep no beam; at each step of the lab (every other frame)
    every pixel of the bath's rectangle (576,073) was traced in full, and the full pass was never governed. Now (the
    host's pass, `optics_compute.cpp`'s `unkept_turn`) such pixels take turns: the host counts them (the union of the
    rectangles with no room), and a frame steps as many as the rays' budget holds beams (`RAY_POINTS_A_BEAM`, 8 points
    each), the rest waiting as they are; their lean step, which can only miss, is not taken. So the governor's budget
    holds the full pass too. A pixel with a record, a sensor's display, and every one where the budget holds them all,
    are stepped at once as before; the CPU's frames have no pool and never take turns (no picture, digest or golden
    moves). Zoomed in: the mean 152 ms ungoverned, 56 governed (its worst 110); the freezing point's 87 ms; a history
    starting again 1,003 ms of full pass to 130. What it gives up: there, a pixel settles over its turns (a close view's
    grain fades over seconds, not frames).
  - *The whole view at 1x*, governed: the frames alternate 4.5 and 28 ms (the display's pacing over a GPU frame of
    some 16 ms; the CPU's part 1.5 ms), a mean of 16.7 ms, the budget at or near its floor (30,000 to 47,000 points): as
    the freezing point's 16.9. Ungoverned, the corrections on the flask in the bath are the cost (26.7 ms of 37.7 at
    212,000 parts; the flask beside the bath 13.7): a ray through both meets twice the surfaces of one through the
    flask alone (9.5 meetings to 6.3, 4.1 quartics to 2.1, the CPU's study). The warm beaker's plume costs the screen's
    pass 1.5 ms (its box over half the screen).
  - *Open*: while the warm beaker's plume grows (its first minutes), its box and form change at every frame, and the
    bath's beams reach it (it stands in the bath's rows), so the bath's signature of what stands behind moves and half
    of its pixels are traced again a frame (the CPU's study: 153,000 of 168,000 full steps by the shape key). A kept beam
    meets a field where its outline is (O12 holds a kept beam to a fresh trace), so a field's outline is its shape; a
    field read where a kept ray crosses its plane, at shading, would free it.

Why the plume still rises at all: a warm beaker's air at 60 °C is some 12 % lighter than the room's, and the vapour in
it, saturated, makes it 4 % heavier: it rises, and its iodine with it, while warm (§4 "Near the balance"). A cool
vessel's vapour, heavier than the air, would pour down its side (Open).

## Open

- **A deposit on a cold surface.** The cell is one temperature: crystals come back where the whole cell is cooled, not
  on a cold flask's floor over a warm beaker, the demonstration's. Wall deposits and films (GAME_SPEC §11 "Wall films")
  are the next stage.
- **Liquid iodine.** It melts at 113.6 °C; heated past that the crystals stay crystals here (JANAF's I2(l) is there for
  the stage that adds it).
- **Iodine in water.** Its solubility (0.33 g/L) and its Henry's law tie `iodine_aq` to the solid and the gas; neither
  is here, so iodine crystals in water do not dissolve, and iodine water gives off no vapour.
- **The headspace's profile.** The gas is one cell's, drawn uniform; a still open beaker's is richer near its crystals
  and leaner at its mouth.
- **A plume that sinks.** Iodine's vapour is 8.8 times as heavy as air: a cool open vessel's would pour down its side
  and pool on the bench. Not drawn (Stage 369's), and near the balance the tint is faded by design (§4).
- **Crystallites in the plume.** Cooled on its mixing line, the vapour would deposit as fine crystals (a smoke), as
  steam's makes fog; not drawn.
