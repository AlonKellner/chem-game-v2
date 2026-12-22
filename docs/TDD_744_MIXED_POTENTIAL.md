# TDD 744: a metal in acid by its mixed potential

T-PUZ-5's second stage (A2; the inbox on the user's behalf, 2026-12-22, question 239 A: two general stages, no
fitting; request 260 A: iron's own exchange current the one calibrated number, provisional; q283 A: one a metal, zinc's hydrogen, temperature and chloride). Stage 731 (A1) carried a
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

## 3. The data: one calibrated number a metal (q283 A)

`data/electrodes.json` (sources in `docs/DATA_SOURCES.md`, "Metals in acid by their mixed potential (Stage 744)",
with the sources' own words):

- half `iron`, `Fe+2(aq) + 2 e- -> Fe(s)`; material `iron` (Fe(s)):
  - its own couple: α_a 0.789 (McCafferty and Hackerman's anodic 75 mV a decade), α_c 0.5 (design); path
    `calibrated`: **i0 1.48e-4 A/m² at 1 mol/kg Fe²⁺ and 1 mol/kg Cl⁻**; order α_a/n = 0.3945 in Fe²⁺ (the anodic
    branch then independent of the iron(II) trace; Nesic et al. 1996: "no dependence of the iron dissolution rate on
    Fe2+ concentration was found"); first order in chloride (`with` Cl⁻; Kuo and Nobe 1978, J. Electrochem. Soc. 125,
    853, abstract: "first-order dependence on both H+ and Cl−" in highly acidic concentrated chloride); ΔH‡ 40 kJ/mol
    (Nesic, Postlethwaite and Olsen 1996, Corrosion 52, 280).
  - hydrogen: Kuznetsov and Iofa 1947 (Kita and Kurisu 1973's appendix), 2.51e-2 A/m², 125 mV (α_c 0.473), first order
    in H⁺ (design), ΔH‡ 30 kJ/mol (Nesic et al. 1996).
- material `zinc`: a hydrogen couple, path `calibrated`: **i0 7.26e-4 A/m² at 1 mol/kg H⁺**, so 99.99 % zinc in 1 M HCl at
  294 K corrodes at Abdallah et al. 2026's 8.49 A/m² (the source Stage 92 used; at its own temperature, 21 C), 118 mV
  (α_c 0.50, Frumkin et al. 1952), first order (design). Some 2300 times Trasatti's clean zinc. Its own couple (Parsons)
  unchanged. A zinc electrode in a circuit carries it too.
- **Activation enthalpy** (`dh_kj` on a path; `CouplePath::activation`; read by `tables.cpp`, emitted by datagen):
  `i0(T) = i0(25 C) e^(-ΔH/R (1/T - 1/T0))` in `couple_at`, so in the circuit as in the surface law. Given only where
  read: iron's two couples. None read for zinc's couples (two searches; Abdallah's 16.48 kJ/mol is the overall rate's,
  a gate only), copper's or graphite's: nought, as before. So no existing circuit's couple moves with temperature.
- Iron's calibration: pure iron in deaerated 1 M HCl (1.021 mol/kg), 25 C, iron(II) a trace of 1e-4 mol/kg, to 0.5
  A/m²: the model 0.4997. Against Kaesche and Hackerman 1958 (4e-4 to 1e-3 A/m², 1 M HCl): 1.48e-4 at 1 mol/kg, 2.7
  times below the band's foot (4.0e-6 in the acid at the trace).

## 4. Tests (`native/tests/test_mixed_potential.cpp`, chem_tests), every number they print

- `measured: iron dissolves in 1 M hydrochloric acid at McCafferty and Hackerman's 0.5 A/m2 ... (Stage 744)`: 0.49975
  A/m² (gate 2 %) at −0.1664 V SHE (McCafferty −0.269, a reading); i0 3.99e-6 in the acid; at 1e-9 mol/kg iron(II)
  0.49971 (gate 1 %); at 45 C 0.8464 A/m², **Ea 20.8 kJ/mol** against Diki et al.'s 92.23 (mild steel, aerated): gate
  positive and under three times it; the factor-of-three floor a `WARN` (missed).
- `measured: iron in 3, 4.8 and 6 M hydrochloric acid, held out ... (Stage 744)`, not fitted, every point gated within a
  factor of three and the rise monotonic:

| HCl | mol/kg | Model A/m² | McCafferty A/m² | Ratio | Model V SHE | McCafferty V SHE |
|---|---|---|---|---|---|---|
| 1 M | 1.0208 | 0.4997 | 0.5 | 1.00 | −0.1664 | −0.269 |
| 3 M | 3.1908 | 2.458 | 2.3 | 1.07 | −0.1479 | −0.259 |
| 4.8 M | 5.3116 | 5.214 | 9 | 0.58 | −0.1316 | −0.229 |
| 6 M | 6.8265 | 7.683 | 20 | 0.38 | −0.1200 | −0.209 |

  (Before chloride's order: 1.61, 2.81, 3.78 at 3, 4.8, 6 M: ratios 0.70, 0.31, 0.19.)
- `measured: zinc dissolves in 1 M hydrochloric acid at Abdallah et al.'s 8.5 A/m2 ... (Stage 744)`: 8.4841 A/m² at
  294 K (Abdallah 8.4860; gate 2 %) at −0.4785 V SHE; held out, 0.1 M HCl at 294 K 1.338 A/m² (−0.5622 V) against
  commercial zinc's 3.6 to 65 (a `WARN` below the band, under 65 gated); 1.205 at 25 C; at 1e-9 mol/kg zinc(II) 2.012
  in 1 M; at 41 C 5.169 A/m², **Ea −19.0 kJ/mol** against Abdallah's 16.48 (a `WARN`: zinc's couples have no ΔH‡ read).
- `a metal's mixed potential: ... (Stage 744)`: nought at an affinity of nought and where the affinity runs backward;
  along the reaction's path in 1 M HCl (chloride 1 mol/kg) 0.4858, 0.4394, 0.3466, 0.2055, 0.0570 A/m² at 1e-4, 0.05,
  0.15, 0.3, 0.45 mol/kg dissolved: falling.
- `iron and zinc dissolve in hydrochloric acid at their mixed potentials ... (Stage 92; Stage 744)` (`test_displacement.cpp`):
  the surface step exactly the metal's current over `n F`, transport in series, faster in 1 M than 0.1 M.
- Electrochemistry (Stages 110, 139, 140, 151, 155, 420, 478, 673, Daniell) with Stages 92, 731, 744: 44 cases pass.
  What moves in a circuit: only a zinc electrode, by hydrogen's couple on zinc (calibrated, no ΔH‡); no existing couple
  gained an activation enthalpy.

## 5. What still misses (declared: data/simplifications.json, `metals_in_acid_mixed_potential`; never tuned)

- Iron's rise past 3 M too shallow (0.58 and 0.38 of McCafferty's at 4.8 and 6 M): hydrogen's exchange current by
  molality, not activity, and Kuo and Nobe's first order in H⁺ on iron's own couple not taken (a path has one `with`).
- Iron's potential 0.09 to 0.10 V above McCafferty's throughout.
- Iron's apparent activation energy 20.8 kJ/mol against 92 measured on aerated mild steel (pure iron's not read).
- Zinc in 0.1 M HCl 1.3 A/m², under commercial zinc's 3.6 to 65; zinc slower warm (−19 kJ/mol) where Abdallah measured
  +16.5: no ΔH‡ read for zinc's couples.
- Zinc's own couple goes with its ion's trace (Parsons' order 0.5 against α_a/n 0.25): 2.0 A/m² at a fresh acid's
  nanomole against 8.5 at 1e-4 mol/kg.

## 6. The lab tests

After the mends and the merge of Stage 731's 8c0b1ddff: `make check LTC="*activity*,*hydrogen*,*copper_cycle*,*converge*,
*knobs_rates*,*guided*,*copy*,*galvan*,*Daniell*,*electro*"`: 102 cases, all pass. The activity series (strict): by the
time tube 3's iron reaches 5.05e-5 g in solution, tube 2's zinc has 1.33e-4 g; its tutorial now says zinc and iron
both fizz slowly, zinc the faster (`data/tutorials/activity_series.json`; the explain texts in `data/reactions.json`
and the bench's note follow). copper_cycle recovers 99.8 % (its earlier failure was Stage 731's, fixed there).
(Before the mends, 79 of 83: activity_series waited on zinc, three times; copper_cycle as above.)

**The tutorial, not the chemistry** (request 311, the user's B, 2026-12-22). Its "Which fizz?" step waited for every
metal's first 0.05 mg in solution, iron's now the last: some 6 min after the metals went in (was 2.5, zinc's), the
experiment 11 min (was 7) and its pace's instructions 1.51 of the record's (four samples more; each sample as Stage
731's build, 1.04). Filings of some 8 cm² at McCafferty's pure iron's 0.5 A/m² take that long; real filings (steel)
fizz sooner (the declared Ea miss). So the step goes on once the magnesium is gone and the zinc fizzes, and says iron
fizzes too, more slowly still, left to watch as one goes on. Then the strict run: 9,586 steps to that step (main's
9,095: zinc's fizz is noticed a little later); the most a reading moves against main 3.6 of its resolution (tube 1
0.36 C cooler at the step), 1007 readings within it or near; the experiment about 8 min (the longer words read);
its pace within its record's steps exactly and within Wall's owed instructions (1.17 of the record's in all, 1.37 the
dearest at 100x; Stage 731's build 1.16 and 1.36). A faster mixed-potential solve (Newton's step in the bracket) was
measured on the dearest window, gained nothing and was not kept.

## 7. Phases

| Phase | What | State |
|---|---|---|
| 744.1 | `couple_at` out of `conduct`, unchanged (circuit tests green) | Done |
| 744.2 | `Kinetics::electrode`, the tables' reader, datagen; `mixed_potential`; the surface law | Done |
| 744.3 | The iron material and the hydrogen couples; the calibration; the kernel tests | Done |
| 744.3b | q283 A: zinc's one number (Abdallah), activation enthalpies, chloride's order; misses declared | Done |
| 744.4 | The lab tests run; what moves listed (records judged after) | Done (§6) |
| 744.5 | Every golden on the runners; the moved records made again, their readings listed | Done: activity_series (§6); 731's copper_cycle, demo, quota as 731's |
| 744.5b | The tutorial goes on at zinc's fizz (request 311, B); its record, time and pace again | Done (§6) |
| 744.6 | The sign-off: the inbox's, on the user's behalf (request 323, after the user's B on 311); ASan after Stage 761 lands, then the land | Signed |
