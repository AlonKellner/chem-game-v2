# TDD 382: iodine sublimes, and a gas is seen by what it absorbs (Stage 382)

The user's ask (2026-12-09, after boiling water in Stage 369 and seeing nothing): "Shouldn't steam appear in the vessel
itself as a layer before leaving through the mouth to the outside? ... Perhaps we need some experiment with a darker
steam/smoke cloud so it's more evident. What about iodid or something like that?", then "Please do".

So this stage gives the tables iodine as a solid and as a gas, lets the solid sublime (GAME_SPEC §8), and draws a gas
by what it absorbs wherever it is: the headspace a vessel holds, and the plume its mouth sends out (§11, §12). Iodine
is the first coloured gas the tables have; any later one (nitrogen dioxide, bromine, chlorine) is an entry in the data.

**Bit:** a behaviour change only where iodine is: new species and a new equilibrium. Every digest moves all the same (a
digest is the save's JSON, and the save lists every species of the table and each cell's amount of each), so every
session is made again by its readings (`make sessions`: each within its instrument's resolution of its record; §7). The
headspace and the plume are pictures of the state, never state.

| Phase | What | Status |
|---|---|---|
| 382.1 | The data: `iodine` I2(s), `iodine_vapour` I2(g), `iodine_sublimation` (equilibrium); the vapour's spectrum, the crystals' colour; sources, gate tests | Done |
| 382.2 | The kernel: a sealed cell saturates, an open beaker loses its iodine, a cooled cell takes crystals back | Done |
| 382.3 | The pass: a vessel's headspace absorbs by its gas (`GAS_ROW`, a layer's `gas_cm`), the GPU's and the truth's alike | Done |
| 382.4 | The plume: what a mouth sends absorbs as it rises and spreads; the buoyant exchange counted whole; a tint's rows widen with the height | Done |
| 382.5 | The experiment "Iodine sublimes"; a person-paced screen test | Done |
| 382.6 | Docs, records | Planned |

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
what the mouth's exchange leaves it, 382.2.)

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

`iodine_sublimation`, I2(s) → I2(g), the equilibrium law (§8), as every evaporation is: fast against a step, so a cell's
gas holds iodine at its saturation over the crystals while there are crystals, the heat of sublimation (62.4 kJ/mol)
from the cell. What a mouth's exchange carries out it carries out (D, convection: §6), and the crystals make it good.
A cooled cell's supersaturated gas deposits crystals back (the solve's "a solid not there that would form joins").

Tests (`native/tests/test_iodine.cpp`): the table's vapour pressure against JANAF's ΔfG at 298.15, 300 and 350 K
(0.5 %), the CRC's 1 and 10 mmHg (8 % and 3 %: their rounding), the triple point's 12.07 kPa (3 %); the diffusion
coefficient; the spectrum's 1 nm means against the measured peak. A sealed cell with air at 25 and 60 °C sublimes to the
table's pressure at its cooled temperature (1e-6), entropy rising, its totals kept, nothing moving after (D3); 0.5 % of
iodine in air at 25 °C (twelve times saturation) deposits crystals and warms the cell; a milligram in a litre at 60 °C
all sublimes.

On the bench (`native/tests/game/test_iodine_lab.cpp`): 2 g of crystals in a 250 mL beaker at 60 °C, a second on: at
59.1 °C, 16.4 mg of vapour in its 330 mL of air, 539.5 Pa, the table's to 1e-9. Open, it lost 264 mg in two minutes,
cooling to 45 °C: the mouth's exchange of the kernel (Stage 89's diffusion and buoyant convection) carrying the warm,
saturated gas out some 40 mL a second, the crystals making it good.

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

The beaker above, 0.206 mmol/L of vapour, 0.432 per cm at 533 nm; a pixel half way up its headspace, against the same
beaker of air, by the truth's colour: red 0.90, green 0.11, blue 0.69 (violet). A ray through it at 450, 533 and 650 nm,
the pass against the truth: 0.5353 and 0.5354, 0.0578 and 0.0559, 0.6085 and 0.6085 (through air 0.729): the pass's
beam reads the chord at its corners, which shows where the vapour is darkest, some 0.002 of the room's light.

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

Tests (`native/tests/game/test_iodine_lab.cpp`), a 250 mL beaker of 2 g of iodine at 60 °C, a second on:

- What it sends: 3.9 mg of iodine a second; the plume rises by 2.27 W (its warm air's), 2.9 mmol/s of its gas at 59 °C;
  no fog. Its box 138 cm wide, its foot a fifth of it, 150 cm high (the most a cloud is followed). On its axis, of the
  green at its most: 0.17 taken a centimetre over the mouth, 0.14 ten centimetres up, 0.09 half a metre up. What it
  takes is the vapour's spectrum: most at 520 to 560 nm, under a tenth of that at 650 nm and a fifth at 420. At the
  room's 20 °C the same beaker sends its vapour by diffusion with nothing to lift it: none drawn.
- R-LIQ-8 (400 steps each, its mean and two phases): what is sent, from nothing to twice 60 °C's, at most 0.010 of the
  green a step; the mouth's temperature over the room's, a tenth to twice 60 °C's, 0.008. Before the fade was squared
  (by the net over the gross alone) the tint came in at the balance by 0.057 in one step: a plume barely rising is its
  mouth's gas a long way up. The time: a 200th of a cycle, 0.0001.
- On the screen at a person's pace, 20 s: the "vapour" body drawn in every frame, made again 225 times (the beaker
  cooling, `cloud::rounded`'s key); a pixel 3 px over the mouth on its axis, the pass and the truth the same to the
  bit at 450, 533 and 650 nm, 533 nm 0.619 against 0.730 without it.
- The steam's tests (Stage 369) pass with the exchange counted whole.

## 5. The experiment

"Iodine sublimes" (`data/benches/iodine.json`, `data/experiments.json`; a showcase with no tutorial, as "mercury" and
"layers": no golden record, its shares `unmeasured`): a water bath of 600 g in a 1000 mL beaker at 80 °C with a
burner; a 250 mL conical flask with a gram of iodine at the room's 20 °C; a 250 mL beaker with two grams at 60 °C; a
stopper for the flask. The trust page's simplifications `iodine_sublimes` (the model) and `coloured_gas_drawn` (the
picture), §20 written from them.

A person's pace (`test_iodine_lab.cpp`, the experiment): a second and a half before each gesture; the burner dragged
under the bath, its valve half open; the flask carried onto the bath and stood in it; the clock at 10×; 9 s of the
screen. The flask at 79.6 °C, its headspace at 533 nm by the truth 0.079 of the light against 0.605 at 20 °C; the warm
beaker, cooled to 47 °C, its violet plume drawn in every frame.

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
