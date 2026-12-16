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
| Part 0, the second wash (steps 17, 18) | 420 | the count of alum's new grains in the flask, from one quantum up (left as it is: §5) |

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
| Dish, the flame out: celsius | 465 steps, 0.41 | 87 steps, 0.55 |
| Dish, a minute later: celsius | 118 steps, 0.91 | 55 steps, 0.28 |
| The wash: the crucible's ethanol | 198 steps, 0.01 | 26 steps, 0.05 |
| The second wash: conductivity | 420 steps, 0.55 | 420 steps, 0.55 (§5) |

Magnesium oxide's experiment, played by its script at fixed steps, the guide aside: the crucible as the lid goes back on
(the flare) and as the last of the metal and nitride has gone, °C:

| Step | Flare, until now | Flare, now | Oxide, until now | Oxide, now |
|---|---|---|---|---|
| the record's (guided) | 2,910.85 | 2,910.40 | 1,674.13 | 1,675.19 |
| 1/240 s | 2,911.83 | 2,911.85 | 1,660.02 | 1,660.05 |
| 1/480 s | 2,904.33 | 2,904.28 | 1,638.08 | 1,637.76 |
| 1/960 s | 2,886.45 | 2,886.43 | 1,628.34 | 1,628.34 |
| 1/1920 s | 2,879.27 | 2,879.27 | 1,623.94 | 1,624.01 |

At one step the two agree, so the stage changes no answer of it; the record's readings move by the steps the guide now
takes (7,720 to the oxide, 7,998 until now). The flare itself does not settle with the step, on either (§5).

The oxygen crossing to hot magnesium under an open mouth (Stage 507's test): within 0.03 % of the mouth's at every step
from 1/960 to 1/20 s (1.5 % allowed).

## 4. Tests

- `test_guided.cpp`, "a gas burned as a mouth brings it holds the step by how nearly it fills its cell": a crucible
  cooling from 600 °C in a room scented with ethanol, a minute: 338 steps, 386.41 °C against 386.55 at short steps
  (1,251 steps and 386.33 °C until now).
- `test_exchange.cpp`: Stage 507's test printed its message from an empty list under doctest's `-s`, and hung.

- `test_converge.cpp`: Stage 497's flare is held to 1/480 s (1/240 until now), within 8 resolutions as before.

## 5. Open

- **New grains over the step.** A step's new grains are its first moment's rate for all of it, so a long step bears more
  than its solution would (alum out of water and ethanol, 20 s: 2.57 g at 2 s a step, 2.30 at 1/60 s). The trapezoid's
  correction (Stage 175's, of an extent) was built, measured and taken out: it does not fade as the step shortens.
  - Alum played whole at 1/60, 1/120, 1/240 s is weighed at 16,380.1, 16,368.5, 16,363.0 s with it and at 16,372.7,
    16,366.4, 16,365.8 s without. At the records' step it is the further from where either heads.
  - The wash's pH is 0.825 with it and 0.874 without, at all three steps.
  - The experiment `quota`'s crop did not grow at all with it, played at a person's pace (ctest `lab_tests.experiments.74`).
  - With it, or with the nuclei's limit doubled for it, torricelli and yield read past their resolution too.
  The 1e15 grains a step may make make the count depend on the step whatever the rule; that cap is where to begin.
- (Stage 533 closes this: `docs/TDD_533_A_FLARE_THAT_SETTLES.md`) **Magnesium's flare does not settle with its step**: 2,912 °C at 1/240 s, 2,879 at 1/1920 s, and the oxide done 0.4 s
  later, on main as here (the table of §3). In a flare played alone the metal's grains after its nitride turns back to
  metal differ with the step (6,567 and 31 million), and with them the surface that burns: where to begin.
- **Alum's ice bath at long steps** (its step 7) reads 14 resolutions off short steps, 1.9 before Stage 490, on main as
  here: the ice's surface rate, stiffer since, passes its balance at steps of a second (Stage 490's session measured it on
  freezing_point's bath; a stage of its own).
- **Alum's second wash** is its slowest sample now, at the 420 steps of ten seconds it took before: held by that count.

## 6. Records

Seven move within their resolution and are made again: activity_series, ammine, combustion, combustion_ideal,
copper_cycle, partial_molar_volume, precipitate. The sessions are as they were. Two move beyond it, approved by the user:

- **magnesium_oxide** (10.6 resolutions): the crucible at the end of two waits, 2,910.40 °C for 2,910.85 and 1,675.19 for
  1,674.13. §3 has why.
- **alum** (161): its wait to dry on the suction ends some 84 s later, so its bath has 1.6 g less ice. That wait's end
  jumps by as much with any shift of the steps before it: the filter's last draining step took up to its whole length's flow
  out of the crystals' pores (found and mended in Stage 540; this had laid it to Stage 419's last digits). Stage 500 moved
  it as much sooner the same day, and it is back where it stood (before Stage 500's record, the most alum moved was 0.63,
  its dish by 0.06 °C).
  What the experiment finds is as it was: the yield 79.940 % for 79.942, 11.627 waters a formula for 11.627.

**On the merge with Stage 485** (solids float and settle in bands; 2026-12-16), six of the seven are made again within
their resolution, and three move beyond it: magnesium_oxide as above, and

- **copper_cycle** (16.8): the funnel at the end of the dish's cooling, 34.68 °C for 36.36. Played at 1/60, 1/240 and
  1/960 s it reads 34.88, 34.90 and 34.89, with this stage or without: the record was the one off. The recovery is as it
  was, 99.82 %.
- **alum** (173): its drying wait ends 90 s sooner than Stage 485's record of it (16,469 s for 16,559), so its bath keeps
  1.7 g more ice; the yield 79.941 % for 79.939, 11.627 waters a formula for 11.627.

## Phases

| Phase | What | State |
|---|---|---|
| P1 | Alum's slow samples traced, each rule measured alone | done |
| P2 | The rules; E1's limit and the burning's rate found by the short steps; the grains' correction taken out (§5) | done |
| P3 | Tests; converge | done |
| P4 | The goldens; records | seven made again within their resolution, magnesium_oxide, alum and copper_cycle approved; done |
| P5 | The user's look and sign-off | signed off 2026-12-16 |
