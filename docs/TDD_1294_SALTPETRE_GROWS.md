# TDD 1294: saltpetre grows and breeds by its own measured laws

GAME_SPEC §7 (Surface law), §9; `docs/DATA_SOURCES.md` "Saltpetre's crystals grow and breed (Stage 1294)". Chem's
model item (its backlog, "soluble salt growth"), built by Flow; Chem reviewed the model; C2 (breeding) the Inbox's choice.

## Why

Saltpetre (KNO₃) took the soluble salts' shared stand-in, copper sulfate pentahydrate's growth (58.79 kJ/mol, order 1)
and no breeding. Puzzles 24, 25 and 28 (grow crystals from a cooled solution) did not fill: a 0.1 g seed in ice grew
about 4 mg a minute, and stirring bred nothing. The fix is KNO₃'s own measured kinetics, never a fit to the puzzles.

## What

- **The kernel**: `Kinetics::growth_order` (`"growth_order"` in a surface law, default 1): a crystal growing takes its
  surface's factor `(1 − e^(−A/RT))` to that power, as a measured law `G = k σ^g` does; dissolving stays first order.
  `datagen` emits the field only where it is not 1, so no other row's generated code changes.
- **The data**: `potassium_nitrate_crystallization`, its own row (the generated soluble-salt row is skipped when a row
  with its terms is listed):
  - growth: Miller and Rawlings 1994, `G = exp(8.849) σ^1.32` µm/min, the prefactor 3.573e5 mol/(m² s) calibrated at
    30 °C, order 1.32;
  - temperature: Helt and Larson's 31 kJ/mol, second-hand (Linnikov et al. 2013, Taboada et al. 1999), Chem's choice
    over the stand-in's 58.79, which left Rolfs's faces at 15 °C two to three times faster than the model;
  - breeding (C2): Miller and Rawlings' `B = exp(17.142) σ^1.78 µ3` mapped on the game's form: secondary 1.069e9,
    order 1.78, through declared kv 1 and 0.3 W/kg (each with its reason in `sources.json`: together about ×10), the
    game's proportion to stirring power listed in `simplifications.json` (`kno3_breeding_stirring`);
  - first crystals: the shared row's 0.3269 and 3.109.
- **The units**, unprinted in the paper: G in µm/min by its own Table 5 (seeds 212 → 895–1042 µm in 80 min) and by
  Nagy and Braatz 2003 (Table 1, µm/min and particles/(cm³ min)).
- **The fallback**, C1, named: copper sulfate pentahydrate's breeding (1.2e11, order 1.7, as alum's): some 170 times
  Miller and Rawlings' at 1 % and 0.3 W/kg.

## Tests (`native/tests/test_saltpetre.cpp`)

| test | holds | reads |
|---|---|---|
| measured: growth at 30 C | the surface step at 0.5, 1, 2, 4 % over the model's saturation, σ taken literally, within 10 % of G/2 ρ/M | 1.016, 1.010, 0.999, 0.977 |
| 15 C and 0 C (Rolfs's check) | a face at 1 % and 15 °C inside 50–150 nm/s (Rolfs: 70–120); sets nothing | 75.6 nm/s; 46.4 at 0 °C |
| seeds settle | 1 % over, 0.5 g of seeds: to 5 % of the excess in 10 min, never under saturation, invariants clean | S_a − 1 0.0081 → 0.0033 (1 min) → 1.8e-5 (10 min) |
| grain of 0.2 mm | the series join against the exact join of an order 1.32, within 15 %, the user's (Stage 1418, below) | at rest 0.26 of G (exact 0.23, 11 %); 0.3 W/kg 0.77 (0.73, 6 %) |
| breeding | the row to Miller and Rawlings' law through its declared numbers, within 10 % (not an independent measurement) | 1218 against 1215 at 1 %; 4140 against 4172 at 2 % |

The engine's S_a − 1 at Miller and Rawlings' literal σ is 0.810 σ (the activity coefficients), taken from the engine
at each σ as `test_alum.cpp` does. The model's saturation at 30 °C is 4.540 mol/kg (the table's 4.47).

## Records

Saltpetre is in: the puzzles `two_small_cups`, `cold_without_ice`, `pink_saved`, `one_burner`, `too_little_water`,
`blue_no_base`, `chalk_off_rust`, `two_in_one`, `hot_without_fire`, `pink_washed`; the benches `iodine_clock`,
`entropy`, `nernst`; `bench/verify/` `solubility.points`, `alum.points`, `entropy.readings`; and the tests
`test_solubility`, `test_volumes_mixing`, `test_soluble_salts`, `test_column_lab`, `test_names`, `test_puzzles`,
`test_puzzles_1276`, `test_puzzles_1301`, `test_puzzles_1312`. Its solubility and thermodynamics are unchanged; only
its crystals' growth and breeding move. None of these records moved: the branch gate's golden comparison on 179af2341 (run 51791810151) held them all.

## Puzzles 24, 25 and 28

A look only, after the model was fixed and approved: never fitted (benches as the walkthrough's, scratch, not committed).

| puzzle | run | saltpetre out |
|---|---|---|
| 24 | 40 g of water, 12.5 g, 0.3 g of grains in 300, a 1000 mL ice bath, still | 0.47, 0.70, 0.95, 1.22, 1.50, 1.78 g at 10 to 60 min |
| 24 | the same, stirred | 6.26 g at 10 min, 7.25 at 20, 7.58 at 40 |
| 25 | 50 mL cup, no grain, a 250 mL ice bath, still | 2e-5, 0.001, 0.005, 0.013, 0.026, 0.046 g at 10 to 60 min |
| 25 | the same, stirred from 5 min, unseeded | 0 at 150 s, 2.6 g at 300 s, 5.5 at 450, 6.0 at 600 |
| 25 | the saltpetre's pinch (0.1 g in 1000), stirred | 6.5 g at 150 s, 7.0 at 600, 7.2 at 900 |
| 28 | 22 g of saltpetre and 10 g of salt in 40 g of water from 65 C into ice, a grain, stirred | 12.6 g at 150 s, 14.5 at 900; no salt |

28 fills; 24 fills stirred (its text, to Puzzle); 25's riddle holds still but a stirred unseeded cup crashes from
the shared row's first specks (S about 2.3 at 0 °C): put to Chem (whether physical: saltpetre's own first crystals
are still the stand-in's) and Puzzle (the riddle told still). The row was not touched.

That the stirred unseeded cup fills is expected, now with a source in place of Chem's first, unsourced judgement: the
laser-induced shockwave paper (ACS Omega 2022, PMC9631718, open, facts only) took KNO₃ at S = 1.32 ± 0.05 as "the
threshold for spontaneous crystallization at room temperature" and saw crystals of 40 to 1600 µm within 12 min,
unseeded (stirring not stated). Puzzle 25's full cup, S about 2.3 at 0 °C, lies far past it. A threshold at room
temperature, not a rate at 0 °C: it does not test the 150 to 300 s. What is a stand-in is the time of the **first
speck**: the shared row's 0.3269 and 3.109 are not KNO₃'s; what follows it (Miller and Rawlings' breeding and growth) is
sourced. **Open (Chem's)**: KNO₃'s own first crystals (a measured metastable width or induction time), held as its own
gate. By the same source, a cup left **still** at S 2.3, or at the 8 g fill's S about 1.5, should not stay clear for an
hour either: the still-cup and 8 g riddles are the game's behaviour with the stand-in's first speck, and may change when
KNO₃ has its own nucleation (Puzzle told).

The grain join is reported, with no limit: a 15 % was first chosen after its first run read 11 % and 6 % (it first
held 50 %), and a limit set after its numbers is the user's word (the inbox on q1428, option b). The series join cannot
exceed the surface step (checked). The user approved 15 % (q1428, 2026-12-25): Stage 1418 holds it there.