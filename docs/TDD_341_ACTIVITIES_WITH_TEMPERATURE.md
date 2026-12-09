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

## 3. Calibrations to make again

Each is to be made again in the new activities, at its own source's temperatures:
- CuSO₄(aq)'s Hf, S° and Cp, against its solubility from 0 to 100 °C;
- the alum and KHSO₄/K₂SO₄ solids from Stages 130 and 297;
- anything else whose test is held at a temperature other than 25 °C.

The list is to be filled in as the tests show them.

## 4. Phases

| Phase | What | State |
|---|---|---|
| P1 | A_φ(T) and ε_r(T), the temperature passed in; tests against Archer and Wang | planned |
| P2 | the pairs' and mixing terms' temperature functions (data/solutions.json `t`), tests at the sources' conditions | planned |
| P3 | calibrations made again (§3) | planned |
| P4 | records (sessions, golden, pace, corpus), docs | planned |

## 5. Tests

To come.

## 6. Records

To come.

## 7. Open

- **Pairs with no temperature source** (§2b).
