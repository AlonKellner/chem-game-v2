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

The same flare, lid on, off for 30 s and on for 30 s; its worst reading against steps of 1/1920 s, in resolutions:

| | 1/480 s | 1/240 s | 1/120 s | guided |
|---|---|---|---|---|
| Stage 497 | 115 | 280 | 639 | 285 |
| The burned gas solved, and what it displaces | 33.6 | 84.5 | 175 | 53.5 |
| And what the last step brought, burned in it too | 8.3 | 27.6 | 69.2 | 31.8 |
| And a last quantum left read as all burned (kept) | 0.9 | 12.5 | 29.9 | 14.1 |

All head for the same limit, 1,432 °C. The second line alone made the lidded crucible, heated 80 s, worse: 6.5 resolutions
guided where Stage 497 gave 1.4. CI's gate found it (Stage 497's own test). With the third it is 1.6 again, and what had
been left of the flare's error, 6 K at 1/240 s, went with it.

Two other suspects, measured and cleared: the burning's heat all at the step's start (Stage 483's source in every cell:
246 at 1/240 s), and the pressure the exchange reads (the room's throughout).

## 3. The rule (§11)

`Simulation::burned_in`, for each end of an exchange whose rated reactions burned a gas in the step: the gas is held by
the mouth and the burning over the step, `n′ = r (x_out − n / N) − k n`, from what the cell held before the burning. `k`
is the burning's own: what it left is `e^(−kh)` of what there was (its last quantum left is all of it burned: the logarithm
would say how many quanta there were, not how fast they burned). What crosses is the mouth's part, `∫ r (x_out − n / N) dt`,
in closed form.

What the cell held before the burning is more than the two together keep it at: what came in the last step burned in
none of it. At a steady burning that is by just `kh / (1 − e^(−kh))`, and the solve begins from the cell without it.

What that adds to the plain exchange displaces as many moles of the gas the cell holds, each gas by its
share of it: a mouth's two streams are one volume.

A gas never crosses against its fraction, nor past equal fractions (E1): what the burning adds may stop it, not turn it,
nor carry it further than the exchange itself could. (Each was met: the spirit lamp's zone, its nitrogen thinner than
the room's, sent some out uphill; alum's nitrogen crossed past equal. The lab stopped on both.)

## 4. Tests

- `test_exchange.cpp`, "magnesium hot under an open mouth burns the oxygen the mouth brings, at any step" (Stage 507): a
  30 mL cell held at 1600 K, its mouth's rate known, so the oxygen's crossing is worked out by hand, `c Q x_O₂` at the
  room's pressure. A share of it, with E1 checked on every step:

  | Step | 1/960 s | 1/240 s | 1/60 s | 1/20 s |
  |---|---|---|---|---|
  | Before | 0.994 | 0.975 | 0.903 | 0.730 |
  | Now | 0.999 | 0.999 | 0.997 | 0.988 |
- `test_converge.cpp`, "magnesium flaring in an opened crucible burns the air its mouth brings as it comes, at any step"
  (Stage 507): against 1/480 s, 35.7 resolutions at 1/120 s (328 before) and 38.1 guided (140 before).
- `test_spirit.cpp`: the lamp's zone alone stands at 2196.10 K (2196.09 before; its calibration stands).

## 5. Records

Every experiment's strict run against its golden record, on the runners: 72 the same, 6 within resolution, 1 beyond.

| Experiment | Most moved, of its resolution |
|---|---|
| partial_molar_volume, mixtures | 0.000002 |
| combustion_ideal | 0.0043 |
| combustion | 0.0077 |
| ammine | 0.32 |
| alum | 0.42 |
| **magnesium_oxide** | **175** |

Magnesium oxide, its readings beyond (the crucible's temperature alone):

| Reading | Recorded | Now |
|---|---|---|
| The crucible after the flare | 2,893.8 °C | 2,911.3 °C |
| The crucible, the nitride burned | 1,653.9 °C | 1,660.5 °C |
| The crucible dried | 423.843 °C | 423.844 °C (within) |

It moves towards the converged answer. The same flare in `data/converge/magnesium_oxide.json`, as the lid goes back: guided
2,864 °C before and 2,884.5 °C now; at 1/960 s 2,884 °C before and 2,888.7 °C now.

## 6. Open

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
| P5 | The user's approval of magnesium oxide's record (2026-12-15); records made again | done |
| P6 | The user's look and sign-off (2026-12-15) | done |
