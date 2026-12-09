# TDD 341: Activities with temperature (Stage 341)

GAME_SPEC §10 (the activity model). The user chose it on 2026-12-08, after Stage 321 ("let's start with 1 and then
proceed to the other options"): Stage 321's Open item "Temperature terms". The sources and their reading are in
`docs/DATA_SOURCES.md`, "Activities with temperature (Stage 341)".

**A behaviour change.** Every solution away from 25 °C gets new activity coefficients. Calibrations that were made
over a range of temperatures with 25 °C activities must be made again (§3). Where a digest moves, the record's
readings judge it. Readings beyond their resolution are listed in §6 for the user's approval.

## 1. What was wrong

Pitzer's equations were taken at 25 °C at every temperature (`data/simplifications.json`: "Activity coefficients are
those of 25 °C at every temperature"):

- **The Debye–Hückel slope** A_φ was held at 0.392. The real slope is 0.377 at 0 °C and 0.459 at 100 °C, from water's
  density and dielectric constant. The dielectric constant was also held at its 25 °C value, 78.4.
- **The pairs' β0, β1, β2 and Cφ** were all their 25 °C values.
- **Fitted crutches stood in for the missing temperature terms.** CuSO₄(aq)'s Hf, S° and Cp were fitted to its
  solubility from 0 to 100 °C with 25 °C activities; its Cp came out at +212 J/mol·K, where real ions have strongly
  negative values.

## 2. The design

### 2a. A_φ(T) from Archer and Wang's table

A first try computed A_φ from water itself: (1/3) (2π N_A ρ_w)^½ (e² / (4π ε₀ ε_r k T))^{3/2}, with Malmberg and
Maryott's (1956) ε_r and Kell's ρ_w. Its slope at 25 °C came out 3.6 % under Archer and Wang's, and the curve
further off. A_φ is therefore read from Archer and Wang's (1990) Table 5 itself (0.1 MPa, 0 to 100 °C,
`data/solutions.json`'s `a_phi_by_temperature`), taken as a share of its 25 °C row so that the data's 0.392, the one
every pair was fitted with, holds at 25 °C.

### 2b. The pairs' temperature terms

P(T) = P(25 °C) + [f(T) − f(298.15 K)], where f is the source's own temperature function. The game's 25 °C value is
kept as it is, and only the source's change with temperature is added.

- **Pairs in PHREEQC's pitzer.dat with A1–A5:** its analytic form, A1(1/T − 1/Tr) + A2 ln(T/Tr) + A3(T − Tr) +
  A4(T² − Tr²) + A5(1/T² − 1/Tr²). This applies to 16 of the 68 pairs: NaCl, KCl, HCl, NaOH, Na₂SO₄, K₂SO₄, the
  carbonates and bicarbonates, MgCl₂, CaCl₂, LiCl, SrCl₂, BaCl₂, CaSO₄, MgSO₄.
- **Other pairs with a first derivative at 25 °C:** P(T) = P25 + P′ (T − 298.15). These derivatives are Silvester and
  Pitzer 1978, through pytzer's transcription:
  - SP78 Table II, the 2:1 salts, is unscaled by 3/4 for β and 3/2^{5/2} for Cφ. pytzer's Cφ conversion for non-1:1
    salts is a factor of 2 off, so it is corrected.
  - These pairs are NH₄Cl, NaNO₃, KNO₃, KI, NaI, KH₂PO₄, the nitrates of Mg, Ca, Sr and Ba, and CuCl₂.
  - CuSO₄ takes Höffler 2017, Table 11.
  - The sulfuric acid pairs (H–HSO₄, H–SO₄) take Clegg, Rard and Pitzer 1994's β′. Their C(1) form is not the
    game's, so their Cφ′ is to be checked first.
- **Mixing terms:** pitzer.dat's own temperature terms where it has them (θ Ca–K, Ca–Na, Cl–HCO₃, and eight ψ). The
  rest stay constant, as pitzer.dat's own are.
- **Pairs with no source keep their 25 °C values,** and each is listed by name in §7. These are NiSO₄, ZnSO₄,
  (NH₄)₂SO₄, the acetates, most phosphates, NiCl₂, AgNO₃, Ba(OH)₂, Ca(OH)₂, FeCl₂, CoCl₂, Co(NO₃)₂, ZnCl₂, Zn(NO₃)₂,
  MnCl₂, AlCl₃, FeCl₃, Fe(NO₃)₃, Na₂S₂O₃ and Al₂(SO₄)₃. The calibrated pairs (Al–SO₄, Cu–HSO₄, the ammines) also
  stay as they are.

### 2c. Where the temperature comes in

Every temperature function enters through the excess's two layers (§2d): when a table is made, A_φ's change and each
parameter's change are fitted to u(T) and v(T) over 0 to 100 °C (`warm_fit`, `warm_terms`, species.cpp). `excess_of`
works out the excess at 25 °C with its slope and curve (one pass, three layers), and `warm` takes ln γ to the
mixture's temperature, `Mix::kelvin`. `mix_of` and `mix_from(table, amounts, kelvin)` take it (NO_EXCESS: none), and
so do `rate_activity(..., kelvin)` and the probe and the solve (§2d). A bare `activity()`, with no meta, reads 25 °C.

### 2d. The heat of dilution (the user, 2026-12-08: "Full stage")

Temperature-dependent ln γ requires an excess enthalpy, by Gibbs–Helmholtz. Without one, T1 fires: "transform settles a
cell to less entropy". The excess's temperature dependence is therefore taken to **second order about T0**, which keeps
H linear in T, so every closed-form temperature stays closed-form. The model is exactly consistent: S_ex = −∂G_ex/∂T.

**Quantities, each at T0:**
- ℓ_j = ∂lnγ_j/∂T and c_j = ∂²lnγ_j/∂T², for every particle and the solvent;
- Λ = w·F′ and Κ = w·F″ (by Euler, Λ = Σ n_i ℓ_i);
- L = −R T0² Λ and J = −2R T0 Λ − R T0² Κ;
- L̄_j = −R T0² ℓ_j and J̄_j = −2R T0 ℓ_j − R T0² c_j.

**The model:**
- ln γ_j(T) = ln γ_j(T0) + ℓ_j u(T) + c_j v(T), with u = T0²(1/T − 1/T0) + 2T0 ln(T/T0) and v = T0³(1/T − 1/T0) +
  T0² ln(T/T0);
- H_ex(T) = L + J(T − T0);
- S_ex(T) = −R Σ n_i ln γ_i(T) + H_ex(T)/T.

**Consequence.** ℓ, c, L and J depend on composition only. Wherever the composition is known first (the solve, the
probe), the order is: build the mixture, run the excess at T0 to get L and J, compute T in closed form, then apply u(T)
and v(T). At exactly T0, u = v = 0, so activities stay bit for bit and only the energy moves.

**The layers' coefficients (as built).** Taken as Taylor terms at 25 °C (P′, P″ from A1–A5), they put NaCl's ln γ
0.06 off pitzer.dat's own at 6 mol/kg and 100 °C. Fitted instead by least squares to u and v over 0 to 100 °C (every
5 °C; A_φ at Archer and Wang's rows), the worst is 0.012 (6 mol/kg at 0 °C), about 1 % in γ, Pitzer and Mayorga's
own uncertainty there. The model's form is the same (H straight in T, S = −∂G/∂T exactly); only which straight
line is chosen differs. The coefficients are the model's exact slope and curve at 25 °C.
- **A_φ.** Its rows' change from the 25 °C row, as a share of a_phi.
- **A parameter.** Its A1–A5 change at every 5 °C.
- **One fused pass in `excess_of`.** Value, P′ and P″ accumulators for B, dB/dI, C, θ and ψ, and A, A′ and A″ for
  Debye–Hückel. E-theta, which is non-linear in A, by central differences at A(1 ± h). Cost is about 1.3×.
- **Past the fits' range**, the temperature layers are evaluated with the solvent made up smoothly to an edge at I = 10
  (§2d, Risks), so that L stays bounded as a film dries.

**Sites** (the planner's survey, 2026-12-08):
- **`matter_sums`** folds L and J into formation and capacity, and also keeps `excess` and `excess_capacity`. From it
  follow: `thermal_state` (open, sealed, pressed, layers), `content_of(cell)`, `kept_thermal`, conduction's plain line,
  and the invariants' thermo.
- **`enthalpy_at`** becomes the exact inverse of `thermal_state`. **`energy_at`**'s sealed branch uses `matter_sums`.
- **`enthalpy_carried` and `content_of(amounts)`:** a parcel carries its own L(δn) + J(δn)(T − T0), which is exact for a
  proportional parcel. A solute moving alone carries none; its heat of dilution shows in the two cells' temperatures.
- **`entropy`** adds H_ex/T.
- **The AffinityProbe** is reordered: the mixture first, then L(ξ) and J(ξ), then T in closed form, then u and v. The
  constructor keeps L0 and J0 from `Thermal`.
- **The solve:** `detail::activities` takes {energy, formation, capacity}, computes T including L and J, and returns
  kelvin and the capacity, with the partial molar excess enthalpies for h̄ in θ = h̄/(RT²).
- **Approximations, documented:** closure's `content.add` sums two contents' excesses when sizing a part; the guide's
  hidden-heat estimates.
- **Born and NRTL** stay independent of temperature: entropic, with no L or J.

**Risks:** C + J > 0 must hold for every salt (a sweep test, I 1 to 60). Found: SP78's slopes taken as A3 (linear in
T) imply an excess heat capacity, −2RT0Λ, that no source gave; a hot KNO₃ brine at I 20 went to −14 kJ/K. A slope
alone is now carried as A1 = −P′ Tr² (its heat constant), and past the fits' range the layers take the solvent made up
smoothly to I = 10 (`WARM_MOST_IONIC_STRENGTH`; n_eff = (n⁸ + n_edge⁸)^⅛). A hard hold at I = 6 was tried first: it
is not a function of the amounts alone, and T1 fired on a film drying past it. The soft edge is homogeneous in the
amounts, so Gibbs–Duhem holds; every brine keeps at least 98 % of its own positive capacity. Speed: uncached `thermal_state` now runs an
excess pass, and the probe and solve cost about 1.3× (the pace floors). A_φ as the excess takes it is within 1.5 %
of Archer and Wang's from 0 to 100 °C.

### 2e. Order of commits

1. The ε polynomial, analytic A′ and A″, and the P′/P″ helpers, with tests against finite differences.
2. The excess's temperature layers, `warm`, and the range rule. Tests:
   - ℓ = ∂Λ/∂n by finite differences;
   - ℓ and c against finite differences in T of the full model;
   - NaCl's γ± from 0 to 100 °C;
   - 25 °C bit for bit.
3. `MatterSums`/`Thermal` folding, `enthalpy_at`, `energy_at`. Tests: a brine built at 60 °C reads 60 °C, and the
   capacity is C + J.
4. `entropy` + H_ex/T. Tests: ∂S/∂T = (C + J)/T, and dS/dξ = A/T at fixed E.
5. The probe reordered. Test: `at(ξ)`'s T equals `thermal_state` of the moved state.
6. The solve's API, h̄ and θ (T1 clears here).
7. `enthalpy_carried`: a parcel's own excess. Test: half a warm brine poured keeps both halves' temperature.
8. P3 recalibrations, records, docs.

## 3. Calibrations made again

Each was made with 25 °C activities at every temperature, or rested on what moved with them. Each is made again in the
new activities, at its own source's conditions (`docs/DATA_SOURCES.md` has each in full):

| What | Source, conditions | Was | Now |
|---|---|---|---|
| CuSO₄(aq)'s Hf, S°, Cp (so Cu²⁺'s) | its solubility in water, 0 to 100 °C | −835.99, −51.52, +211.81 | −843.165, −75.626, +15.09 (within 3 %, rms 1.9 %; Cu²⁺ 66.105, −95.726, −123.81: near NBS's ion) |
| copper(II) species whose heat is from Cu²⁺ (CuOH⁺, the ammines, Cu-EDTA, copper nitrate) | their measured heats and constants | from Cu²⁺'s old row | moved with Cu²⁺ (ΔH −7.175 kJ, ΔS −24.106, ΔCp −196.72): every reaction as measured |
| Cu(OH)₃⁻, Cu(OH)₄²⁻ (their heat the hydroxide's, nought in base) | MINTEQ's constants | — | S° −0.041 J/mol·K alone: their constants from Cu²⁺ kept |
| Al³⁺–SO₄²⁻ pair | alum's solubility, Seidell, 0 to 90 °C | 0.3445, 10.57, −0.0465 | 0.3014, 10.74, −0.03073, and a constant heat of its own, A1 −482.5 (β0), −3545 (β1): within 0.071 (25 °C values alone: 0.19) |
| alum's growth prefactor | Temmel et al., 1 to 5 % over, 25 °C | 2.359e-3 | 2.477e-3 (within 7 %) |
| phthalate's anchor (every phthalate species with it) | KHP's solubility, Hendrixson, 25 and 35 °C | −749.62 kJ, 89.23 | −751.99, 81.06 (both points to 4e-6) |
| persulfate–iodide's Ea and prefactor | Ahmed et al.'s apparent 51.39 kJ at I 0.215; Jette and King's k at 25 °C | 51.39, 1.09159e6 | 48.785, 381614 (2.6 kJ of the apparent Ea is the activities') |
| the cuprate's oxide growth | the copper cycle: half black in two minutes at 90 °C, all in five | 1.2e9 | 9e8 (0.62 at two minutes, 0.100 at one) |

Tests whose expectation predated a heat of dilution or γ(T), changed with their reason in place:
- neutralisation's closed form adds the solution's excess enthalpy, after less before (test_acidity);
- Arrhenius's ratio of a rate holds its activities at each temperature (test_solution_kinetics);
- CuSO₄'s freezing-point lowering at 0.01 mol/kg is held within 3 % (0.0276 K against 0.0270: A_φ at 0 °C is now
  Archer and Wang's);
- cobalt's CoCl₄²⁻ warmed 40 K: 1.35 times as much (0.50 to 0.69; the chloride's activity falls as the acid warms), a
  design bound, not a measurement.

### 3a. Where a solute's heat of dilution lands

As first built, a parcel carried its own excess (a solute moving alone none), so the heat of dilution showed in the
giver. In a column, CuSO₄ diffusing up from a dense layer warmed the layer it left; split halves of a layer stood 5 µK
apart, the lower lighter by a part in a billion, and the overturn rule merged them each step: the column never
resolved its gradient (4 layers after ten minutes, main's 15). A moved species now carries its partial molar excess
enthalpy in its giver (`enthalpy_carried(table, giver, amounts, T)`): what a parcel in proportion carries is the same
(Euler's sum), and a solute's heat of dilution shows where it is diluted. The column is main's again (15 layers).

### 3b. ψ past the fits' range (Stage 343, folded in: the user, 2026-12-09)

Stage 297's film (K⁺, SO₄²⁻, HSO₄⁻ drying to I 20) crystallized potassium sulfate on main only by the edge-held solve's
path: at main's own end state its saturation index is −1.05, ψ(HSO₄⁻, SO₄²⁻, K⁺), cubic in the molalities, having grown
without bound past its fitted range. With this stage's model none crystallized. ψ's terms at 25 °C are now taken with
the same soft edge as the temperature layers (I 10): the pass at the edge's share holds ψ alone in its value layer, the
other terms are added at the mixture's own molalities. The film's K₂SO₄ is then supersaturated all the way (+0.46 at I
4, +1.12 at 10, +2.27 at 20), its crystals an equilibrium's; Gibbs and Duhem hold at I 20 and 40 (test_mixed_electrolytes).

## 4. Phases

| Phase | What | State |
|---|---|---|
| P1 | A_φ(T) from Archer and Wang's table, the temperature passed in; tests against their values | done |
| P2 | the pairs', θ's and ψ's temperature terms (`data/solutions.json` `t`), fitted to u and v; tests against pitzer.dat | done |
| P2a | the heat of dilution: H_ex = L + J(T − T0) in the cell's energy, entropy and capacity; a parcel carries its giver's partial molar excess (§3a) | done |
| P3 | calibrations made again (§3); ψ past the range (§3b, Stage 343 folded in) | done |
| P4 | records: the corpus, sessions, golden records, pace, times, shares (§6); the studies' closed forms; docs | done |
| P5 | the user's look | waiting |

## 5. Tests

- `test_solution.cpp` (Stage 341):
  - Debye and Hückel's slope with temperature against Archer and Wang's;
  - u and v, and a change fitted to them;
  - each parameter's change with temperature against pitzer.dat's;
  - the excess's slope and curve in T as each species' share of its heat;
  - NaCl's mean activity coefficient from 0 to 100 °C against pitzer.dat's own;
  - a brine built at 60 °C reads 60 °C, its capacity C + J;
  - a part of a brine carries its share of the excess, both parts keeping their temperature;
  - a brine's entropy: dS/dT = (C + J)/T, and Gibbs's equation in its amounts;
  - a probe's affinity at an extent is the moved state's, at the temperature its energy holds;
  - every salt's brine keeps a positive heat capacity, to the range's edge and past it.
- `test_mixed_electrolytes.cpp`: ψ at its edge past the range; Gibbs and Duhem at ionic strengths 20 and 40; the
  acid salt's film supersaturated in potassium sulfate at I 4, 10 and 20 (§3b).
- Measured tests made to the new model, each at its source's conditions:
  - `test_ice.cpp`: sodium chloride's freezing points held to 2 % to 4 mol/kg (they were held to 4, 7 and 10 %);
  - `test_solution_kinetics.cpp`: persulfate–iodide's apparent Ea with γ's share;
  - `test_acidity.cpp`: the neutralisation's heat with the excess;
  - `test_displacement.cpp`, `test_complexes.cpp`, `test_alum.cpp`.
- Lab tests made to the model's numbers:
  - `test_calculator.cpp`: copper sulfate's solubility, 1.2318 mol/kg at 20 °C (19.7 g on the reference page);
  - `test_tables.cpp`: a boiled flask of copper sulfate drops a thousandth of its copper as the hydroxide. Cu²⁺'s
    heat, near NBS's, makes the hydroxide less soluble hot. The reading is held to 0.3 %, and its two ways equal.
- `chem_tool study` (solution_heat, neutralisation, precipitation): the closed forms take each state's excess
  (`enthalpy_at`). solution_heat is within 0.02 K again; it had been 1 K off.

## 6. Records

Approved by the user (2026-12-09, "Approve (Recommended)"): 30 experiments' golden records and the demo session
moved beyond their instruments' resolution; 42 experiments and the pressure session moved within it and were made
again. Every test was then made to the new numbers.

Report results (before → 341, against the truth):

| Experiment | Result | Truth | Before | 341 |
|---|---|---|---|---|
| calorimeter | heat of neutralisation, kJ/mol | −61.85 | −62.92 (+1.7 %) | −62.17 (+0.5 %) |
| solution_heat | anhydrous CuSO₄'s heat of solution, kJ/mol | −64.59 | −68.29 (+5.7 %) | −67.55 (+4.6 %) |
| freezing_point | the solution's freezing point, °C | −1.71 | −1.975 | −1.935 |
| boiling_point | the boiling point's rise, K | 0.96 | 0.978 | 0.969 |
| neutralisation | heat of neutralisation, kJ/mol | −62.0 | −61.71 (−0.5 %) | −61.04 (−1.5 %) |
| solution_heat | the pentahydrate's heat of solution, kJ/mol | +14.56 | +13.96 (−4.1 %) | +13.89 (−4.6 %) |
| iodine_clock | activation energy, kJ/mol | 50.6 | 50.64 | 50.10 |
| ammine | the salt collected | | 1.878 g (76.3 %) | 1.855 g (75.4 %) |

ksp, molar_volume, quota and separate move by less than 0.4 %.

The readings that moved the most, and why:

- **The salt-ice baths** (freezing_point, freezing_ideal, up to 1480 resolutions of the bath's ice): the bath reaches
  −26.3 °C, not −23.0. With water's activity right at its temperature, the model's known gap (no hydrohalite, so the
  anhydrous salt's own eutectic) shows whole. Sodium chloride's freezing points come to +0.7 % at 1 mol/kg, +1.0 % at
  2 and +1.4 % at 4 (they were +3.1, +5.7 and +8.7 %). §20's ice entry says so.
- **ksp** (61 resolutions of pH): pH drops 0.6 just past the end point, where 0.26 g in the burette swings it.
- **Sulfuric acid at 20 °C** (rate, dilution, calorimeter, precipitate, redox_titration, 9 to 16 resolutions of a
  speciation's grams): the split between HSO₄⁻ and SO₄²⁻ moves about 1 %. The activities are now taken at the room's
  20 °C, not 25 °C.
- **The demo session** (up to 300 resolutions of the flask's water): the flask keeps 3 g more water through stage 2,
  as the copper oxide dissolves sooner in warm acid.
- **quota** (82 resolutions of conductivity): boiling at 104 °C, its conductivity reads 70 % higher, at the edge of the
  model's range, with no measurement to hold it to (§7). It reads as before once cooled.
- **alum** (187 resolutions of the bath's water) and **ammine** (31 of the crucible's conductivity): the solubilities'
  calibrations made again (§3) move the liquors' amounts.
- **copper_cycle** (34 resolutions of pH) and **sulfate** (30 of conductivity): Cu²⁺'s heat near NBS's, and sulfate's
  activities with temperature.
- **solution_heat** has a further command: step 12 is met separately, so its record is made again rather than
  compared.

Pace floors made again (`data/pace.json`): alum's four parts from its new points, steps [13520, 4980, 4503, 7484]
(they were [13994, 4860, 4371, 7624]); antacid, its busiest 100x sample 93 → 117 steps; freezing_point 2815 → 3253
steps, as its colder bath melts more ice, the worst sample 80.6 → 53.0 lab seconds a CPU second (10x still within).
The yields' floors in `test_alum_lab.cpp` are held to the approved model's: alum's crystals 77 % of the foil's (80 %
before), and ammine's 74.8 % (75 %). Alum in water alone still saturates within 0.06 of Seidell's at every 10 °C.

**With Stage 342 merged** (signed off with 341 and landed first, both on 2026-12-09): alum's and ammine's golden
records moved beyond both stages' own records on the merged build. Each stage moved exactly these experiments with
the user's approval, so they were made again as the two moves together. Their reports are 341's alone: alum
6.990 g and 79.52 %, ammine 1.854 g and 75.36 % (75.37 % with 341 alone). Only the readings on the way move. quota,
yield, iodide_electrolysis, electroplating, crystal_violet, carbonate_curve and battery moved within their resolution
(`make remake`). Ammine's and quota's shares were measured again on the merged records.

Also made again: the settled corpus (`native/tests/data/corpus/settled.jsonl`, 1543 states, played with the new
model), the pace floors (`data/pace.json`), the person's times (`data/times.json`), and the shares
(`data/shares.json`) of the experiments whose golden records moved past a tenth of their gap.


## 7. Open

- **Pairs with no temperature source** (§2b).
- **Hydrohalite** (NaCl·2H₂O, stable below 0.1 °C): with no hydrohalite, ice and salt meet at −26 °C, not −21.1 °C.
  Water's activity is right now, so the gap shows whole in the salt-ice baths. Modelling it means a further solid and
  its data.
- **quota's boiling conductivity**: 70 % higher at 104 °C than before. This is at the range's edge and has no
  measurement to check it against.
- **Pitzer's parameters below 0 °C** are their 0–100 °C fit extended. Freezing points to 4 mol/kg agree within 1.4 %,
  but nothing colder has been checked.
