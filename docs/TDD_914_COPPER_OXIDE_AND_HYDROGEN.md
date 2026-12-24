# TDD 914: hot copper oxide gives its oxygen to hydrogen

| Phase | State |
|---|---|
| The law, its data, its tests | done |
| Records | none of its own; the lists' layout alone |
| A bench that shows it | another stage (Year1) |

## 1. What it is

- `copper_oxide_reduction` (`data/reactions.json`), by a new law, `autocatalytic` (`native/core/src/rate_autocatalytic.cpp`, GAME_SPEC §7).
- Source and what was left aside: `docs/DATA_SOURCES.md`, "Copper oxide and hydrogen (Stage 914)". What it leaves out:
  `copper_oxide_reduction_rate`, GAME_SPEC §20.
- Two choices (inbox request 564, A and A): how far the oxide has gone is read from the copper beside it, with no new state in a
  cell; and the crushed wire's constants, the nearest to a bottle of black powder.

## 2. Against the measurement

From a tenth reduced to nine tenths, in a mole of hydrogen; the limit, 25 %, was set before the first run:

| | Measured (Table 4), min | The game, min | Ratio |
|---|---|---|---|
| 112 °C | 287 | 259 | 0.90 |
| 148 °C | 55.1 | 68.7 | 1.25 |
| 190 °C | 21.9 | 18.9 | 0.87 |
| 216 °C | 9.29 | 9.53 | 1.03 |

These are the constants the line was drawn through: the check is of the law and the line, not a blind one. Their own drawn curve for this
oxide at 148 °C, read by eye, runs up to 0.14 behind their law in its first half, as the wait before 3 % would have it.

## 3. A mistake on the way

The law first told the step its rate as it stood. Its extent is exact already, and the step's trapezoid (`close_rates`) added the
speeding up again: 0.62 reduced against 0.52 in 300 s steps. It now tells its constant alone, as the first order does: 0.5202 in steps of
5 s, of 300 s, and by hand.
