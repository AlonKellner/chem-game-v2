# TDD 507: a gas burned as its mouth brings it

GAME_SPEC §11 (a vessel's mouth); R-CORE-1 (every process consistent at any step). Found in Stage 497 (its TDD's §6).

## 1. What depended on the step

`data/converge/magnesium_oxide.json`: magnesium lit in a crucible, its lid lifted to let it flare, then back. Ten seconds
after the lid is back, at fixed steps of 1/240, 1/480, 1/960 and 1/1920 s, the crucible read 1463.7, 1447.3, 1439.5 and
1435.7 °C: first order in the step, towards some 1,432 °C. The guide's least step is 1/240 s, so every guided run carried
it. The flare burned too slowly, burned out later, and a crucible cooling at 75 K/s reads a delay of 0.4 s as 30 K.

## 2. The cause

A step reacts first and exchanges after. The flare burns all the oxygen it holds in any step, so the exchange began each
time from a cell with none and filled it by `1 − e^(−l)` of the way to the room's air, `l = r h / N` (6 /s here: 2.5 % at
1/240 s): an inflow falling as the cell fills, though what comes is burned as it comes and the cell never fills. And the
nitrogen the oxygen displaces left as slowly, so the refill to the room's pressure brought less air.

| `converge`, worst (resolutions, against 1/960 s) | 1/480 s | 1/240 s | guided |
|---|---|---|---|
| Stage 497 | 77.8 | 243 | 247 |
| The burned gas alone | 33.8 | 70.7 | 117 |
| And what it displaces (kept) | 21.1 | 72.0 | 79.4 |

All head for the same limit: at 1/960 s 1439.5, 1435.9 and 1434.8 °C.

Two other suspects, measured and cleared: the burning's heat all at the step's start (Stage 483's source in every cell:
246 at 1/240 s), and the pressure the exchange reads (the room's throughout).

## 3. The rule (§11)

`Simulation::burned_in`, for each end of an exchange whose rated reactions burned a gas in the step: the gas is held by
the mouth and the burning over the step, `n′ = r (x_out − n / N) − k n`, from what the cell held before the burning. `k`
is the burning's own: what it left is `e^(−kh)` of what there was. What crosses is the mouth's part, `∫ r (x_out − n / N) dt`,
in closed form. What that adds to the plain exchange displaces as many moles of the gas the cell holds, each gas by its
share of it: a mouth's two streams are one volume.

A gas never crosses against its fraction, nor past equal fractions (E1): what the burning adds may stop it, not turn it,
nor carry it further than the exchange itself could. (Each was met: the spirit lamp's zone, its nitrogen thinner than
the room's, sent some out uphill; alum's nitrogen crossed past equal. The lab stopped on both.)

## 4. Tests

- `test_exchange.cpp`, "magnesium hot under an open mouth burns the oxygen the mouth brings, at any step" (Stage 507): a
  30 mL cell held at 1600 K, its mouth's rate known, so the oxygen's crossing is worked out by hand, `c Q x_O₂`. A share
  of it, with E1 checked on every step:

  | Step | 1/960 s | 1/240 s | 1/60 s | 1/20 s |
  |---|---|---|---|---|
  | Before | 0.995 | 0.982 | 0.925 | 0.774 |
  | Now | 0.999 | 0.999 | 0.998 | 0.990 |
- `test_converge.cpp`, "magnesium flaring in an opened crucible burns the air its mouth brings as it comes, at any step"
  (Stage 507): against 1/480 s, 115 resolutions at 1/120 s (328 before) and 61.2 guided (140 before).
- `test_spirit.cpp`: the lamp's zone alone stands at 2195.4 K (2196.09 before; its calibration stands).

## 5. Records

Every experiment's strict run against its golden record, on the runners: 72 the same, 6 within resolution, 1 beyond.

| Experiment | Most moved, of its resolution |
|---|---|
| partial_molar_volume, mixtures | 0.000002 |
| combustion_ideal | 0.0031 |
| combustion | 0.0074 |
| ammine | 0.32 |
| alum | 0.41 |
| **magnesium_oxide** | **141** |

Magnesium oxide, its readings beyond (the crucible's temperature alone; the oxide and the nitride weigh what they did):

| Reading | Recorded | Now |
|---|---|---|
| The crucible after the flare | 2,893.8 °C | 2,908.0 °C |
| The crucible, the nitride burned | 1,653.9 °C | 1,658.6 °C |
| The crucible dried | 423.843 °C | 423.844 °C (within) |

It moves towards the converged answer. The same flare in `data/converge/magnesium_oxide.json`, as the lid goes back: guided
2,864 °C before and 2,879 °C now; at 1/960 s 2,884 °C before and 2,887 °C now.

## 6. Open

- The steady flare is still some 6 K off at 1/240 s, first order, its cause not found.
- The ignition itself, a runaway of some 1,000 K in a second, shifts by some hundredths of a second with the step (2 s
  after the lid is lifted: 14 K at 1/480 s).
- A gas a rated reaction **makes** has the same split the other way (it is all there before the exchange begins). Not
  measured here.

## Phases

| Phase | What | State |
|---|---|---|
| P1 | The cause: three suspects measured | done |
| P2 | `burned_in`; E1 | done |
| P3 | The test; docs | done |
| P4 | Every golden on the runners | done |
| P5 | The user's approval of what moved beyond resolution; records | waiting |
| P6 | The user's look and sign-off | waiting |
