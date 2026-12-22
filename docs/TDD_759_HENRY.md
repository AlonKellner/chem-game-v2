# TDD 759: Henry's law against pressure (Stage 759)

A first-year experiment of T-Y1-2 (R-Y1-2; `docs/roadmap/EXPERIMENTS_FIRST_YEAR.md`, "Henry's law: CO₂ in water against
pressure"), the last of the inbox's question 255 list, built as question 295 chose (option A: the CO₂ syringe with an
air control; not the pull-back, which with Henry's exchange instant gives a reading but no fizz: a roadmap note).
GAME_SPEC §13.7, §20.

**What moves:** no kernel or lab code. A new experiment (`henry`) with its records.

## 1. The bench and the procedure

- Two 100 mL glass gas syringes at 20 °C, capped, each with 20 g of water: one under about 60 mL of carbon dioxide,
  one under air (the control). Seed 759. As `boyle`: each plunger locked, read ("+ kPa", "+ mL"), pushed to 65 and then
  55 mL on its scale, left to come back to the room's temperature, read again.
- The bench loader fills the space a liquid leaves with room air, so the CO₂ syringe starts with its plunger at the
  water's surface and moves out by itself as its gas comes to the room's pressure: a step lets both stand before the
  plungers are locked.
- **Water's vapour (Dalton):** 2.34 kPa of each reading is water's vapour, which does not rise when the gas is squeezed.
  Read as it is, the air's P V falls 1 % (61 kPa mL) and k_H comes 5 % high; less the vapour, the air's stands (1.5 kPa
  mL) and the pupil's working, like a gas-over-water lab's, takes it off.

## 2. What the engine gives (seed 759, strict; the gas's own pressure, P − 2.34 kPa)

| Step | CO₂: kPa, gas mL, P V | Air: kPa, gas mL, P V |
|---|---|---|
| Start | 99.35, 59.61, 5922 | 99.35, 61.06, 6066 |
| At 65 mL | 121.15, 45.50, 5512 | 133.30, 45.50, 6065 |
| At 55 mL | 143.48, 35.50, 5094 | 170.82, 35.50, 6064 |

| | From the readings | The engine |
|---|---|---|
| CO₂'s P V fall, kPa mL | 828 | the same |
| The air's P V fall, kPa mL | 1.5 | the same |
| CO₂ dissolved by the push, mmol | 0.340 | 0.345 |
| k_H, mol/(kg bar) | 0.0385 | 0.0391 |

- **Against measurement:** Sander's compilation (version 5.0.0, 2023; henrys-law.org, CO₂): Hcp 3.3×10⁻⁴ mol m⁻³ Pa⁻¹
  at 298.15 K, d ln H / d(1/T) = 2400 K, so 0.0379 mol/(kg bar) at 20 °C; NIST's WebBook (0.034 at 25 °C, 2400 K)
  gives 0.039. The engine's own constant, from its CO₂(g) and CO₂(aq) thermodynamic data, is within 3 % of Sander's:
  no fitting. Carbonic acid's dissociation adds 0.27 % of dissolved carbon (bicarbonate) at the end.
- A hand pushes with some 60 N to reach 171 kPa, under its 80 N.

## 3. Tests

- `test_first_year.cpp`: followed strict, the CO₂'s P V falls and the air's stands within 0.2 %, k_H within 3 % of the
  engine's; played as a person, strict, it completes; followed free, it completes (on the runners, run 51091529150).
- `chem_tool verify henry --modes strict,person,free`: ok, no tolerance warnings.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | Bench, tutorial, experiments.json and sources entries (Sander, NIST) | done |
| 2 | Water's vapour taken off; tests, verify in three modes | done |
| 3 | Records (`make records`); its smooth record holds no row: the walk (run 51096739408) found one of the screen's own at step 2 (the card's check drawn at once), Screen's to fix on main (the user, 2026-12-22: no row recorded standing) | done |
| 4 | Sign-off | the inbox, on the user's behalf, 2026-12-22 (inbox request 400; 398 rejected for other experiments' pace) |
