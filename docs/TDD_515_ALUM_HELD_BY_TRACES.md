# TDD 515: what held alum's slowest samples

GAME_SPEC §3 (the guide), §7 (a rated reaction's step), §11 (a gas burned as its mouth brings it); R-CORE-1 (pace).
Alum is the slowest experiment at 100x: its worst ten seconds run 8.3 lab seconds to a CPU second. Its slowest samples,
traced (`CHEM_GUIDE_TRACE=1 chem_tool pace alum -v --part K`), were each held by something no instrument reads.

## 1. What held them

| Sample | Steps of ten seconds | Held by |
|---|---|---|
| Part 3, the dish's flame put out (steps 27, 28) | 465 | the last of the alum's trihydrate, a fiftieth of itself a step down to nothing |
| Part 3, the dish cooling after it | 302 of the above's next | the room's ethanol, some 80 ppm of its air, brought by the mouth and burned in the dish |
| Part 0, the wash running into the flask (steps 15, 16) | 198 | ethanol's vapour in the flask, from none, over what drips in |
| Part 0, the second wash (steps 17, 18) | 420 | the count of alum's new grains in the flask, from one quantum up |

## 2. The rules

1. **A solid no rate reads the grains of, by a trace of its cell** (§3). An amount's fiftieth a step is of the larger of
   itself and a floor; a liquid's floor is a hundredth of its cell (Stage 256) and a solid's was a millionth, for the
   grains a salt grows on. Stage 479 gave a rated reaction's own weight that distinction (a surface law's grains, or
   not); the amounts now have it too.
2. **A gas burned as its mouth brings it, by how near the step fills the cell** (§3, §11). Stage 507 solves the mouth and
   the burning over the step, so its swing from nothing to a step's worth is no error. What is left is E1's limit: an
   exchange may bring no more than fills the cell to the outside's fraction. Past that what burns is short, so the guide's
   note is what crossed over that most (at a steady burning too, when the cell's amount does not change at all), or as a
   trace of the cell's gas where that is less (Stage 342's ten-thousandth: a few parts per million hold nothing).
3. **A vapour over the liquid an outlet runs in, by a hundredth of its gas** (§3), where no rate reads it: it follows its
   liquid.
4. **New grains by the trapezoid** (§7). A rated reaction's extent has been corrected since Stage 175 by half its
   driver's change over the step; its new grains were the step's first rate for all of it. Half of what their rate
   changed by is carried to the next step's now, of what a step can make (1e15). Their rate may then change by twice the
   driver's limit (`GUIDE_NUCLEI`).

### Found on the way: the burning's rate (§11)

With the dish's steps let go, its temperature read 9.1 resolutions low (587.1 °C for 588.0). Two causes, both Stage 507's
and hidden until now by the steps the trace held:

- **E1's limit**, above: in a step of 1.06 s the mouth should bring 1.18e-7 mol, and was let bring 3.1e-8.
- **The burning read as slow.** `burned_in` takes the burning's `k` from what it left of the gas. Ethanol's law is of
  order 0.15 in it and runs it out whole, but what the last step's correction held back (0.8 %) was left, and read as
  `k h` = 4.8, a tenth less crossing. And a gas all burned was given `k h` = 60, a hundredth less. `k` is now from what
  the law asks of the step, and all burned is at once.

## 3. Against short steps

Each sample of ten seconds, from its own state, against the guide's limits at a tenth (`pace alum --part K --converge 1`),
in the instruments' resolutions:

| Sample | Until now | Now |
|---|---|---|
| Dish, the flame out: celsius | 465 steps, 0.41 | 88 steps, 1.1 |
| Dish, a minute later: celsius | 118 steps, 0.91 | 55 steps, 0.6 |
| The wash: celsius | 198 steps, 0.01 | 26 steps, 0.05 |
| The second wash: conductivity | 420 steps, 0.55 | 273 steps, 0.09 |

New grains alone, `data/converge/seed.json` guided: 0.45 of a resolution until now, 0.33 with the correction, 0.61 with
twice the limit (207 steps for 295). Three times the limit: 0.86, not taken.

Magnesium's flare (Stage 507's case: lid on, off 30 s, on 30 s) against 1/1920 s: guided 14.1 resolutions until now, 7.4.
At a fixed 1/240 s it reads 32 where it read 12.5: the moment the metal catches scatters by some 0.04 s at that step (1/267
and 1/200 s: 6.0 and 8.7), 3 K of a crucible cooling at 75 K/s. Stage 497's test of it is held to 1/960 s.

The oxygen crossing to hot magnesium under an open mouth (Stage 507's test): within 0.03 % of the mouth's at every step
from 1/960 to 1/20 s (1.5 % allowed).

## 4. Tests

- `test_alum.cpp`, "the new grains of a step are the trapezoid's of its rate": alum from water and ethanol, 20 s: 2.295 g
  at 1/60 s; 2.314 at 1/4 s (2.364 until now); 2.332 at 2 s (2.575).
- `test_guided.cpp`, "a gas burned as a mouth brings it holds the step by how nearly it fills its cell": a crucible
  cooling from 600 °C in a room scented with ethanol, a minute: 338 steps, 386.41 °C against 386.55 at short steps
  (1,251 steps and 386.33 °C until now).
- `test_exchange.cpp`: Stage 507's test printed its message from an empty list under doctest's `-s`, and hung.

@RECORDS@

## Phases

| Phase | What | State |
|---|---|---|
| P1 | Alum's slow samples traced, each rule measured alone | done |
| P2 | The rules; E1's limit and the burning's rate found by the short steps | done |
| P3 | Tests; converge | done |
| P4 | The goldens; records | @P4@ |
| P5 | The user's look and sign-off | open |
