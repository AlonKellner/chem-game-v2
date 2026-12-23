# TDD 843: Graham's law, gases effuse through a pinhole (Stage 843)

A first-year experiment of T-Y1 (`docs/roadmap/EXPERIMENTS_FIRST_YEAR.md`, row 31, its effusion part; diffusion in air
with HCl and NH3 is not built). GAME_SPEC §13. On Stage 780's pinhole and weighted syringe.

**What moves:** no kernel or lab code. A new experiment (`effusion`).

## 1. The bench and the procedure

- Five 100 mL gas syringes, capped, each with `pinhole_28` on its nozzle and 1000 g on its plunger: air (79 % N2,
  21 % O2), carbon dioxide, hydrogen, helium and an unknown gas X (methane). Capped, each plunger rests near 90 mL at
  112.7 kPa. Seed 843. Helium stays in its syringe: it leaves only by the pinhole.
- Each plunger is logged every second, the five caps come off, and once all are below 30 mL the logs are stopped (five
  logs a second would fill the notebook's 2000 entries in under 7 minutes).
- A time is `x_below(time, ID.plunger_ml, 30) - x_below(time, ID.plunger_ml, 80)`.

## 2. What the engine gives

Measured with the syringes started open, 80 to 30 mL:

| Gas | Seconds | Over air's | Graham, √(M / 28.96) | Difference | Tolerance |
|---|---|---|---|---|---|
| Air | 141 | 1 | 1 | | |
| Carbon dioxide | 167 | 1.184 | 1.233 | −4 % | 8 % |
| Hydrogen | 40 | 0.284 | 0.264 | +8 % | 12 % |
| Helium | 63 | 0.447 | 0.372 | +20 % | 25 % |
| Unknown (methane) | 102 | 0.723 | 0.744 | −3 % | |

The unknown's molar mass, 28.96 (t_X / t_air)², is 15.2 g/mol against methane's 16.04 (−5 %; tolerance 12 %).

**Why Graham's law is only rough here** (said on the card): the hole is a channel 0.069 mm wide and 0.10 mm long, not a
hole in a plate of no thickness. Part of the weight's push goes to the gas's speed (its molar mass), part to friction
(its viscosity). Helium is light but more viscous than air, so it comes out furthest from √M. No engine constant or
data value was changed to fit. Stage 780 holds the law itself to Buckingham and Edwards' times for hydrogen and carbon
dioxide; helium and methane at this hole are not held to a measurement.

## 3. Found on the way

Stage 780's syringe lost its pinhole when uncapped at pressure, and when taken from the supplies: it emptied in under
10 s. Fixed on stage-780 (an edge with a conduit is made with it).

## 4. Tests

- `test_first_year_effusion.cpp`: followed strict, the order of the times and each report number within its tolerance;
  played as a person, strict; followed free.
- `chem_tool verify effusion --modes strict,person,free`.
- The notebook's expressions have no power: the molar mass's answer squares its ratio by a product.
- ctest `data_sources`.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | Bench, tutorial, experiments.json and sources entries | done |
| 2 | Tests, verify in three modes (run 51228166401: 3 tests pass, verify ok at 201 s of lab time in each mode) | done |
| 3 | Records (`make records`) | not done |
| 4 | Sign-off | not asked |
