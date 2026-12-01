# TDD 128: The tests' Approx relative (Stage 128)

## The request

stage-89-98 found at Stage 99 that doctest's `Approx(x).epsilon(e)` allows `e * (1 + |x|)`: on a number far under 1
the check is nearly vacuous (a solubility of 1.8e-4 "equalled" 6.1e-4 at epsilon 0.02). The user, 2026-11-30, after
Stage 126: "Approved, land and proceed": make Approx relative, run every entry, and sort each failure into a loose
tolerance or a real gap (a gap against measured data the user's to decide).

## The design

- **The vendored doctest, three changes** (`native/extern/doctest/doctest.h`, each marked "chem-game-v2 (Stage 128)"):
  - the scale 0 by default: `epsilon(e)` allows `e` times the larger of the two values;
  - the tolerance inclusive (`<=`): a value is its own Approx at no tolerance. doctest checks a test case's time limit
    with `Approx(m_timeout) != 0`; with a relative strict `<` zero never equalled zero, and 1,115 of 1,298 entries
    failed with "exceeded time limit of 0" before any assertion did;
  - a double printed at its shortest exact form (`std::to_chars`): a relative check failing at a millionth printed
    both sides alike at doctest's six digits.
- **`chem_tests` `test_approx.cpp`** holds the rule (relative on small and large numbers, zero is zero, `.scale(s)` an
  absolute margin of `e * s`, the ordering's meaning), so a doctest upgrade cannot undo it unnoticed.
- **`testing_support::within(x, share, margin)`** (`native/tests/support/approx.hpp`): a check whose truth is zero or
  whole quanta names its absolute margin. The rules in `docs/WORKFLOW.md`, "Comparing numbers".

## What the relative checks found

28 entries, 31 checks (every entry run; none stopped at a REQUIRE). Each, with what was done:

| Check | Gap | What it was | Done |
|---|---|---|---|
| `phase` 278 (drain) | 0 for 2.8e-5 mol | read `copper_sulfate_aq`, none since Stage 63 (its ions) | the copper counted as Cu²⁺ and CuOH⁺ (1e-3), conserved across the drain (1e-9) |
| `phase` 279, 315, 372 | 1.2e-4 to 8e-3 | water's volume at the table's 25 °C, not the cell's temperature; the upper's own steam | `molar_volume_at` the temperature; the steam counted: 20.000 mL held to 1e-6 |
| `vortex` 80, 112 | 12 % | the share's first-order cube root; Stage 36 solves s = ∛(3E / (W depth(s))) | the fixed point to 1e-6; the cube root a lower bound |
| `vortex` 152 | 9 % | a loss to the room of 0.5 W/K; the two beakers evaporate below the room (0.36 W/K) | a bound: under all the work, over what 0.5 W/K leaves |
| `give` 109 | 0.66 % | the water let out at its entropy: its compressibility over Cp/Cv | the expectation's factor (2 − 1/1.0066): to 1e-3 |
| `displacement` 257 | 1.2e-4 | zinc also put out 1.09e-10 mol of hydrogen from the solution's acid | copper and hydrogen against zinc lost, 1e-9 |
| `combustion` 92 | 1.2e-6 | the fuel left unburned (its own check allows 1e-5) | two CO₂ for each burned, 1e-6 |
| `gas` 103 | 3e-6 | the table's 25 °C water over Kell's: 3e-6 (DATA_SOURCES) | 5e-6, the reason cited |
| `planner` 26, 36 | 1.2e-5 | the test's 249.68 g/mol | the table's molar mass |
| `spectro_lab` 192 | 1.1e-9 | the test's π to 9 digits | `M_PI` |
| `kinetics` 324, `redox` 251 | 1 to 5 quanta | whole quanta | `within`, 2 and 10 quanta |
| `contents` 70, `optics` 212, `sides` 241 | 1e-14 to 1e-19 on 0 | zero to rounding | `within`, an absolute margin |
| `lwir` 355, `bent` 675 | 1.5e-5, 2.4e-6 | single precision on both sides | 2e-5, 3e-6 |
| `glassware` 121 | 1.5e-5 cm | the outline sampled at 2000 points a piece | `within`, 5e-5 cm |
| `tube` 470/471, 380 | 3.7e-6, 3.2e-5 | two routes to one rate; the water's compressibility (stage-89-98 confirmed) | 1e-5; water's give over an atmosphere |
| `tube` 1227 | 2.3 % | a droplet of 0.57 cm riding in the air's slug, kept there under half a bore (§6; stage-89-98) | its owner's bound: 25 cm, under half a bore more |
| `pour` 107 | 1.05 % | the parabola's segment for the circle's at an effective head of 0.13 cm | 2 % |
| `spirit` 186 | 2.6 % | the radiating edge's conductance set from the step before (chem-game-v2-67) | 3 %, TDD 124's line with it |
| `solution` 398 (Staples) | 3.9, 6.6, 10.5 % at 2, 3, 5 mol/kg | the acid's mean activity coefficient; its osmotic within 2 % | **the user: the claim corrected** (2 % to 1 mol/kg; 4, 7, 11 % above) |
| `exchange` 100 (NIST) | 1.08 to 1.35 % at 430 to 450 K | steam's power law against NIST's fit | **the user: the claim corrected** (1 % to 420 K, 1.5 % to 450) |
| `refraction` 109 | 2.6e-4 | the model is Daimon and Masumura's 1.333349; the handbook's 1.3330 3.5e-4 below | **the user: the doc and test corrected** (the formula's to 1e-6; the handbook within 4e-4) |

No model and no data changed; the three measured claims are stated as they hold (`docs/DATA_SOURCES.md`,
TDD 11, TDD 50).

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | relative and inclusive; every entry run (doctest's own time limit found) | done |
| 2 | each failure sorted; the tests held to their claims | done |
| 3 | the three measured claims, the user's choice: corrected | done |
| 4 | the peers' two (tube, spirit) as their owners said | done |
| 5 | the rules (WORKFLOW), the record | done |
| 6 | signed off by the user, 2026-12-01: "Approved, land and proceed" | done |

## Open

- The model's gaps the corrected claims now state, each a stage if wanted: the acid's mean activity above 1 mol/kg
  (a refit of the bisulfate's parameters to Staples), steam's diffusion above 420 K (NIST's fit itself).
