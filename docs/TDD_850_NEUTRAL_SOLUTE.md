# TDD 850: a neutral solute's own activity (Stage 850)

GAME_SPEC §10 ("A neutral solute"), §20 (`neutral_solute_alone`). T-Y1-3's second part. The inbox's q348, on the
user's behalf (2026-12-22), choice 4: "Sucrose's Pitzer parameter from Robinson and Stokes' osmotic coefficients,
declared as such, and gated on independent data it wasn't taken from (another molality range, or freezing-point
depression)." Stage 785 (the membrane) left it here: the kernel's Pitzer had no neutral terms (a solution of neutral
particles alone returned ideal).

## 1. The model

A neutral solute n at molality m adds `λ_nn m² + μ_nnn m³` to `G_ex / (w R T)`. Its derivatives:

- ln γ_n = 2 λ m + 3 μ m²;
- the water's ln a, its excess part, −(λ m² + 2 μ m³) / 55.508, so φ − 1 = λ m + 2 μ m².

One function, so Gibbs and Duhem hold by construction (tested along a path by differences). It is a model of its own,
`chem::excess::neutral()` (`native/core/src/excess_neutral.cpp`), the last of `models()`: it adds after the others, so a
table with no neutral terms keeps every sum to the bit, and Pitzer's cached pass (Stage 383) holds what it held. Its
parameters are read only there, by species.cpp (the table's check and S1's emptying) and by the tables' reader, padding
and datagen (ctest `excess_behind_interface` knows `solution.neutrals` and `NeutralDef`).

## 2. The data

`data/solutions.json` `mixing.neutral`: sucrose's λ 0.1182 kg/mol, μ −0.00286 kg²/mol².

- **Robinson and Stokes' table** (q348's choice) is not openly readable here. The open sets were read instead (by DOI,
  through Chemeo's compilation of each: https://www.chemeo.com/mid/11-166-f/Sucrose_Water).
- **Fitted** in a_w over doi 10.1016/j.fluid.2016.12.024's 26 points (298.15 K, 0.43 to 5.4 mol/kg): within 0.0011.
  A first fit in φ over its points to 2.8 mol/kg (λ 0.0919, μ 0.002675, as Stage 785's TDD gave) was 0.016 off in a_w at
  5.3 mol/kg; the whole range in a_w holds every set as well or better.
- **Held to three sets it was not fitted to** (the gate, "measured: sucrose: water's activity at 25 C against three sets
  it was not fitted to"): doi 10.1016/j.jct.2017.08.023 within 0.0005, 10.1021/acs.jced.9b00694 within 0.0021,
  10.1021/acs.jced.7b00682 within 0.0007; each held within 0.0025.
- φ at 1 mol/kg 1.112; the four sets' points near 1 mol/kg average 1.12 (each a_w to four places, so φ ±0.003 a point).

## 3. What it does

- A sucrose solution's water is less active than Raoult's: at 1 mol/kg ln a_w is 1.11 times the ideal's. A membrane's
  osmotic head over it (Stage 785) is 11 % above van 't Hoff's at 1 mol/kg, 3 % at 0.25.
- Boiling and freezing points over it follow (ln a_w), as does its own activity in an equilibrium (none in the game's
  reactions).
- Not modelled (§20 `neutral_solute_alone`): its terms with ions (λ_nc, λ_na: salting out); its change with temperature;
  past 5.4 mol/kg extrapolated (it saturates near 6.2).

## 4. What moved

- **No other record.** The records on the runners (run 51218638393) moved spin_a_solution's alone; every other
  experiment the same. That run's exit 1 came from prism and tubes (scenes with no bench, on main too, fixed by Stage
  865), not from this stage.
- **spin_a_solution** (T-SEP-8): 281 readings moved, every one within its resolution, the most 0.04 of it (the foot drop's
  sugar, 0.01742 g to 0.01706 g: sugar's own pull against its activity now non-ideal).
- **The settlings' corpus**: six of spin_a_solution's twelve kept settlings (lines 1333 to 1341, step 3, sealed tubes)
  leave 61 to 100 quanta (1e-10 mol) less steam over the sugar water: its water is less active. Each line's outcome is
  made again from the same cell, as Stage 539's was; its cell, rounds and joint solve are as they were, and the other six
  are the same to the byte.
- **The ultracentrifuge's molar mass** (`test_spun_solution.cpp`, "three drops weigh sugar's molecule"): the gradient
  gives 320.7 g/mol where 342.3 was held. A solute that is not ideal sediments by its apparent mass, M / (1 + d ln γ /
  d ln m), 332.8 at the tube's 0.12 mol/kg by the table's own terms: the test is held to that within its 6 %, as before.
  (A run's readings taken to no concentration would give M itself; that is a later experiment's.) A change to what a
  test holds: named in the sign-off.

## 5. Phases

| Phase | What | Test |
|---|---|---|
| 850.1 | `NeutralDef`, read, padded, embedded, checked, emptied by S1 | `test_neutral_solute.cpp`: S1 off, ideal |
| 850.2 | `excess::neutral()`, the last model | Gibbs and Duhem; ln γ its closed form |
| 850.3 | sucrose's terms, the sources, the gate | "measured: sucrose: water's activity ..." |
| 850.4 | records, the gate, the ask | the records above; the gate on 62e221586 |
