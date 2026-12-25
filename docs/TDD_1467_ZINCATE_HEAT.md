# Stage 1467: zincate's heat, a convention from zinc oxide held to measured rows

Found by Critic (2026-12-25, the review ledger's C-3); the design agreed with Chem.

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

No heat of forming is measured for either ion (`docs/DATA_SOURCES.md`, Zincate's heat). Stage 81 took MINTEQ's
constants and MINTEQ's heat, 0, which MINTEQ writes on Zn²⁺ + 4 H₂O ⇌ Zn(OH)₄²⁻ + 4 H⁺: a blank, not a measurement.
On the model's parts that 0 is −194 kJ/mol for the solid in a base (four waters' ionising, 4 × 55.8, less the solid's
own 29). Its heat capacity, the parts' sum on the same reaction, was 711 J/(mol K), of the same origin.

## 3. The mend

A convention, declared as one (`data/sources.json`: estimated, its error stated):

- **Zinc oxide dissolving in a base has no heat and no change of heat capacity**: ZnO + H₂O + n OH⁻ → Zn(OH)ₙ₊₂,
  n = 1, 2. Dirkse's evaluation (IUPAC Solubility Data Series 23, 1986, p. 162): zinc oxide's solubility in potassium
  hydroxide is independent of temperature from 243 to 318 K.
- ZnO: CODATA's −350.46 kJ/mol, the NBS tables' 40.25 J/(mol K). So Zn(OH)₄²⁻ −1096.278 kJ/mol, 251.325 J/(mol K);
  Zn(OH)₃⁻ −866.284, 183.475. Each entropy is the one that keeps the ion's constant at 25 °C (66.496 and 46.609
  J/(mol K); they were −607.4 and −440.0).
- The game holds no zinc oxide. From its own zinc hydroxide (NBS, −643.25) either ion forms with 6.96 kJ/mol taken in.
- Nothing is fitted to the rows it is tested on: the convention is zinc oxide's, the gate zinc hydroxide's.

No code changes. The constants at 25 °C are the same (`measured: each complex's constant is its source's at 25 C`).

## 4. Tests

`test_complexes.cpp`, "zinc hydroxide dissolves in caustic soda a little more as it warms, by Dietrich and Johnston's
rows on the solid itself". Limits written with the test, before the model was run with the new rows:

- Compared by K′ = R / (1 − 2R)², never R alone: each zinc takes two hydroxides, so the base used up is counted and a
  wrong level (§5) bends the ratio little. The zinc held as Zn(OH)₃⁻ stays in the sum.
- K′(0 °C) / K′(25 °C) in 1.204 M = 0.7904 (van 't Hoff +6.4 kJ/mol); K′(35 °C) / K′(25 °C) in 1.383 M = 1.0755
  (+5.6). R at 25 °C at those strengths is read between the 1.167 and 2.700 M rows.
- Limits: zinc oxide's own heat of formation, CODATA's against the NBS tables' −348.28: 2.2 kJ/mol, which is 8.4 % on
  the first ratio and 2.9 % on the second; and the rows' 0.5 %: **8.9 % and 3.4 %**.
- The 35 °C row in 0.962 M is under the weakest 25 °C row; reading R past the rows moves it 2 %. Not held.

Before: the first ratio was beyond any limit (R 0.496 at 0 °C: K′ without end). After: listed here once run.

## 5. What is not mended

The level. At 25 °C the model dissolves 3 to 5 times the measured zinc (by K′ 19 to 43 times, at 1.17 to 3.36 M): the
2− ion has no interaction terms with Na⁺ or K⁺. The review's C-16, its own stage.

## 6. Records

Listed here once the gate has run them.
