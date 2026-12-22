# TDD 784: Hess's law by magnesium oxide (Stage 784)

The last of T-Y1-1's first list (R-Y1-1; `docs/roadmap/EXPERIMENTS_FIRST_YEAR.md`, "Hess's law by MgO"; the inbox's
question 212: Pack the reaction, Year1 the bench). It stands on Stage 786 (Pack): `magnesium_oxide_dissolution`, MgO(s)
+ 2 H⁺ → Mg²⁺ + H₂O at the oxide's surface (Segall, Smart and Turner 1978). GAME_SPEC §13.7.

**What moves:** no kernel or lab code. A new experiment (`hess_mgo`) and its records.

## 1. The bench and the procedure

- Two foam cups (as `solution_heat`'s), each 100 mL of 1.0 M hydrochloric acid at 20 °C; a beaker of 0.25 g of
  magnesium ribbon and one of 0.50 g of light magnesium oxide. Each solid tipped into its cup, the temperature read
  before and at its top (the hand: Hope College's route).
- The pupil's working: q = 100 g × 4.18 J/(g K) × ΔT per mole from the labelled mass (as `solution_heat`); ΔHf(MgO) =
  ΔH₁ − ΔH₂ + ΔHf(H₂O, l), water's −285.83 kJ/mol (CODATA).
- **The oxide's grain.** The table's `magnesium_oxide` is 10 µm grains: 0.5 g of them takes some 10 minutes to dissolve,
  and 5 µm (a light-burned grade's median size) about 20, while the cup loses heat (ΔH₂ came −128 against −151). Light
  magnesium oxide is porous: its rate goes by its surface, about 50 m²/g (WESTCO Mag Oxide 150's sheet), which goes into
  1 M acid in a minute or two, as Pack's source has it. The bench's grains are the sphere of that surface (33 nm), as
  copper hydroxide's grain is sized: chosen for the powder's measured area, after the 5 µm run had shown the time; no
  amount or tolerance moved. Grains so fine may settle and look unlike a real powder: not looked at.

## 2. What the engine gives (seed as the bench; strict)

| Cup | Temperature, °C | From the readings | The tables |
|---|---|---|---|
| Mg | 19.9 → 31.3 | ΔH₁ −463 kJ/mol | −466.85 |
| MgO | 19.8 → 24.4 | ΔH₂ −155 kJ/mol | −151.08 |
| ΔHf(MgO) | | −594 kJ/mol | −601.6 (NIST/CODATA) |

Tolerances 10 % for each heat and 5 % for the formation (the cup's heat capacity left out and its loss, as the
pupil's working takes them); verify gives no tolerance warning.

## 3. Tests

- `test_first_year.cpp`: followed strict (the three report rows within their tolerances), played as a person strict,
  followed free; the grain's count.
- `chem_tool verify hess_mgo --modes strict|person|free`: ok, 19 gestures each.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | Bench, tutorial, experiments.json and sources entries (drafted ahead of Stage 786) | done |
| 2 | On 786's reaction: the oxide's grain, the report's moles from the labelled masses, verify in three modes | done |
| 3 | Records (`make records`), after 786 lands and main is merged | |
| 4 | Sign-off | |
