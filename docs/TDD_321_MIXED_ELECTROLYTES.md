# TDD 321: Mixed electrolytes (Stage 321)

GAME_SPEC §10 (the activity model), "Mixed electrolytes". Stage 297's Open item ("Potassium sulfate in strong acid":
+0.30 at D'Ans's point, no mixing terms), which the user chose next on 2026-12-08 ("yes, take option 1 after 297
lands"). The sources and their reading are in `docs/DATA_SOURCES.md`, "Mixed electrolytes (Stage 321)".

**A behaviour change**: every solution of more than one salt has new activity coefficients. Several calibrations
made in the model's own activities without the mixing terms were made again (§3). Where a digest moves, the
record's readings judge it; readings beyond their resolution are listed in §6 for the user's approval.

## 1. What was wrong

Pitzer's model as the game held it had each pair of ions of opposite sign (β0, β1, β2, Cφ) and nothing for two ions
of one sign. That is exact for one salt in water. In a mixture of salts, ions of one sign meet:

- H⁺ and K⁺ (or Na⁺) in an acid with its salt: potassium sulfate in sulfuric acid read +0.30 at D'Ans's K₂SO₄ +
  K₃H(SO₄)₂ point, crystallizing early (TDD 297 §6);
- HSO₄⁻ and SO₄²⁻ in sulfuric acid itself, and every sulfate in it;
- Cl⁻ and SO₄²⁻, Na⁺ and Ca²⁺, Mg²⁺ and the rest, in the hard waters and the precipitations.

## 2. The design

### 2a. The terms

The excess Gibbs energy gains, for each pair of ions i, j of one sign,

  m_i m_j (2 Φ_ij + Σ_k m_k ψ_ijk),  Φ_ij = θ_ij + Eθ_ij(I),

k over the ions of the other sign. Each ion's ln γ is the derivative; the solvent's is formed from the same function
(as every term since Stage 19), so Gibbs–Duhem holds by construction (a test holds it in a mixture of seven ions).

- **θ and ψ** are data (`solutions.json`'s `mixing`): PHREEQC v3's `pitzer.dat`, its 25 °C values, every entry whose
  ions the game has (21 θ, 49 ψ). The pairs and the bisulfate constant are `pitzer.dat`'s already (Stage 63), and θ and
  ψ are fitted with them, so one set is taken whole.
- **E-θ** follows from A_phi and the ionic strength alone (Pitzer 1991, App. B, Harvie's Chebyshev fit of J). It is
  applied, as PHREEQC applies it, to every two charges of one sign that differ, whether a θ is listed or not.
  - It is summed by charge: the ions of one charge are a class, and Eθ depends only on the two classes' charges.
    The classes are formed from the ions present (a molality above nought), so a random table's charges, any number,
    are summed alike (the sweeps' tables carry charges past 8).
- `species.cpp` refuses a θ not of two different ions of one sign, a ψ not of those and one of the other sign, and a
  value not finite.
- The subset solve (Stage 64) stays bit for bit with the whole: with mixing, its molalities are filled over the whole
  table, and the classes take only ions present.

### 2b. What the terms do

Each against its source (`native/tests/test_mixed_electrolytes.cpp`):

| Mixture | Source | Without the terms | With them |
|---|---|---|---|
| HCl–NaCl half and half, I 0.2 to 3 | Harned's rule (Lietzke and Stoughton, Table IV) | — | ln γ moves within 0.008 |
| NaCl saturating HCl to 6 mol/kg | Ingham 1928 | — | within 0.02 |
| KCl saturating HCl to 7 mol/kg | Linke p. 116 | — | within 0.07 (−0.06 at 2.8 mol/kg) |
| NaCl with Na₂SO₄ | Chrétien 1929 | — | +0.002, −0.002 |
| K₂SO₄ in H₂SO₄ | Babajewa (30 °C), D'Ans (25 °C) | +0.30 at D'Ans's | within 0.1; −0.03 at D'Ans's |
| CuSO₄·5H₂O in H₂SO₄ | Bell and Taber, Foote | (§3) | within 0.11 |

- **Sulfuric acid itself** (Staples 1981): its mean activity coefficient reads 2.5 to 3.2 % under to 3 mol/kg and
  4.1 % under at 5. The bisulfate and sulfate mix unsymmetrically (E-θ). Its osmotic coefficient is still within 2 %.
  - A θ(HSO₄⁻, SO₄²⁻) of 0.105 with a ψ(H⁺, HSO₄⁻, SO₄²⁻) of −0.0125, fitted to Staples, takes γ back within 1.4 %.
  - But `pitzer.dat`'s ψ for potassium and copper with the two were fitted to its acid as it is. With the fitted
    terms, K₂SO₄ and CuSO₄ in the acid moved 0.1 to 0.2 off their solubilities, so the set is kept whole.
  - The Stage 19 test's γ bound is 3.5 % (4.5 % at 5 mol/kg).

### 2c. The solve's rest (`equilibrium.cpp`)

- The corpus's cells had come to rest by two full rounds no better than the best (Stage 158). A round that took
  part of its step reset that count.
- With the mixing terms, rounds at the numbers' floor (a fifth of a quantum) alternate part and whole steps, and
  never rest. An example is a carbonated water cell of `prepare`: it is at rest by its third round, then runs 64.
- A part round no better than the best now counts as no progress too. The corpus's unsolved open cells went from 16
  to 11, and none gained less entropy than the settling.

## 3. Calibrations made again

Calibrations in the model's own activities, made without the mixing terms, move with them. Each is made again at
its own source's conditions, by the same test that held it:

| What | Source | Was | Now |
|---|---|---|---|
| Al³⁺–SO₄²⁻ pair (alum's solubility) | Seidell 1919, 0 to 90 °C | β0 0.2949, β1 9.631, Cφ −0.0452 (read −0.10 to −0.58) | 0.3445, 10.57, −0.0465 (within 0.07; Gauss–Newton) |
| Cu²⁺–HSO₄⁻ β0 | Linke p. 970 (Bell and Taber, Foote), to 6.25 mol/kg acid | 0.815 (Holler and Peffer's one ratio) | 0.60 |
| KHSO₄(s) S° | D'Ans's Ky + KHSO₄ point | 148.07 | 153.10 |
| FeSCN²⁺ and Fe(SCN)₂⁺ (log K at nought); FeSCN²⁺–NO₃⁻ β0 | Below, Connick and Coppel; Lister and Rivington | 2.891, 4.592; 0.587 (read 60.6 and 29.0 against 146 and 123) | 3.113, 5.084; 0.118 |
| Eriochrome Black T: the S° of HIn²⁻, H₂In⁻, MgIn⁻, CaIn⁻ | Lindstrom 1959 at 0.1 | read 11.31, 6.87, 7.01, 4.98 against 11.50, 6.91, 7.26, 5.23 | +3.655, +4.393, +4.745, +4.743 J/(mol K) |
| Majima's oxide rate in free H⁺ | half order in the acid, 0.2 to 0.8 M | 0.5049, 70.251 kJ, 1.7211e8 | 0.5018, 70.225 kJ, 1.6902e8 |
| Nicol's malachite rate in free H⁺ | order 0.65, 0.1 to 0.2 M, 25 to 45 °C | 0.6822, 55.408 kJ, 5.2755e7 | 0.6792, 55.369 kJ, 5.149e7 |
| Persulfate–iodide prefactor | Jette and King, 0.125 L/mol/min | 1.07086e6 (read 2.044e-3 against 2.083e-3 /s) | 1.09159e6 |
| Copper oxide from base (Cu(OH)₄²⁻) | the class's copper cycle: half black in two minutes | 1.35e9 (read 0.96 at two minutes) | 1.2e9 (0.62) |

## 4. Phases

| Phase | What | Tests |
|-------|------|-------|
| 1 | The terms: data, datagen, the kernel's excess function, E-θ | `measured: the unsymmetrical mixing's J is Harvie's ... (Stage 321)`, Gibbs–Duhem `(Stage 321)` |
| 2 | Held to mixtures: Harned's rule, NaCl and KCl in HCl, NaCl with Na₂SO₄, K₂SO₄ and CuSO₄ in H₂SO₄ | `native/tests/test_mixed_electrolytes.cpp` |
| 3 | Calibrations made again (§3) | their own tests |
| 4 | The records | sessions, `verify_golden.*`, pace |

## 5. Tests that changed

- `solution: the data oracle: copper sulfate and the acid as electrolytes (Stage 19)`: Staples's γ within 3.5 % (4.5 % at
  5 mol/kg), §2b. The Stage 19 common-ion test no longer holds Holler and Peffer's one ratio (§3).
- `measured: in sulfuric acid at 25 C potassium sulfate saturates at D'Ans's ...`: K₂SO₄ at its point within 0.1
  (was 0.35, to hold the +0.30).
- `a solution dried out: the film alum's liquor ...`: it starts dilute and crystallizes potassium sulfate on its way to
  the range's edge (ψ extrapolated at an ionic strength of 20 keeps KHSO₄ at −2.9 there, Open).
- `invariants: P1 ... a film at the activity model's edge`: the film's acid goes wholly to bisulfate (ψ raises ln γ_H
  some 16), so it no longer requires free acid.
- The Stage 162 test's sealed flask has its air (§7).
- `acidity`: its difference counted in integer quanta.
- `phase: a drain with a rate ...`: the copper counted as the hydroxide too (the drained water's evaporating leaves
  4.5e-10 mol of it below).
- `measured: copper's hydroxo complexes are MINTEQ's ...`: its readings at two minutes, as §3.
- `lab: a pipette draws to its mark ...`: a second for its last drop to land before the water is summed.
- `debug: each reaction says why ...`: the oxide's free hydrogen ions 1.25 mol/kg (1.23).
- The complexes' table: FeSCN²⁺ and Fe(SCN)₂⁺ at their new constants. `sources`: the dye's formula unit carries
  H₂In⁻'s new S° (436.226).
- `equilibrium` on the corpus (§6): its floors set by the sample harvested again.

## 6. Records

Checked on GitHub's runners (`make verify-check`, run 48130437971) and here (`make sessions`). Readings moved beyond
their resolution; **the user approved re-recording all of them on 2026-12-08** ("Approve all"): `make sessions
APPROVED=1`, `make verify-record APPROVED=1` (this Mac), the corpus and its floors, the demo's distillate check
lowered to 24 g.

- **Sessions** (`bench/sessions`, re-made):
  - pressure: within resolution (153 readings moved, the most by 3.6e-5 of one).
  - **demo: beyond.** Stage 2's oxide dissolves more slowly: Majima's rate goes by the free hydrogen ions, and the
    mixing terms lower them in the copper-laden acid. It finishes 225 s later (13,868 against 13,643 s), and 1.9 g more
    water boils off before the condenser.
    - The distillate is 24.86 g against 26.78 g. Its check, "over 25 g" in `demo_record` and `tutorial`, is now 24 g
      (approved), as Stage 63 lowered it.
    - The crop is 9.51 g of pentahydrate against 10.06 g: copper sulfate is more soluble in its acid (Cu²⁺–HSO₄⁻,
      §3).
    - The concentrate at 106 °C reads pH 0.84 against 0.27, and 107 against 294 mS/cm. Its acid holds more as
      bisulfate.
- **Golden records** (`bench/verify`): of 77, 38 moved beyond their resolution and 39 within it. None fails its own
  checks.
  - **Sulfuric acid's split.** The stock acids hold some 2.6 % less bisulfate (E-θ between the bisulfate and the
    sulfate), and conduct 1.5 % more: dilution, precipitate, calorimeter, neutralisation, fizz, rate, molar_volume,
    electroplating, rates. Up to 57 resolutions, at 0.01 g.
  - **pH in salt solutions**, 0.01 to 0.1:
    - copper sulfate's solutions: solution_heat 4.48 → 4.54, galvanic_cell, battery, activity_series, seed,
      standard, separate, siphon, oil_and_water, divider;
    - iron(III) in lechatelier: 1.28 → 1.36;
    - solubility's: 3.95 → 4.06;
    - salts_ph, freezing_point, boiling_point, yield, flames, sulfate, iodine_clock, iodide_electrolysis.
  - **What follows in the plays**:
    - quota's crop starts to crystallize at 37 °C, not 58 °C (copper sulfate more soluble in its acid);
    - alum's ice bath melts 4.9 g less;
    - the ammine's washes leave 2 to 2.5 g less ethanol;
    - copper_cycle's beakers hold 0.7 g more water.
  - **Titrations' volumes** come from the plays' timing: a pour is cut off by the next gesture. In carbonate_curve,
    E-θ in the sodium carbonate shifts its step timing, and "55 mL" into the burette becomes 52.5 g where it was
    59.4 g. The same holds for redox_titration (+6 g), buffer, antacid, ksp and hardness.
- **The settlings' corpus**, harvested again with the mixing terms (`tools/corpus.py --to ammine=21`, this Mac):
  1538 lines from 68 experiments, 1407 open. `equilibrium.3`'s floors are set by it: 11 not solved (main's sample
  through the new model: 9), 907 within 2 quanta (65.0 % against 64.5 %).
- **Main's new experiments** (Stage 302's combustion_ideal, freezing_ideal, thermometer_ideal, merged after the
  approval): freezing_ideal's bath pH moved beyond resolution (5.2030 → 5.2321 at the end, 2.9 of its resolution; the
  salt bath's dissolved carbonate under the mixing terms, the same cause as the 38), recorded again on the branch and
  put to the user with the sign-off; the other two the same.
- **The pace floors** (`data/pace.json`): alum's four parts recorded again by `make pace-parts` after its points
  moved (all steps 8964, 6136, 7121, 11283 → 7768, 4324, 5220, 9899: fewer), and precipitate's record from three
  surveys (`check_pace.py --record`, the slowest CPU): its most steps in one sample 83 → 135, at the sample after
  "Flame off", where copper hydroxide comes back out of the cuprate as it cools (the mixing terms make the hot
  cuprate more soluble, so more of it re-precipitates); its speed still 81.8x, all its steps 3182 → 3298 (+4 %).
  `--record` writes only the surveyed experiments: the rest of the file was kept as it was.

## 7. Open

- **Temperature terms.** θ and ψ are taken at 25 °C, as every pair is (their A1 to A4 left out).
- **The acid salts at the edge.** ψ extrapolates past the model's range: a film of potassium hydrogen sulfate at an
  ionic strength of 20 reads KHSO₄ at −2.9 (the acid's hydrogen ion's ln γ raised some 16 by ψ). The film test now
  starts dilute and crystallizes on its way to the edge.
- **The solve treats a cell as open at room pressure.** A sealed cell's answer at the edge can lose some 1e-7 J/K
  against the cell's own (its temperature 387.5525 against 387.5600 K). The step never solves a sealed cell; the
  Stage 162 test's flask now has its air.
