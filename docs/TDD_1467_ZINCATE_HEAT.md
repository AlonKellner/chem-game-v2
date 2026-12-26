# Stage 1467: the zinc hydroxo ions' heats measured, by Reichle, McCurdy and Hepler's rows

Found by Critic (2026-12-25, the review ledger's C-3); the design agreed with Chem. Re-scoped the same day: the stage's
first form declared a convention for the two heats, and it is withdrawn for a measurement (§3).

## 1. What was seen

Zinc hydroxide redissolving in excess base, the first-year test for an amphoteric metal, gave out 194 kJ for each
mole (Zn(OH)₃⁻: 138). The table's rows: Zn(OH)₂ −643.25, OH⁻ −229.994, Zn(OH)₄²⁻ −1297.21 kJ/mol. Aluminate, whose
heat is measured, takes in 4.9 kJ/mol on the same step.

Its solubility followed that heat (`review/critic/t29.py`, main 1ac6406ff7; R = mol of zinc dissolved per mol of
sodium hydroxide taken, Dietrich and Johnston's conditions):

| | 0 °C, 1.204 M | 25 °C, 1.167 M | 35 °C, 0.962 M | 35 °C, 1.383 M |
|---|---|---|---|---|
| measured (Dietrich and Johnston 1927) | 0.0470 | 0.0552 | 0.0493 | 0.0688 |
| the model | 0.496 (every hydroxide used up) | 0.273 | 0.073 | 0.119 |

Measured, it rises a fifth from 0 to 25 °C. The model's fell sevenfold from 0 to 35 °C.

## 2. Why

Stage 81 took MINTEQ's constants and MINTEQ's heat, 0, which MINTEQ writes on Zn²⁺ + 4 H₂O ⇌ Zn(OH)₄²⁻ + 4 H⁺: a
blank, not a measurement (`docs/DATA_SOURCES.md`, Zincate's heat). On the model's parts that 0 is −194 kJ/mol for the
solid in a base (four waters' ionising, 4 × 55.8, less the solid's own 29). Its heat capacity, the parts' sum on the
same reaction, was 711 J/(mol K), of the same origin.

## 3. The mend

Measured heats (`data/sources.json`: measured, its error stated).

**The measurement.** Reichle, McCurdy and Hepler 1975 (Can. J. Chem. 53, 3841; doi 10.1139/v75-556): the solubility of
zinc hydroxide from 12.5 to 75 °C, one solid in one study. Read second-hand, as the IUPAC review tabulates it: Powell,
Brown, Byrne, Gajda, Hefter, Leuz, Sjöberg and Wanner 2013 (Pure Appl. Chem. 85 (12), 2249–2311;
doi 10.1351/PAC-REP-13-06-03; read 2026-12-25 from Murdoch University's repository copy). Its appendix tables are at
I = 0, each accepted value given ± 0.10. Reichle's rows, and what follows from them (`review/critic/t42.py`):

| log₁₀ K | 12.5 °C | 25 °C | 50 °C | 75 °C |
|---|---|---|---|---|
| \*β₄, Zn²⁺ + 4 H₂O ⇌ Zn(OH)₄²⁻ + 4 H⁺ (Table A3-4, p. 2293) | −42.15 | −40.43 | −37.59 | −35.39 |
| \*β₃, Zn(OH)₃⁻ (Table A3-3, pp. 2291–2292) | −29.42 | −28.12 | −25.80 | −24.19 |
| \*Ks0, ε-Zn(OH)₂(s) + 2 H⁺ ⇌ Zn²⁺ + 2 H₂O (Table A3-13, p. 2299) | 12.03 | 11.24 | 9.93 | 8.92 |
| Zn(OH)₂(s) + 2 H₂O ⇌ Zn(OH)₄²⁻ + 2 H⁺ (\*β₄ + \*Ks0) | −30.12 | −29.19 | −27.66 | −26.47 |
| Zn(OH)₂(s) + H₂O ⇌ Zn(OH)₃⁻ + H⁺ (\*β₃ + \*Ks0) | −17.39 | −16.88 | −15.87 | −15.27 |
| the game's own water, pKw (`species.json`'s H₂O, H⁺ and OH⁻) | 14.444 | 14.005 | 13.285 | 12.734 |
| Zn(OH)₂(s) + 2 OH⁻ ⇌ Zn(OH)₄²⁻ | −1.232 | −1.180 | −1.090 | −1.002 |
| Zn(OH)₂(s) + OH⁻ ⇌ Zn(OH)₃⁻ | −2.946 | −2.875 | −2.585 | −2.536 |

- **The heats**: a straight line against 1/T (van 't Hoff's; four rows resolve no change of heat capacity). Zincate:
  +6.955 kJ/mol taken in; the four rows' scatter about the line is 0.13 kJ/mol, and by the rows' stated ± 0.10 in each
  column it is ± 5.6. The trihydroxo ion: +13.66 kJ/mol; scatter 2.5, stated 5.6. Rounded to +6.95 and +13.66.
- **The rows** (`data/species.json`): ΔfH°(ion) = ΔfH°(Zn(OH)₂, −643.25) + n ΔfH°(OH⁻, −229.994) + that heat;
  Cp°(ion) = Cp°(Zn(OH)₂, 72.4) + n Cp°(OH⁻, 67.85), the step's heat constant over Reichle's range, as his rows are
  fitted. So Zn(OH)₄²⁻ −1096.288 kJ/mol, 208.1 J/(mol K); Zn(OH)₃⁻ −859.584, 140.25. Each entropy is the one that
  keeps MINTEQ v4's constant at 25 °C (66.462 and 69.081 J/(mol K); on main they were −607.4 and −440.0).
- **In the constants' own terms** (Zn²⁺ + n H₂O ⇌ ion + n H⁺): the trihydroxo ion 151.80 kJ/mol, where the review's
  own recommended heat is 151 ± 3: they agree. Zincate 200.92, where the review recommends 188 ± 6 (Brown and Ekberg
  2016: 178.3 ± 5.8, as PSI's TDB 2020 quotes it).

**Why not the review's recommended 188 for zincate.** With the review's heat for the solid (−100 ± 11 kJ/mol; its
Table 1 prints ± 4) the solid's step in a base would give out 23.6 ± 12.5 kJ/mol: zincate falling as it warms, against
every measurement on the solid in a base (Dietrich and Johnston's rows: +6.4 and +5.6; Scholder: "very little effect";
Dirkse's zinc oxide line, flat from 243 to 318 K). The two recommended heats are slopes fitted to different sets of
studies: Ziemniak's zinc oxide rows pull β₄'s slope to about 155, Reichle's are about 210. One study on one solid gives
the step directly.

**A caution: which water carries the rows.** The rows are carried to hydroxide's terms with the game's own water. Its
pKw is 0.013 above the measured one at 50 °C and 0.028 at 75 °C. Carried with the review's water, Reichle's four rows
give about +6.0 for zincate. The difference is inside the stated ± 5.6.

**The convention, withdrawn, and a coincidence.** The stage's first form (commits f954983413 to b9046baa94) declared a
convention: zinc oxide dissolving in a base has no heat (Dirkse's evaluation in IUPAC Solubility Data Series 23: zinc
oxide's solubility in potassium hydroxide is independent of temperature from 243 to 318 K). It gave +6.96 kJ/mol for
both ions. The measurement gives +6.95 for zincate, the same to a hundredth, and +13.66 for the trihydroxo ion, twice
the convention's. The convention is withdrawn. Dirkse's line stays as a second witness for zincate.

**The level is not touched.** The game's zinc hydroxide is a named form: NBS's ε-Zn(OH)₂ (ΔfH° −643.25;
`data/sources.json`'s NBS row). Its solubility constant is MINTEQ v4's 11.534 (NIST 46); Schindler's ε row in the
review's own Table A3-13 is 11.53 ± 0.10. The game's log \*β₄ −40.488 and \*β₃ −28.091 are MINTEQ's (NIST 46.3 and
46.4). All three lie inside the review's recommended −40.41 ± 0.12, −28.05 ± 0.05 and (provisional) 11.38 ± 0.20. So
K(Zn(OH)₂ + 2 OH⁻ ⇌ Zn(OH)₄²⁻) at I = 0 stays 0.109. What that leaves wrong is §5's.

No code changes. The constants at 25 °C are the same (`measured: each complex's constant is its source's at 25 C`
still holds −28.091 and −40.488).

## 4. Tests

`test_complexes.cpp`.

**New, a gate at the source's own conditions**: `measured: zinc hydroxide's two hydroxo ions follow Reichle, McCurdy
and Hepler's rows from 12.5 to 75 C`.

- The model's log K(T) − log K(25 °C) for Zn(OH)₂(s) + n H₂O ⇌ Zn(OH)ₙ₊₂ + n H⁺ (n = 1, 2) against the review's rows
  at 12.5, 50 and 75 °C: zincate −0.93, +1.53, +2.72; the trihydroxo ion −0.51, +1.01, +1.61.
- Limit: each within 0.20 (four accepted values of ± 0.10 in each difference), written before the run.
- Each heat in a base against the fitted +6.95 and +13.66, within 0.05 kJ/mol.

**Dietrich and Johnston's rows, their limits unchanged**: `measured: zinc hydroxide dissolves in caustic soda a little
more as it warms, by Dietrich and Johnston's rows on the solid itself`.

- Compared by K′ = R / (1 − 2R)², never R alone: each zinc takes two hydroxides, so the base used up is counted and a
  wrong level (§5) bends the ratio little. The zinc held as Zn(OH)₃⁻ stays in the sum.
- K′(0 °C) / K′(25 °C) in 1.204 M = 0.7904 (van 't Hoff +6.4 kJ/mol); K′(35 °C) / K′(25 °C) in 1.383 M = 1.0755
  (+5.6). R at 25 °C at those strengths is read between the 1.167 and 2.700 M rows.
- Limits: **8.9 % and 3.4 %**, written with the stage's first form before the first run, and not moved since. Their
  origin: zinc oxide's own heat of formation, CODATA's against the NBS tables' −348.28, 2.2 kJ/mol, which is 8.4 % on
  the first ratio and 2.9 % on the second; and the rows' 0.5 %.
- The 35 °C row in 0.962 M is under the weakest 25 °C row; reading R past the rows moves it 2 %. Not held.

| | K′(0 °C) / K′(25 °C), 1.204 M | K′(35 °C) / K′(25 °C), 1.383 M |
|---|---|---|
| measured (Dietrich and Johnston 1927) | 0.7904 | 1.0755 |
| the limit | 8.9 % | 3.4 % |
| the heat alone, by hand | 0.774 (2.1 %) | 1.095 (1.8 %) |
| the model as the user saw it (question 1546; the stage's first form) | 0.7116 (10.0 %) | 1.1566 (7.5 %) |
| the model (this stage's run) | 0.696 (11.9 %) | 1.155 (7.4 %) |

- **Why the cold ratio is 1.9 points further off than at question 1546**: the zincate ion's heat capacity. In the
  first form it was zinc oxide's route's parts (ZnO, water and two hydroxides: 251.3 J/(mol K)), which gave the step
  from the hydroxide a heat capacity of +43.2 (the hydroxide's own change to oxide and water) and a heat of 5.9 kJ/mol
  at 0 °C for 6.95 at 25. Now it is the solid's own parts (208.1), the step's heat capacity nought: Reichle's rows
  give a heat and no heat capacity, and read it as nought (the four rows within 0.004 in log K; with +43.2 the 75 °C
  row is 0.023 off). By hand the +43.2 is a factor of 1.0206 on the cold ratio and 1.0028 on the warm: 0.6965 × 1.0206
  = 0.711 and 1.1552 × 1.0028 = 1.158, the earlier figures (the trihydroxo ion's rows moved too: the rest). The
  heats at 25 °C are the same in both forms (−1096.278 and −1096.288 kJ/mol). The change went against the test, not
  toward it; the cause of the miss and its owner (C-16) are as they were.

- **The heat alone meets both, by hand**: exp(−6950/R (1/273.15 − 1/298.15)) = 0.774 against 0.790, 2.1 %;
  exp(6950/R (1/298.15 − 1/308.15)) = 1.095 against 1.076, 1.8 %.
- **The model misses both**: the activity of a 2− ion in 1.2 to 1.4 M soda changes with temperature. The
  Debye–Hückel slope's own change (A_φ 0.3764, 0.3915, 0.3949 at 0, 25, 35 °C) falls on z² = 4 against two hydroxides'
  2; and sodium hydroxide's own dβ/dT. Nothing is measured for zincate with sodium to set against it.
- **Declared a known wrong**: a WARN at the limits as written (neither is moved); id
  `zincate_activity_with_temperature` (QA's registry, Stage 1475, and `data/simplifications.json`, GAME_SPEC §20);
  owner Critic; until C-16's stage. The Inbox's question 1546, answered by the user, 2026-12-25 23:30 UTC:
  "Recommendations approved", which is its option 1: the stage lands with the two ratios declared known wrong, a WARN
  at 8.9 and 3.4 percent as written, nothing loosened. What the test still holds: more dissolves as it warms, on both
  sides of 25 °C.
- Chem (the Simulation group's lead) had set "nothing lands until both hold" when the heat was thought the cause, and
  withdrew it when the miss was shown to be the activity's.

Before the stage: the first ratio was beyond any limit (R 0.496 at 0 °C: K′ without end).

## 5. What is not mended

The level, and the sodium term: the review ledger's C-16, its own stage after this one.

- Zinc hydroxide in 1 to 3 M caustic soda dissolves several times too much at 25 °C: 3 to 5 times the measured zinc
  (by K′ 19 to 43 times, at 1.17 to 3.36 M).
- The 2− ion has no interaction term with Na⁺ (nor K⁺): its activity is Debye and Hückel's alone.
- Evaluations of the solubility in a base put the constant itself at 0.02 to 0.064, where the game's is 0.109 (§3):
  Fulton and Swinehart 0.022; Hagemann 2012's fit 0.030; Dirkse's evaluation 0.04, tentative; Reichle's own 0.064.
- Sources found for that stage: PSI/Nagra's TDB 2020 (Hummel and Thoenen, NTB 21-03, ch. 32) corrects the review's
  printed Δε 0.46 to 0.30 ± 0.04 from the review's own data, and gives ε(Na⁺, Zn(OH)₄²⁻) = 0.13 ± 0.08; Hagemann 2012
  (GRS-219) fits Pitzer terms in sodium and potassium hydroxide with its own constants.

## 6. Records

Listed here once the gate has run them.
