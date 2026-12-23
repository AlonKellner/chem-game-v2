# TDD 692: a wall's vapour heat answers inside the step (Stage 692)

Found beside Stage 670 (T-CORE-17): the dew bench (`data/benches/dew.json`), left in waits of one hour, broke the entropy
law (T2) in one step. The inbox, on the user's behalf (2026-12-21): look at it beside the supply lab's edge (T-CORE-18);
never move the check's limit; one way for every wall that exchanges with a gas or a liquid inside the step, Stage 441's
case for a vessel's own liquid a part of it and not a second path; readings it moves at ordinary speeds are a finding to
show; a test in the long tier that runs the bench long enough in one-hour waits, and a few others, saying how many.

**Status: built.**

| Phase | What | Status |
|---|---|---|
| 692.1 | A test that fails today: a wet wall in open air stepped an hour at a time (kernel) | Done (§1) |
| 692.2 | The faces' vapour as links of the heat solve, about each cell's mean over the step (kernel) | Done (§2) |
| 692.3 | T1 reads a cell's end with its vapour's heat, and the vapour's dew point among its extremes | Done (§3) |
| 692.4 | A day in one-hour waits: the dew bench and nine others in the long tier; all 104 benches by hand | Done (§4) |
| 692.5 | The centrifuge's windage read where its hour no longer depends on the step (the inbox, question 160) | Done (§5) |
| 692.7 | The Exchange at the pressure and gas the solve planned its faces at (the ultracentrifuge's two days, on main) | Done (§9) |
| 692.8 | Its cost: a face's vapour weighed only where it can move (a dry entry over the dew point at its face's coldest dry knot is not), each face's wall read once in `list_faces`; alum's pace taken at +8.9 % instructions (the user, 2026-12-23, inbox q476 A). Battery's pace, 3.07x its record on main itself, is main's (Stage 704; Stage 909 its cure): not written here | Done |
| 692.6 | Records; the sanitizers; the cost | §6, §7 done; chem_tests under ASan and UBSan passed on 7a46e38dd (run 50959805855) |

## 1. Why the entropy fell

A wall's face takes a vapour over its saturation at the wall's temperature and gives back its dew under it
(`deposit_on_walls`, Stage 425; Stage 441 a liquid's; Stage 591 at 32 knots). That ran in the Exchange, after the heat
solve, and moved the whole step's vapour at the temperature the wall had then. Its latent heat came into the wall after the
solve had settled the wall's temperature with its neighbours: explicit. A wall's dew of a few milligrams on a few joules a
kelvin of glass takes its latent heat in seconds, so a step past some 700 s carried the wall past where the vapour and the
heat balance, and further back each step: the frosted beaker's dry wall in the dew bench went 291.8, 289.3, 293.8, 287.2,
297.9, 276.6 K in steps of 530 to 920 s, and the world's entropy fell (0.023 J/K at 670, 0.051 at 591 and 653, 0.0013
before 591, in its twelfth hour). Stage 441 had bounded one case (a gas its own liquid holds, `to_balance`); a wall to the
room's air or to a gas with no liquid had none.

Its test (`test_cold_deposits.cpp`, "a wet wall in open air dries at its wet bulb whatever the step"): a plate of 0.5 mol
of glass and 5 mol of water in 1000 mol of air at half its saturation, 0.1 W/K to it, for 8 h in steps of 2, 60, 600 and
3600 s, from 283, 293 and 303 K. Before: at 3600 s the entropy fell (0.96 J/K), 766 mmol dried where 2 s steps dry 524, the
wall swung between 269 and 281 K; at 600 s it dried 6 % too much. Now: 521.8 against 524.1 mmol at 3600 s (588.0 against
593.4 from 303 K), the wall within 0.07 K of itself over the run's second half, every law held; and 0.02 mol dries out
within an hour's step and the wall comes back to the room, never past it.

## 2. The faces' vapour in the heat solve

About a temperature the amount a wall holds its gas at is a straight line: held(T) + s (T' - T), its slope s = held L /
(R T^2) (Clausius and Clapeyron). What a face takes, k (n - held), L of heat a mole, is then a heat down a conductance, and
the heat solve takes it with every other (`plan_wall_heat`, `conduct_heat_once`):

- **To the gas's vapour**, a fixed end at its dew point, as much of it as the gas is not made over by its walls together:
  w = (1 - e^-Kh) / Kh of the face's k, K the sum of the gas's faces' (the room's air: w is 1).
- **Between two walls of one gas**, the rest: the gas carries the vapour one wall's temperature holds it over to the other
  (k_i k_j / K (1 - w), at the two slopes' mean). Summed by cell, these are products of each cell's sums: no pair of
  knots is visited.
- **To the liquid that holds the gas** (Stage 441's case): the face's vapour is the liquid's, made up by its evaporation,
  so the link runs between the wall and the liquid's cell. `to_balance`, its cap and its cooling factor are gone: the
  solve brings the two to their balance itself, however long the step.
- **A face that would give more than lies at its knot** gives that: a heat of its own over the step.

Each link is a conductance g with an offset d (K): its heat a to b is g (T_a - T_b + d) over the step, an offset the
dew points' distance from the cells' temperatures, so the solve is the solve it was, a link more. It is solved about the
temperatures the step began at, then again about each cell's mean over the step from that solve, until the means hold to
1 % of what drives their vapour (at most six solves; a short step's means move too little to ask a second). The Exchange
then moves what each face takes or gives at its wall's mean (its knot's, as its cell's mean moves it) and the liquid's,
which is the heat the solve took. The vapour's heat itself is no edge's: the solve moves only its edges' heat, and the
Exchange moves the vapour with its enthalpy as before.

Where a liquid is too little to hold its gas for the step, and where a face gives all that lies at it, both are read about
a solve's means, not as the step began: as the step began a long step's face would give all it could, which the solve
brings to its balance long before (Stage 441's test, steps of 19 hours, holds).

## 3. What T1 reads

T1 holds a conduction's cells within their network's extremes as the heat began. A wall whose vapour the solve took ends
the conduction short of that heat, which the Exchange then moves. The trace now carries both
(`StepTrace::vapour_heat`, `dew`): T1 reads each such cell's end with its vapour's heat, and each vapour's dew point (a
fixed end's, an offset's at each of its ends, a face's heat of its own as its cell would stand with it alone) among its
network's extremes. The check's limit is as it was.

## 4. A day in hours

`test_wall_vapour_lab.cpp` (the long tier, some 40 s): the dew bench and nine others whose walls take or give water
(freezing_ideal, freezing_point, cold_finger, cold_flask, thermometer, heating_curve, alum, ammine, charles), twenty
hours each in waits of an hour, every invariant on every step. By hand, every bench of `data/benches` (104) ran so: none
broken. Main (16722d015) broke on three: dew (T2, 0.051 J/K in the eighth hour), freezing_ideal and freezing_point (T2,
0.019 J/K in the eighth).

## 5. The centrifuge's windage

Stage 468's test spins two capped 15 mL tubes at 4000 rpm for an hour; its windage (`windage_w`) was calibrated so they warm
the maker's 10 K at the guide's own steps of a minute or more. The tube's losses are explicit over each step, so its hour
depends on the step:

| Waits | 10 s | 30 s | 60 s | the guide's own (~73 s) |
|---|---|---|---|---|
| main | 9.02 K | 9.25 | 9.39 | 9.93 |
| 692 | 9.02 K | 9.27 | 9.44 | 10.53 |

The two agree to 0.001 K where the step no longer matters. A capped tube's water now gives its wall its vapour's heat
inside the step (some 46 mW, its liquid to its cooler wall), which adds to the coarse steps' error. The inbox, on the
user's behalf (question 160, A): the test reads its hour in waits of 10 s, and `windage_w` is read there: 0.582 W (0.52
before) warms them 10.00 K. No bench holds a centrifuge. What the guide's steps show a player (11.31 K in one wait of an hour, its 53 steps: 13 % more)
is roadmap row T-CORE-19, the tube's losses made implicit.

## 6. Records

Every record and session made again (`make records`, 98 minutes), compared here with Stage 680's, which this one stands
on (`make approvals` compares with main's, so its lists hold 663's, 670's and 680's moves too). 70 records moved a
reading by any amount; nine moved one beyond its resolution, listed for the user (Stage 597, land first, approve after).
The other 61 moved by under one resolution (soap 0.94 the most).

| record | its largest move | from | to | resolutions | beyond |
| --- | --- | --- | --- | --- | --- |
| ammine | the ice bath's water, steps 23 on (its ice down as much) | 159.883 g | 160.625 g | 74.2 | 92 |
| pressure (session) | the warning's time | 990.6 s | 984.0 s | 6.64 | 16 |
| bell_jar | the beaker's conductivity, step 3 | 0.07641 uS/cm | 0.07764 uS/cm | 3.23 | 4 |
| demo (session) | the flask's water | 7.3515 g | 7.3819 g | 3.05 | 17 |
| vacuum | the warning's time, step 15 | 3388.6 s | 3386.6 s | 1.98 | 4 |
| demo | the flask's temperature, step 17 | 65.017 C | 64.827 C | 1.90 | 14 |
| dumas | the flask's conductivity, step 13 | 0.000453 uS/cm | 0.000449 uS/cm | 1.78 | 2 |
| mixtures | the bath's water, step 11 | 140.6253 g | 140.6147 g | 1.06 | 1 |
| copper_cycle | the beaker's temperature, step 15 | 44.377 C | 44.273 C | 1.04 | 2 |

- **ammine**: its ice bath stands open in the room for the hour of step 22 (dry on the suction) and on. It ends with
  0.74 g more of its 300 g of ice melted, 0.25 % of it; at 2.45 kJ/g that is the heat of some 0.1 g of the room's
  vapour taken as dew on its outside. Which of the two is nearer the step-free answer is not checked here: it is part
  3's, beside the dew's empty knots. Its answer (the salt's formula from its absorbance) does not move beyond its
  resolution.
- The others are a vessel's water or temperature by grams' hundredths and tenths of a kelvin, and the warnings'
  times by seconds: what a wall takes from or gives to its air, a little different now that its heat is in the step.

`pace-parts` recorded alum's and solubility's parts again (their steps); `times-record` moved ammine's screen time
582.2 to 586.0 s and gravimetric's 438.3 to 437.0 s.

## 7. The cost

The instructions of the 72 paced experiments (Stage 676's count, as in `docs/TDD_680_WALL_PROFILE_PACE.md` §4), over
the same counts before Stage 591; the geometric mean of the 72:

| Build | The whole play | Its dearest frame | At 100x | Its dearest frame | Over a quarter dearer, by any count | Over twice |
|---|---|---|---|---|---|---|
| 680 | 0.90 | 0.90 | 0.93 | 0.95 | 1 | 0 |
| **692** | **0.97** | **0.96** | **1.02** | **1.04** | **6** | **0** |

- **It costs some 8 % more** than 680 (10 % at 100x). The dearest by 692's own share: specific_heat 1.09, 1.11, 1.25,
  1.37 of 680's (its dearest frame at 100x now 1.78 of before 591, where 680 left it at 1.42); gravimetric 1.17 to 1.34;
  activity_series 1.13 to 1.27; hydrate, ammine, carbonate and magnesium_oxide some 1.15. The cheapest (spectra,
  divider, capillary) about as they were.
- **Where it goes** (specific_heat sampled: 2,513 samples of the lab's step): the faces' saturations (`weigh_vapour`,
  `saturation_fraction` and its `log`, `exp` and `pow`) read once a pass in the heat solve and once more in
  `deposit_on_walls`, 345 samples under `conduct_heat_once` and 293 under `deposit_on_walls`; `list_faces`, made in
  both, 52. Not the passes: 90 % of specific_heat's solves hold after one, the rest after two (gravimetric's: 31 %, 0.1 %
  and 69 % after one, two and three; none needed more).
- What can be won back without moving a digest (the faces listed once a step, a face's saturation kept between the
  passes where its temperature has not moved) is pace part 3's, with specific_heat's owed frame (the inbox, 680:
  "keep specific_heat's owed until part 3 (after 692) has looked at it").

## 8. Open

- **The supply lab's edge** (T-CORE-18) is apart: unchanged by this stage. Its run fails as 663 wrote, bit for bit: with `lambda` at `1.0 *`, T1 at step 497 (cell 28
  at 298.28195 K, its network's 298.149904 to 298.280862 K); at `0.1 *`, J3 at step 777. At `0.25 *` it passes.
- **A centrifuge tube's losses** (T-CORE-19): explicit over a step, the hour warms 13 % more at the guide's own
  steps than in waits of 10 s.

## 9. The ultracentrifuge's two days (on main, 2026-12-22)

The branch's gate on its merge with main (run 51187378106) failed `analytical.5`: the haemoglobin's rest at a lower speed,
a wait of two days, broke T2 at its step 24 by 1.17e-9 J/K (its tolerance 1e-9). The merge brought no kernel or lab code
the branch had not; main's data (air's properties, the liquids') moved the numbers over the line. The cells that moved in
the step of 32,988 s: the tube's contents (cell 3, 0.49 mL of solution and its air), its glass (cell 6, its dew) and the
chamber (a reservoir at 293.15 K). The step stood within 0.002 K of its vapour's balance, so the entropy it made was a few
1e-9 J/K, and an error of the same size turned it negative.

The error: the heat solve planned the glass's dew at the tube's pressure and gas as the step began; the Exchange then moved
it at the pressure after the solve had warmed the gas by 0.011 K. A face's balance (`saturation_fraction` at the wall's
temperature, times the gas's amount) moved by 6e-11 mol, the size of the whole drive (7e-11), so the Exchange moved half
the water the solve had taken the heat for (0.0052 J of 0.0153 J) and the tube ended 0.035 K above everything it touched.
Now the solve keeps the pressure and the gas's amount it planned each gas's faces at (`wall_gas_`, no state) and the
Exchange takes them again: entry by entry, what it moves is what the solve took. The check's limit is as it was.
`analytical.*` pass; the records and sessions were made again on main with it (§6).

