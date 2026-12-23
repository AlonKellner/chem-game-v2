# Upper years: analytical, physical and inorganic chemistry

**Requirements:** R-Y2-AN, R-Y2-INORG, R-Y3-PHYS and R-Y3-INSTR (`REQUIREMENTS.md`).
**Status:** a gap analysis and design, its statuses refreshed 2026-12-21. Landed since: excess volumes and
`partial_molar_volume` (Stage 427), `sedimentation_velocity`, `sedimentation_equilibrium` and `isopycnic` (Stages 508,
546), and some species (§2.8). Of §3's order of work, items 5 and 8 are partly done and the rest open.
**Stage:** 141 (2026-12-02).
**Research**, with each item's laws, gate datasets, instruments and nearness:
`research/R3_analytical_physical.md`. **Its markers** distinguish values read at the source, cited but not re-read
([R]), and computed ([C]). The list of open lookups is at its end. **What is taught:**
`research/R1_curricula.md` §2–3.

The user, 2026-12-02: "Advanced analytical and physical chemistry should also have experiments", and "include any
other reasonable experiment that we did not include yet, like the reverse osmosis I mentioned".

## 1. What the courses teach

From the curriculum survey (R1):
- **Analytical (year 2):**
  - UV-Vis calibration;
  - titrations (acid–base, EDTA, redox, potentiometric);
  - GC;
  - AAS;
  - statistics.
- **Year-2 inorganic:** thinly sourced.
- **Physical chemistry (year 3, eight universities).** The most common labs, each in 4–5 of the 8:
  - bomb calorimetry;
  - HCl/DCl infrared;
  - acetone iodination;
  - the iodine spectrum;
  - conjugated dyes (a particle in a box).
- **Instrumental analysis:** mostly GC, HPLC and MS.

The engine already holds several year-3 experiments:
- the azeotrope (`mixtures`);
- Kohlrausch's law (`conductivity`);
- a bomb-less combustion calorimeter (`combustion`);
- surface tension (`capillary`);
- Clausius–Clapeyron (`vapour`);
- the hydrogen Balmer lines (`spectra`).

## 2. The physics each lab needs, and how near the engine is

### 2.1 Statistics: the analytical course's base (R-Y2-AN, R-TOOL-1)

**Open.** Only a reading's stated uncertainty has landed (Stage 145).

- **The gap.** `notebook.hpp` has only an unweighted line fit with R². `instruments.hpp` gives each reading a fixed
  seeded bias and **no repeatability noise**, so repeated readings are identical.
- **What is needed:**
  - per-reading noise, drawn deterministically from the seed and the reading's index;
  - t and F quantiles;
  - regression errors;
  - confidence intervals;
  - Grubbs' test and Q;
  - t-tests;
  - LOD and LOQ;
  - standard addition and internal standards.

  The tool list is in `TEACHING.md` §2.1.
- **Gates:** NIST's Statistical Reference Datasets (for example, Norris's slope, 1.00211681802045).
- **Noise changes readings, so the goldens move.** The user approved it on 2026-12-02, with a seed that keeps every CPU
  session fully deterministic, at least optionally (R-SEED-1). Re-recorded goldens still come with their evidence.

### 2.2 The membrane: osmosis, reverse osmosis, dialysis (R-Y1-2, the user's example)

**Open.**

**The membrane is the porous divider's opposite** (Stage 112, `CellMeta::Divider`):

| | Porous divider (today) | Membrane (proposed) |
|---|---|---|
| Solutes | pass, at D/F | held back (σ = 1), or passing at their own ω |
| Liquid | blocked | water passes |
| The two levels | kept level | free to differ |

**The law.** Water crosses by Kedem–Katchalsky: J_w = L_p (ΔP − σΔΠ), driven as a chemical-potential difference.
Π comes from the engine's own water activity (Pitzer's φ, already computed). The hydrostatic difference enters ΔP
through the existing heads (Stage 94).

**What students see is a rate.** 0.1 mol/kg NaCl has Π ≈ 4.6 bar, an equilibrium head of 47 m, so a thistle funnel
never reaches equilibrium [C].

**Reverse osmosis** is a syringe or piston pressing the feed onto a membrane coupon, with the conductivity meter
(Stage 65) on the permeate.

**Gates:**
1. A sealed column stops at ρgh = Π. Thermodynamics alone; nothing to fetch.
2. A BW30 polyamide coupon at 15.5 bar and 2,000 ppm NaCl gives 44.6 L m⁻² h⁻¹ and 99.5 % rejection. The datasheet
   gives A ≈ 3.3 L m⁻² h⁻¹ bar⁻¹ and B ≈ 6×10⁻⁸ m/s.
3. Visking tubing's L_p and σ against Ginzburg and Katchalsky (1963). Their table is still to be read [R].

**Dialysis** is the same edge with σ < 1 and a large ω for small ions. A bag of salt and starch loses its salt and
keeps its starch.

**Also needed:**
- sucrose's Pitzer self-interaction (sucrose is a neutral solute since Stage 558, without one);
- a §20 row: "the membrane is rigid".

### 2.3 Chromatography (R-Y2-AN, R-Y3-INSTR)

**Open.**

- **The model: a chain of partition cells.** This is the equilibrium–dispersive model as a plate chain:
  - N = L/H(u), with H from van Deemter terms the engine can compute (D_m for gases and liquids, particle size, film);
  - instant partition in each cell;
  - advection of the mobile phase.
- **Why it fits.** Every move is a `transfer`, so conservation is exact. Stage 47's layers and Stages 97/98's tube
  paths are already chains of cells. "Cells only where the band is" keeps N cheap.
- **Shapes.** Gaussians of variance L·H and the right retention times emerge. Langmuir saturation gives tailing.
- **TLC and paper** run the same chain upright, with a Washburn front (surface tension and viscosity exist).
- **The order:**
  1. a column of two coloured dyes;
  2. TLC;
  3. GC (gas mobile phase, γ∞);
  4. HPLC.
- **Gate:** a cited van Deemter curve reproduced from its D_m and particle size.
- The organic track's analytic bands (`UPPER_YEARS_ORGANIC_BIO_POLYMER.md` §4) are the cheap form of the same thing.
  Which is used where is decided in the stage.

### 2.4 Electroanalysis, on Stage 110 (R-Y2-AN, R-Y3-INSTR)

**Open.** What it stands on has landed (Stages 110, 139, 140, 151, 155).

Stage 110 and its follow-ups 139 and 140 (cells, electrolysis, a battery) provide E = A/nF,
Butler–Volmer and current carried by the ions. On top of them:
- **Potentiometry and ion-selective electrodes.** Nikolsky–Eisenman with IUPAC selectivity tables; Gran plots.
- **Cyclic voltammetry.** The exact semi-integral form, a profile with no grid (memory: gradients as profiles).
  Ferricyanide in KCl first; Randles–Ševčík is the gate.
- **Coulometry and Karl Fischer** (10.71 C per mg of water).

### 2.5 Spectroscopy beyond the scene's range (R-Y3-PHYS, R-Y3-INSTR)

| Lab | Needs | Today |
|---|---|---|
| AAS and AES (Cu, Zn, Fe, Mg and Pb lines), quinine fluorescence | UV, 190–380 nm | **Open.** The scene starts at 380 nm |
| HCl/DCl rovibrational IR | 3.47 and 4.78 µm (NIST constants: ωe = 2990.9463 cm⁻¹ for HCl) | **Open.** The scene has 8–14 µm only |
| I₂ vibronic band (B ← X) | about 0.2 nm resolution | **Open.** The spectrophotometer resolves 4 nm; iodine's vapour is three broad bands, without the fine ones (Stage 520) |
| Balmer series and the Rydberg constant | visible lines | **Done** (`spectra`) |
| Particle in a box (conjugated dyes) | measured λmax and ε (PhotochemCAD) | **Open.** Data to fetch |
| Stern–Volmer quenching | a fluorimeter; K_SV for quinine with chloride | **Open.** Data to fetch |
| Standard addition, internal standards | statistics (§2.1) | **Open.** |

**Recommendation: extend the instruments, not the scene's pass.**
- a UV mode;
- a high-resolution visible mode;
- an FTIR over 400–4000 cm⁻¹, computed from HITRAN line lists and measured cross-sections.

The 8–14 µm range stays the thermal camera's. This is the same instrument-only question as the organic track's
(§4).

### 2.6 Physical chemistry, labs near the engine (R-Y3-PHYS)

| Lab | Missing term or piece | Nearness |
|---|---|---|
| Binary diagram and azeotrope | sampling of liquid and vapour, and a still (the NRTL fit exists: `mixtures`) | **Partly: `mixtures`, and the refractometer a sample is read by (Stage 474); left: the vapour's sample, a still, the diagram's lab.** Near |
| Partial molar volumes | Redlich–Kister excess volume; φ_V(√m) for salts | **Done: Stage 427** (`partial_molar_volume`; 17 salts' volumes by Pitzer's terms) |
| Viscosity (Ostwald) | Grunberg–Nissan's interaction term, for the ethanol–water maximum; a viscometer (tube flow and the ideal mean, Stage 108, exist) | **Open.** Near |
| Surface tension of mixtures | Butler's equation (the pure liquids exist: `capillary`; a mixture's is its liquids' mean by volume, Stage 99) | **Open.** Near |
| Heat-capacity ratio (Clément–Desormes) | a fast adiabatic expansion through the existing tubes and manometers | **Open.** Near |
| Adsorption isotherm (acetic acid on charcoal) | Langmuir site equilibria on a solid | **Open.** Medium |
| Ternary diagram | a cloudy emulsion at the cloud point (a shaken emulsion's drops exist: Stage 560); a third liquid's pair data | **Open.** Medium |
| Bomb calorimetry | a gas cylinder with a regulator, and a steel vessel at about 30 atm. A pressure-vessel stage, shared with Schlenk work | **Open.** Medium |
| Fast kinetics (stopped flow, temperature jump) | a mixer and a fast detector; acetone iodination is the common slow form, near the existing iodine chemistry | **Open.** Medium |

### 2.7 Inorganic (R-Y2-INORG)

**Open**, each item below. (Copper's ammines and their analysis landed in Stages 130 and 138.)

- **Crystal-field splitting** from measured complex spectra. The nickel series (aqua, ammine, en) is the best first
  one; Lever's tables are still to be read.
- **Magnetic susceptibility.** A Gouy or Evans balance: one susceptibility per species, plus a force on the existing
  balance.
- **Inert-atmosphere technique (Schlenk).** A gas cylinder; Fe(OH)₂'s oxidation by air shows why air is kept out.
- **[Co(NH₃)₅Cl]Cl₂ and its isomers.** A chemistry-data stage like Stage 130. Its band positions and aquation rate
  are still to be read.
- **Graham's law** (first year) belongs with the gas pieces:
  - The NH₃/HCl ring is diffusion in air, so where it forms depends on the two vapour pressures and Fick's law, not
    on √M alone.
  - It needs HCl gas, a tube of cells, and a Knudsen conductance for true effusion.
  - Gates: √M for effusion, and the measured ring position.

### 2.8 Species that recur across these labs

- HCl(g) and DCl(g);
- I₂(s) and I₂(g) (**done: Stage 382**);
- sucrose (**done: Stage 558**);
- the nickel–ammonia and nickel–en series;
- Co(III) ammines;
- quinine or fluorescein;
- methanol (**done: Stage 565**) and chloroform as solvents.

The rest are open.

## 3. Order of work

1. **Statistics**, with repeatability noise (the goldens move, by approval). **Open.**
2. **The membrane:** osmosis, reverse osmosis, dialysis, the osmometer. **Open.**
3. **Instrument-only spectral extensions:** UV, high-resolution visible, FTIR. **Open.**
4. **The plate-chain chromatography:** column and TLC of dyes, then GC. **Open.**
5. **Small physical-chemistry terms, one stage each with its own gate:** excess volume, viscosity mixing, Butler,
   Langmuir, measured dye and complex spectra. **Partly: Stage 427 (excess volume); left: the rest.**
6. **Electroanalysis** on Stages 110, 139 and 140: ISE, CV, coulometry, Karl Fischer. **Open.**
7. **The pressure-vessel stage:** the bomb calorimeter and the Schlenk line. **Open.**
8. **The missing species** (§2.8), each where its lab needs it. **Partly: Stages 382, 558, 565; left: §2.8's rest.**

## 4. Open

1. **The open lookups**, each needed before its value enters `data/` (`research/R3_analytical_physical.md`, end):
   - Ginzburg and Katchalsky's table;
   - sucrose's osmotic coefficients;
   - the reverse-osmosis coupons' A and B;
   - ferricyanide's D;
   - NIST SRM 39j;
   - the Co(III) bands;
   - K_SV for quinine;
   - cyanine λmax and ε;
   - flame-AAS characteristic concentrations;
   - Kováts indices.
2. **Questions for the user:**
   - ~~Repeatability noise?~~ **Answered 2026-12-02:** yes, with a seed that keeps sessions fully deterministic, at least
     optionally (R-SEED-1).
   - ~~Instrument-only spectra?~~ **Answered 2026-12-02: yes.**
   - Is a rigid membrane acceptable as a declared simplification, or should a dialysis bag stretch?
