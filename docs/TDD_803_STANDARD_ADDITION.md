# TDD 803: Standard addition against a matrix (Stage 803)

A first-year experiment (R-Y1-2; `docs/roadmap/EXPERIMENTS_FIRST_YEAR.md`, "Standard addition"), bench-only on main's
chemistry, as the inbox's question 380 chose (A): an unknown iron(III) in a brackish sample, an external calibration
against standard addition. The matrix effect was checked first and is claimed because it is there; nothing was tuned
to make it. GAME_SPEC §13.7.

**What moves:** no kernel or lab code. A new experiment (`standard_addition`) and its records.

## 1. The bench and the procedure

- The spectrophotometer at 460 nm; iron(III) thiocyanate in 0.10 M nitric acid with 5 mM potassium thiocyanate
  (Below, Connick and Coppel 1958, as `kc` and `job`).
- **External calibration:** standards of 0 (the blank), 0.05, 0.10, 0.15 and 0.20 mM iron(III), plain.
- **The sample:** 0.107 mM iron(III) in the cuvette, in 0.6 M sodium nitrate (a nitrate, not a chloride: the engine
  has no iron(III) chloro complexes, which would make a chloride's real effect larger than the engine's).
- **Standard addition:** the sample with 0, 0.05, 0.10 and 0.15 mM added, 3.5 mL each; the pupil makes the +0.10 one
  from 5 mL of sample and 5 mL of spike, as `job`'s middle mixture (the user's choice there, question 259 C).
- Amounts set before the probe; after it only the water was corrected, so each cuvette's volume matches its stated
  concentration (the salt had swelled them some 2 %).

## 2. What the engine gives (strict)

| | Absorbance | Iron, mM |
|---|---|---|
| The 0.10 mM standard | 0.313 | |
| The sample as it is | 0.230 | |
| By the standards' line | | 0.0736 (31 % low) |
| By standard addition | | 0.1087 (1.6 % high) |
| The bench's truth | | 0.107 |

The complex's formation constant falls with ionic strength (some 140 at 0.4 M, less at the sample's 0.7 M): the
engine's own activities (Pitzer) give the sample's complex a smaller share of its iron than the plain standards'. The
external row is held to what that method gives on this sample (0.0721 mM, from the cuvette's complexes weighted by
their absorptivities), so a right working of a wrong method is marked right; its explanation gives the true 0.107 and
why it reads low. The standard addition row is held to the truth.

## 3. Tests

- `test_first_year.cpp`: followed strict (standard addition within 5 % of the truth; the external result's error
  printed), played as a person strict, followed free.
- `chem_tool verify standard_addition --modes strict|person|free`: ok, 93 gestures each, no tolerance warnings.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | The probe: the matrix effect there (31 %) | done |
| 2 | Bench, tutorial, experiments.json and sources entries; tests; verify in three modes | done |
| 3 | Records: its own (`bench/verify/standard_addition*`, its times); no other experiment's | done |
| 4 | Sign-off | the inbox, on the user's behalf, 2026-12-22 (inbox request 414) |
