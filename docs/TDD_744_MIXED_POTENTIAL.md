# TDD 744: a metal in acid by its mixed potential

T-PUZ-5's second stage (A2; the inbox on the user's behalf, 2026-12-22, question 239 A: two general stages, no
fitting; request 260 A: iron's own exchange current the one calibrated number, provisional). Stage 731 (A1) carried a
weak acid's hydrogen ions to a metal; this stage gives iron and zinc in acid their rate from the couples on them.

## 1. Why

Stage 92 gave iron and zinc in acid a surface rate each, `k e^(-Ea/RT) m_H+`, calibrated to one corrosion study's blank
(Diki et al. 2021's aerated mild steel; Abdallah et al. 2026's zinc). Iron's was some nine times pure deaerated iron's
(McCafferty and Hackerman 1972: 0.5 A/m² in 1 M HCl), and nothing tied either to the electrochemistry the circuit
already holds (Stage 110, 139: each couple's exchange current and transfer coefficients on each material). A metal
dissolving in acid is a short-circuited cell on one surface: the metal's couple runs anodic, hydrogen's cathodic, at
the one potential where their currents are equal (Wagner and Traud 1938). Puzzle's iron puzzles (T-PUZ-4, T-PUZ-5) want
the measured pure iron.

## 2. The law

- `chem::couple_at` (`chem/circuit.hpp`): a couple's equilibrium potential (its half's affinity as a reduction over
  `n F`, an aqueous ion absent at a quantum, a gas as a bubble of itself alone) and its exchange current (its paths',
  `(m / molal)^order`, the `with` species). Taken out of `Simulation::conduct` unchanged (its floor of a micromole a
  kilogram on the ion's molality a parameter, the circuit's by default): every circuit test and digest as it was.
- `chem::mixed_potential`: a material alone in a cell, every couple on it at its own `e_eq` and `i0` (unlimited Butler
  and Volmer, `interface_current`); their sum rises in `E`, so `E*` lies between the lowest and highest `e_eq`:
  bisection to a nanovolt. The metal's own couple (its half holds the material's metal) gives the anodic current there.
  No floor on the ion's molality.
- `Kinetics::electrode` (`species.hpp`): a surface law may name an electrode material (reactions.json `"electrode":
  "iron"`, its metal the law's `in`; no prefactor, activation energy or driver's order beside it; an unknown id or
  another metal refused by `tables.cpp`; datagen emits it). `rate_surface.cpp`: the surface's step is then the metal
  couple's anodic current at `E*` over `n F |nu_metal|`, mol of reaction a m² a second, in the affinity's direction
  (forward the metal dissolving); nought where the affinity is, or where the couples run the other way. Transport in
  series as before (the driver H⁺, Stage 731's carrying), the K2 knob unchanged.
- Magnesium in acid stays transport's (Roald 1950; no hydrogen exchange current on magnesium read).

## 3. The data and the one calibrated number

`data/electrodes.json` (sources in `docs/DATA_SOURCES.md`, "Metals in acid by their mixed potential (Stage 744)"):

- half `iron`, `Fe+2(aq) + 2 e- -> Fe(s)`; material `iron` (Fe(s)):
  - its own couple: α_a 0.789 (McCafferty and Hackerman's anodic 75 mV a decade: 2.303 RT / (0.075 F)), α_c 0.5
    (design); path `calibrated`: **i0 1.52e-4 A/m² at 1 mol/kg Fe²⁺, order α_a/n = 0.3945**. The order makes the
    anodic branch independent of the iron(II) trace (`i0 e^(-α_a f e_eq)` cancels; Bockris, Drazic and Despic 1961:
    iron's dissolution does not go with Fe²⁺), so the calibration does not depend on the trace chosen, and a fresh
    acid's single quantum gives the same rate (0.501 at 1e-9 mol/kg as at 1e-4).
  - hydrogen: Kuznetsov and Iofa 1947 (Kita and Kurisu 1973's appendix), Fe in 1 N HCl, 2.51e-2 A/m², 125 mV (α_c
    0.473), first order in H⁺ (design).
- material `zinc`: a hydrogen couple added, Trasatti's 3.2e-7 A/m² (McCafferty 2010, Table 7.3), 118 mV (α_c 0.50,
  Frumkin et al. 1952), first order (design). Its own couple (Parsons) unchanged. A zinc electrode in a circuit now
  carries it too (a few 1e-8 A/m² in neutral zinc sulfate: circuit digests may move).
- Calibration: pure iron in deaerated 1 M HCl (1.021 mol/kg), 25 C, iron(II) a trace of 1e-4 mol/kg, to 0.5 A/m².
  The model gives 0.5009 (+0.2 %). Against Kaesche and Hackerman 1958's i0 for iron in 1 M HCl, 4e-4 to 1e-3 A/m²: the
  calibrated 1.52e-4 at 1 mol/kg is 2.6 times below the band's foot (4.0e-6 at the 1e-4 trace). Below it either way:
  with Kuznetsov and Iofa's fast hydrogen, an iron couple in the band corrodes faster than McCafferty measured.

## 4. Tests (`native/tests/test_mixed_potential.cpp`, chem_tests), every number they print

- `measured: iron dissolves in 1 M hydrochloric acid at McCafferty and Hackerman's 0.5 A/m2 ... (Stage 744)`:
  0.50085 A/m² (gate: 2 %); mixed potential −0.1665 V SHE against McCafferty's −0.51 V SCE (−0.269 V SHE), a reading;
  i0 1.52e-4 at 1 mol/kg, 4.016e-6 at the trace; at 1e-9 mol/kg iron(II) 0.50085 (gate: 1 %); at 45 C 0.3603 A/m², an
  apparent activation energy of −13.0 kJ/mol (the couples' i0 have none: reported).
- `measured: iron in 3, 4.8 and 6 M hydrochloric acid, held out ... (Stage 744)`, not fitted:

| HCl | mol/kg | Model A/m² | McCafferty A/m² | Ratio | Model V SHE | McCafferty V SHE |
|---|---|---|---|---|---|---|
| 1 M | 1.0208 | 0.5009 | 0.5 | 1.00 | −0.1665 | −0.269 |
| 3 M | 3.1908 | 1.606 | 2.3 | 0.70 | −0.1249 | −0.259 |
| 4.8 M | 5.3116 | 2.814 | 9 | 0.31 | −0.0981 | −0.229 |
| 6 M | 6.8265 | 3.775 | 20 | 0.19 | −0.0814 | −0.209 |

  Gates: the rise monotonic, within a factor of 3 at 3 M; at 4.8 and 6 M the model misses (3.2 and 5.3 times short):
  held as doctest `WARN`s, not tuned. The model's potential lies 0.10 to 0.13 V above McCafferty's throughout.
- `measured: zinc in 0.1 and 1 M hydrochloric acid by its mixed potential, nothing calibrated ... (Stage 744)`: 0.0252
  A/m² in 0.1 M at −0.7629 V SHE; 0.1604 in 1 M at −0.6783 V (iron there 0.5009); at 1e-9 mol/kg zinc(II), 0.0380 in
  1 M. Gates: positive, rising with the acid, below commercial zinc's 3.6 A/m² floor.
- `a metal's mixed potential: ... (Stage 744)`: the surface step nought at an affinity of nought, and nought where the
  affinity runs backward while the couples say dissolve; along the reaction's path in 1 M HCl (two H⁺ for each Fe²⁺)
  0.4907, 0.4438, 0.3500, 0.2076, 0.0576 A/m² at 1e-4, 0.05, 0.15, 0.3, 0.45 mol/kg dissolved: falling.
- `iron and zinc dissolve in hydrochloric acid at their mixed potentials ... (Stage 92; Stage 744)`
  (`test_displacement.cpp`, Stage 92's calibrated-rate test rewritten): the surface step exactly the metal's current over
  `n F`, transport in series, faster in 1 M than in 0.1 M. Magnesium's and the displacements' tests unchanged.
- The refactor: every circuit test (Stages 110, 139, 140, 151, 155, 420, 478) unchanged before the data moved.

## 5. The zinc finding

With nothing calibrated, pure zinc dissolves at 0.025 A/m² in 0.1 M and 0.16 in 1 M HCl: far below commercial zinc in
0.1 M (3.6, Saleh and Khalil 2014, to 65 A/m², Rajappa and Venkatesha 2003), as pure zinc is known to be (hydrogen
forms slowly on it: Trasatti's 3.2e-11 A/cm², five orders below iron's). But Stage 92's own source, Abdallah et al.
2026's 99.99 % zinc in 1 M HCl, measured 12.72 mm/year (8.5 A/m²), 53 times the model, and Kamel et al. 2025 near it:
"99.99 %" zinc in a corrosion study is not hydrogen-slow pure zinc, or its surface (oxide, roughness, impurities at
grain boundaries) carries hydrogen far faster than Trasatti's clean zinc. So zinc in acid is now slower than iron
(0.16 against 0.50 A/m² in 1 M), where Stage 92 had it about twice as fast. Zinc's own couple also goes with its ion's
trace (Parsons' order 0.5 against α_a/n 0.25): 0.038 at a fresh acid's nanomole against 0.160 at 1e-4. For the inbox:
whether zinc wants a measured hydrogen path for commercial zinc (as copper's two paths, Stage 139).

## 6. The lab tests

`make check LTC="*activity*,*hydrogen*,*copper_cycle*,*converge*,*knobs_rates*,*guided*,*copy*"`: 83 cases, 79 pass.

- `experiment activity_series` (strict, as a person, free; Stage 92): each waits too long on step 4 ("Which fizz?"):
  zinc in tube 2 never reaches its 5e-5 g in solution. Three granules (0.5 g, some 1.2 cm²) at the in-game rate
  (0.038 A/m², the zinc(II) a quantum) need some nine hours for it; the iron filings (some 11 cm² at 0.5 A/m²) some five
  minutes. The tutorial's and the bench's text ("zinc fizzes slowly, iron more slowly still") now contradict the model:
  the tutorial wants the inbox's decision (§5).
- `experiment copper_cycle: followed with its own gestures, strict` (Stage 92): 0.0136 g of copper ion left in the
  flask (gate 0.005). The cycle holds no zinc and no iron (magnesium and sulfuric acid): not this stage's law; likely
  Stage 731's (sulfuric acid's hydrogen sulfate carries its hydrogen ions to the magnesium), unverified on its base.
- Every other case passes (hydrogen_volume, converge, knobs_rates, guided, copy). Records and goldens are judged later.

## 7. Phases

| Phase | What | State |
|---|---|---|
| 744.1 | `couple_at` out of `conduct`, unchanged (circuit tests green) | Done |
| 744.2 | `Kinetics::electrode`, the tables' reader, datagen; `mixed_potential`; the surface law | Done |
| 744.3 | The iron material and the hydrogen couples; the calibration; the kernel tests | Done |
| 744.4 | The lab tests run; what moves listed (records judged after) | Done (§6) |
| 744.5 | Every golden on the runners; the moved records made again, their readings listed | |
| 744.6 | ASan, the commit gate; the sign-off | |
