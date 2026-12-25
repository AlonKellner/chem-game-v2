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
| Carbon dioxide | 167 | 1.184 | 1.233 | −4 % | 4.2 % |
| Hydrogen | 40 | 0.284 | 0.264 | +8 % | 10.8 % |
| Helium | 63 | 0.447 | 0.372 | +20 % | not checked |
| Unknown (methane) | 102 | 0.723 | 0.744 | −3 % | |

The unknown's molar mass, 28.96 (t_X / t_air)², is 15.2 g/mol against methane's 16.04 (−5 %; tolerance 18.6 %).

**Why Graham's law is only rough here** (said on the card): the hole is a channel 0.069 mm wide and 0.10 mm long, not a
hole in a plate of no thickness. Part of the weight's push goes to the gas's speed (its molar mass), part to friction
(its viscosity). Helium is light but more viscous than air, so it comes out furthest from √M. No engine constant or
data value was changed to fit. Stage 780 holds the law itself to Buckingham and Edwards' times for hydrogen and carbon
dioxide; helium and methane at this hole are not held to a measurement.

### Tolerances set from the source, not the engine (inbox request 521)

The first tolerances (12, 8, 25 and 12 %) were set after seeing the engine's numbers, a loosened limit, and were
rejected. Each is now Buckingham and Edwards' departure from Graham at orifice No. 28 plus the pupil's timing
resolution (1 s in each of the two times; the times' sizes are the resolution's only use of the lab):

| Row | Buckingham and Edwards' departure | Resolution | Tolerance |
|---|---|---|---|
| Hydrogen | t'/t 0.318 to 0.314 for their gas with 1.6 % O2; Graham √(2.496 / 28.96) = 0.2936: +7.6 % | 1/40 + 1/141 = 3.2 % | 10.8 % |
| Carbon dioxide | t'/t 1.193 to 1.202; Graham 1.2328: −2.9 % | 1/167 + 1/141 = 1.3 % | 4.2 % |
| Unknown's molar mass | the larger, 7.6 %, doubled by the square: 15.2 % | 2 × (1/102 + 1/141) = 3.4 % | 18.6 % |

Helium has no numeric row: no measurement holds it at a pinhole. The pupil works out its ratio unchecked, and a
choices row asks why Graham's law holds only roughly. GAME_SPEC §20 `effusion_unmeasured_gases` declares helium's and
methane's flow as held to no measurement.

## 3. Found on the way

Stage 780's syringe lost its pinhole when uncapped at pressure, and when taken from the supplies: it emptied in under
10 s. Fixed on stage-780 (an edge with a conduit is made with it).

## 4. Tests

- `test_first_year_effusion.cpp`: followed strict, the order of the times and each report number within its tolerance and both choices answered;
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
| 4 | Sign-off | the inbox, on the user's behalf, 2026-12-23 (inbox request 530) |
