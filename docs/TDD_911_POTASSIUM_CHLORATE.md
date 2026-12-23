# TDD 911: Potassium chlorate and manganese dioxide (Stage 911)

R-Y1-2, T-Y1-6: the school's oxygen, 2 KClO3 -> 2 KCl + 3 O2 with manganese dioxide as its catalyst.

## The choice

No open source prints a rate law that could be taken as it is (inbox question 561). The user (2026-12-23): "B: LGTM": the catalysed
reaction alone, a first-order law calibrated on one thesis's stretches at one temperature, its fifth run checked but not blind; how the
rate goes with the amount of dioxide a stated estimate; the chlorate alone does not come apart, said as a simplification.

## What is built

- Two solids, `potassium_chlorate` and `manganese_dioxide`, and `potassium_chlorate_decomposition`.
- A first-order law may name a solid catalyst (GAME_SPEC §7): its share of the solids' moles multiplies the constant, to a power, up to
  a full share. None there, no reaction. It stands in no term, so conservation needs nothing new.
- The lab's reaction panel says "waits for its catalyst: MnO2" where there is none.

## The numbers

`docs/DATA_SOURCES.md`, "Potassium chlorate and manganese dioxide". 63.7 kJ/mol and 268.3 /s from eight stretches, 260 to 339 °C.

| Run | °C | Minutes | From, % | Measured, % | The game, and its rate over the measured |
|---|---|---|---|---|---|
| 208 | 265 | 24 | 9 | 26 | 29 %, 1.23 |
| 208 | 331 | 24 | 37 | 79 | 81 %, 1.09 |
| 5672 | 262 | 43 | 24 | 50 | 50 %, 1.00 |
| 5672 | 329 | 23 | 61 | 96 | 87 %, 0.48 |
| 5753 | 261 | 40 | 9 | 42 | 38 %, 0.84 |
| 5753 | 327 | 26 | 44 | 86 | 83 %, 0.86 |
| 5766 | 260 | 28 | 7 | 27 | 28 %, 1.07 |
| 5766 | 339 | 22 | 38 | 68 | 83 %, 1.96 |
| 5693 (left out) | 316 | 77 | 28 | 88 | 96 %, 1.56 |

**The limit**: 25 % on the rate, Stage 914's for the other solid whose measured rate the game holds (copper oxide's constants), written and
signed before this law was fitted; the thesis states no repeatability of its own. (Asked first with 2.1 times, set after the numbers;
rejected for that by the inbox, request 718, 2026-12-23.) Six of the nine stretches are within it.

**Known wrong, past it, printed and not held**: run 5672 at 329 °C, 0.48 of the measured rate; run 5766 at 339 °C, 1.96; run 5693 at 316 °C,
left out of the fit, 1.56. No one line passes near all three: at 327 to 339 °C the thesis's own four rates differ up to 3.3 times,
the hottest the slowest.

**Known wrong too**: heated steadily at 10 °C a minute the thesis's 80 : 20 mixtures had half gone at 317 to 336 °C; the line alone gives 385 °C.
It is written in the simplification, and no test holds it. The reaction gives out heat (78 kJ for 3 O2, by the solids' own enthalpies), so a
pile in the lab warms itself; the pan of the test is held at its temperature.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The rows, the law and its tests | done |
| 2 | The records | the two sessions made again: the lists' layout, 0 readings moved; no experiment's record changed |
