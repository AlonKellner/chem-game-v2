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

The two sessions stay within their instruments' resolution (the most: demo 0.51 of one, pressure 0.58). Of the
experiments' golden records, checked on the runners against the records before this stage:

- **No experiment's own answer moves beyond its resolution.** The most is `freezing_ideal`'s lowest temperature of the
  real water before it freezes, -9.54 to -9.84 C, half of its resolution (0.6 K). The next is 0.02 of one
  (`mountain`'s boiling point, 89.65 to 89.63 C). Every experiment is still played to its end, strictly and as a person.
- **Ten experiments have other readings beyond their resolution** (listed for the user, Stage 597). The largest of each:

| Experiment | Reading | Before | Now | Resolutions |
|---|---|---|---|---|
| boiling | the beaker's water, g | 193.62 | 193.88 | 26.0 |
| alum | the bath's ice, g | 29.71 | 29.95 | 24.2 |
| freezing_point | the bath's ice, g | 22.55 | 22.72 | 17.2 |
| | the water's tube, frozen through, C | -4.65 | -3.43 | 12.2 |
| ammine | the bath's water, g | 89.61 | 89.67 | 6.1 |
| magnesium_oxide | the crucible while it dries, C | 400.8 | 400.2 | 5.5 |
| freezing_ideal | the bath's ice, g | 62.14 | 62.16 | 2.8 |
| mixtures | the bath's water, g | 140.62 | 140.64 | 1.9 |
| boiling_point | the solution's water, g | 86.52 | 86.53 | 1.5 |
| mountain | the beaker's water, g | 198.62 | 198.64 | 1.5 |
| vacuum | a warning's time, s | 3388.9 | 3390.2 | 1.4 |

  They are what heat brings through water and air: how much ice melts, how much water boils off, how fast a thing cools.
  A gram is read to 0.01 g, so a small share of a bath is many resolutions.

**Which property moved each** (measured: one old property at a time put back into the new tables, each of the ten played
again; what is left over is the properties acting together):

| Experiment, reading | The move | Water's conductivity | Water's viscosity | Water's expansion | Air |
|---|---|---|---|---|---|
| boiling, water left | +0.260 g | **+0.284** | 0.000 | 0.000 | -0.023 |
| alum, bath's ice | +0.242 g | +0.095 | under 0.01 | +0.046 | **+0.103** |
| freezing_point, bath's ice | +0.172 g | **+0.133** | -0.010 | +0.007 | +0.017 |
| freezing_point, frozen tube | +1.22 C | **+1.05** | -0.04 | +0.16 | under 0.1 |
| ammine, bath's water | +0.061 g | +0.027 | under 0.01 | **+0.046** | under 0.01 |
| freezing_ideal, bath's ice | +0.028 g | +0.022 | +0.001 | -0.005 | **+0.039** |
| mixtures, bath's water | +0.019 g | -0.003 | 0.000 | -0.001 | **+0.018** |
| boiling_point, solution's water | +0.015 g | +0.001 | 0.000 | 0.000 | **+0.014** |
| mountain, water left | +0.015 g | 0.000 | 0.000 | 0.000 | **+0.015** |
| vacuum, a warning's time | +1.4 s | +0.1 | 0.0 | -0.1 | **+1.4** |

The new values against the old: water's conductivity 1.0 % lower at 0 C, 0.7 % at 2 C, 0.5 % at 67 C, 0.3 % at 100 C;
its viscosity up to 0.5 % lower; its expansion 2 % higher at 12 C and 5.5 % at 7 C, near where it is nought (4 C); air's
heat capacity 0.3 % lower at 250 K and 0.1 % at 300 K, its conductivity 0.1 to 0.2 % lower from 250 to 400 K.

- `boiling` and `magnesium_oxide` are read when their step ends, and an event ends it. `boiling`'s ends as the bubbles
  reach 5 cm: that comes with 0.26 g less boiled away.
- `magnesium_oxide`'s crucible (400.8 to 400.2 C) is not a cause's size: its step ends once it is past 400 C, and the
  reading is how far past it was when next looked at. With one old property back it reads from 400.0 to 417.1 C.

## 4. Walked for SM1

The ten experiments of §3 on 376ae72b8 (run/stage-675/80cc7d73d, GitHub run 50882776465); the other 83 left to main's
daily walk (the inbox, 2026-12-21). Every row but one stands on main as it was: each reads the same in main's own walks
(Stage 661's of 93, on 821404c62, and those since), and alum's step 18 crucible (19.1 against its record's 10.2) has read
19.1 in every walk of main since Stage 588.

**The one row 675 brings:** freezing_ideal, step 8 ("Below 0 C, still liquid"), the bath in the ideal lab, at the lab's
104.93 s: 8.6 by eye, 2 tiles, in one of the lab's steps. Not the tables' own: Stage 650's lift.

- When the bath's crushed ice comes off its floor, Stage 650 draws it rising over some 25 pictures, a fixed share of its
  volume each (`Lift::share`, one pixel over the depth it rises through). What is left on the floor is drawn as a heap,
  and a heap's height goes with the cube root of its volume: the last picture's share takes away a heap of 2.0 mL,
  1.25 cm high, at once. The stirrer's vortex stood on it; it reaches the floor in the same step (its depth 2.71 to
  3.95 cm) and the liquid's level round it rises 0.26 cm. Traced (`slabs_of`, the scene's lies 15 to 27, the walk's
  `LAB_SMOOTH_STUDY`).
- With the old tables back (in a probe, the same tree) the same lift leaves up to 2.5 mL for its last picture in some of
  the walk's replays and the walk finds no row: how much is left for the last picture goes with the steps' timing, which
  675's tables move by a little. The row is Stage 650's share, met by 675's timing.
- Stage 683 (Wall's, the fifth body on a line of sight) does not remove it: walked with 683 merged, the row stands as it is.

The fix belongs to Stage 650's law, not to these tables: the share a picture may move bounded by the heap's height left
on the floor, not by its volume alone (its last centimetre drawn over some seven pictures more). Proposed as a stage of
its own (the inbox's call).

## 5. Phases

| Phase | What | State |
|---|---|---|
| 675.1 | The tool, its check values, the rows, the entries | Done |
| 675.2 | The records, and which property moved each | Done |
| 675.3 | The commit gate (engine-free: 1,658 entries on 376ae72b8); `chem_tests` under ASan not needed (no kernel code changes) | Done |
| 675.4 | The ten experiments of §3 walked for SM1 (the other 83 left to main's daily walk; the inbox, 2026-12-21): one row new (§4), Stage 650's | Done |
| 675.5 | The sign-off: the inbox, on the user's behalf (request 153, option A): the new row stands as a known row on main, owned by the lift's fix stage, which comes next; air's heat capacity declared in §20 | Done |
