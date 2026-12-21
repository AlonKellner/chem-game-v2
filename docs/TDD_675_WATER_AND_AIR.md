# TDD 675: water's and air's rows from open sources (Stage 675)

TDD 674's Open 674.a, its first half; R-LIC-1. GAME_SPEC §6 (columns, the glass in rings), §11 (boiling).
**In short:** the rows of water's and air's properties came from a textbook whose terms do not let the game pass them on. They are
now computed by `tools/water_air.py` from open sources, at the same temperatures. Air's are the same within 0.3 %. Water's
conductivity is up to 1 % lower, by a newer formulation.

## 1. What computes them

| Rows | By |
|---|---|
| Water, saturated liquid, 0.01 to 147 °C: density, heat capacity, expansion | IAPWS-IF97 (R7-97(2012)), regions 1 and 4 |
| its viscosity | the IAPWS Formulation 2008 (R12-08) |
| its thermal conductivity | the IAPWS Formulation 2011 (R15-11), its industrial form |
| Dry air at 1 atm, 250 to 1000 K, an ideal gas: viscosity, thermal conductivity | Lemmon and Jacobsen 2004, their fitted equations |
| its heat capacity | NASA Glenn's coefficients of nitrogen and oxygen (NASA TP-2002-211556), argon's 5/2 R |

- The IAPWS allows publication "in whole or in part ... provided that attribution is given". NASA's is a government report. Lemmon
  and Jacobsen's is a journal's paper: the game takes its equations' constants and computes its own rows.
- **ctest `water_air_rows`** holds the data to the tool. `--self-test` holds the tool to each source's own check values (IF97's
  Tables 5 and 35, the viscosity's and the conductivity's sample points, Lemmon and Jacobsen's Table V).
- NBS Circular 564 (1955), named in TDD 674 for air, is not used: these equations are newer (2004), by a NIST author.

## 2. What changes

| | Change from the textbook's rows |
|---|---|
| Water's conductivity | −1.0 % at 0 °C, −0.7 at 2, −0.3 at 7, within 0.1 from 12 to 27, −0.5 at 67, −0.3 at 100 |
| Water's viscosity (kinematic) | −0.5 % at 2 and 7 °C, −0.3 to −0.4 from 12 to 67, −0.1 at 100 |
| Water's Prandtl number | +1.0 % at 0 °C, −1.4 at 7, within 0.4 elsewhere |
| Water's expansion | −3.27 against −3.55 × 10⁻⁵ at 2 °C, 4.60 against 4.36 at 7 (it passes through nought near 4); within 2 % from 12 up |
| Water's density and heat capacity | within 0.1 % |
| Air, every column | within 0.3 % |

**One value is a little farther from air's own:** an ideal gas's heat capacity is 0.3 % under air's at 1 atm and 250 K, 0.1 % at 300 K. The
correlations it goes into are good to some ten per cent.

The flames' solver (Stage 616's rungs) reads neither table.

## 3. Records

To be written from the runs.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 675.1 | The tool, its check values, the rows, the entries | Done |
| 675.2 | The records | |
| 675.3 | The commit gate, `chem_tests` under ASan not needed (no kernel code changes) | |
| 675.4 | The sign-off | |
