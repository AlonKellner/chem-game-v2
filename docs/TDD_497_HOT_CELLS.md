# TDD 497: magnesium's pace, the temperature a hot cell may change by in a step

GAME_SPEC §3 (the guide); R-CORE-1 (pace). After Stage 483 the slowest experiment by its steps: magnesium_oxide, 12,562
steps at 100x, up to 2,199 a sample.

## 1. What held it

`CHEM_GUIDE_TRACE=1 chem_tool pace magnesium_oxide -v`: the crucible's temperature (note −1), in 740 of 740 steps a
sample as it heats, 2,081 of 2,199 from the flare to the last nitride, 1,693 of 1,721 as it cools. The guide lets a
cell whose matter changes move 0.5 K a step, whatever its temperature. From 2,900 °C the crucible cools at some 75 K/s,
so its step stood at 1/190 s.

0.5 K was calibrated (Stage 117) on the converge scenarios, whose hottest cell is boiling water. What a change of
temperature does to a rate or a balance goes as the change of 1 / T (Arrhenius, van 't Hoff): at 3,170 K, 0.5 K is a
seventieth of what it is at 373 K.

## 2. The rule (§3)

Up to 373.15 K (`GUIDE_KELVIN_AT`) the limit is 0.5 K as it was. Above, it is what makes the change of 1 / T that 0.5 K
makes there: 0.5 K × (T / 373.15)², 3.6 K at 1,000 K and 36 K (1.1 % of T) at 3,170 K. The other limits stand: a rate's
driver 2 % of itself, a species' share, the hidden heat.

## 3. What was tried

Magnesium_oxide at 100x, and every golden record that moved beyond its resolution (the runners' strict runs):

| The limit | Steps | Beyond resolution |
|---|---|---|
| 0.5 K | 12,562 | |
| × T / 298 K | 7,280 | copper_cycle 200, vacuum 9.99, magnesium_oxide 7.98, torricelli 2.12 |
| × (T / 298 K)² | 5,758 | vacuum 171, magnesium_oxide 18.4, copper_cycle 16.4 |
| × (T / 373 K)² above 373 K (kept) | 6,452 | §5 |

From 298 K the limit loosened in warm water, where 0.5 K was calibrated and where it gains next to nothing.

`data/converge/magnesium_oxide.json` (new): the ribbon heated under its lid, opened to flare, shut, burned out, cooled.
Guided, on its first minute and a half against 1/240 s: 10,714 steps and 15 resolutions before, 7,657 and 4.8 now; the
whole case against 1/960 s: 12,651 steps and 258 before, 8,286 and 247 now (§6 says why both are so far).

## 4. Tests

`test_converge.cpp`, "a crucible of magnesium heated, opened to flare and shut again, in guided steps" (Stage 497): its
steps and its distance from 1/240 s, both failing under the old rule.

## 5. Records

Every golden on the runners: 71 the same, digest for digest; within resolution alum 0.015, carbonate 0.116, demo 0.29,
hydrate 0.118, vapour 2.4e-5; the sessions demo 0.29 and pressure 0.389 (made again); two beyond, approved by the user (2026-12-15) and made again:

| Experiment | Reading | Record | Now | Resolutions |
|---|---|---|---|---|
| magnesium_oxide | crucible, dried (steps 17, 18) | 422.92 °C | 423.84 °C | 9.22 |
| | crucible, the flare over (10, 11) | 2894.33 °C | 2893.84 °C | 4.95 |
| | crucible, the nitride burned (12, 13) | 1653.57 °C | 1653.91 °C | 3.37 |
| vacuum | flask's water, the stopper popped (15, 16) | 97.518 g | 97.330 g | 18.8 |

**Vacuum was a coin toss, on main too.** Its last step ended as the stopper popped, off a flask at 109.5 °C under
pressure, and its readings fell before or after the step in which 1.7 g of the water flashes to steam and leaves it at
100.4 °C. Main's own limits times 0.97 gave 109.45 °C and 99.22 g (171 resolutions), as this stage's rule did (170.5);
up to the pop every reading agrees to 0.001 of a resolution. The step now waits for the water back under 101 °C
(`data/tutorials/vacuum.json`), and the flask reads 100.4 °C either way. What is left is the water boiled off from the
pop to the reading: with main's rule and limits times 0.1 to 1.03, up to 16.4 resolutions (0.16 g).

### Pace (`data/pace.json`)

| | Steps | Most a sample | Worst (lab s / CPU s) |
|---|---|---|---|
| magnesium_oxide, 10x | 14,889 → 8,876 | 2,199 → 1,180 | 45.1 → 65.5 |
| magnesium_oxide, 100x | 12,562 → 6,452 | 2,199 → 1,180 | 46.9 → 73.4 |

Alum's parts are recorded again from its new record's points. Shares: no record moved past them.

## 6. Open

- **The flare depends on the step, on main as here.** Ten seconds after the lid is back, the crucible reads 1463.7,
  1447.3, 1439.5 and 1435.7 °C at steps of 1/240, 1/480, 1/960 and 1/1920 s: first order, towards some 1,432 °C. The
  likely cause (not yet tested): `react()` uses up the crucible's oxygen, then the mouth's exchange fills it from
  nothing as though none burned meanwhile, `(1 − e^(−λh)) / λ` of what a gas burned as it comes would draw, so a long
  step burns a little too slowly and burns out later. A cell cooling at 75 K/s reads 0.4 s as 30 K. The guide's least
  step is 1/240 s, so every guided run carries it.
- Stage 483's "converged" runs (`LAB_GUIDE_SCALE=0.1`) cannot go under that least step either: for magnesium_oxide they
  say how far the guide is from 1/240 s, not from the truth.
- The hidden heat holds most of what is left.

## Phases

| Phase | What | State |
|---|---|---|
| P1 | Traced; the converge case | done |
| P2 | The limit by T, by T², from 298 K and from 373 K | done |
| P3 | The test; docs | done |
| P4 | Every golden on the runners; the user's approval of what moved beyond resolution | done (2026-12-15) |
| P5 | Records, pace | done |
| P6 | The user's look and sign-off | done (2026-12-15) |
