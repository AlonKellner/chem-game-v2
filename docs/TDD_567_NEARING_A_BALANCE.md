# TDD 567: a reaction nears its balance as it goes there (Stage 567)

The Open item of `TDD_441_CONDENSATION.md` ("The ice bath's steps", Stage 490's first): a salted, stirred ice bath in guided
steps of a second went to and fro between two states 0.013 K apart, 1.6 of an instrument's resolution from the short steps.

| Phase | What | Status |
|---|---|---|
| 567.1 | Why the bath goes to and fro | Done (§1) |
| 567.2 | A rate that falls as its balance nears, in closed form | Built (§2) |
| 567.3 | `converge.5`'s bound back to 1 | Done (§3) |
| 567.4 | The records against short steps | Measured (§4) |
| 567.5 | The user's approval of the records | Approved 2026-12-18 |
| 567.6 | A band of a sediment that is not seen, not drawn (Stage 568's close view) | Built (§3) |

## 1. Why

Ice in a stirred bath melts fast: over a step of a second its rate, as the step begins, asks for three times the extent to its
balance. It was cut there. Then the step's heat moved its balance, and it was asked again (Stage 178). So one step ended at
its balance, the next began there with nothing to do, and left all its heat to the one after. Short steps never reach the
balance: the bath stands a little behind it, always.

## 2. The rule (GAME_SPEC §7 "As it nears its balance")

A rated reaction's rate is R (1 - e^-u), u its affinity in RT. Along its way u falls from alpha to nought, so

    ln(e^u - 1) falls by alpha x / (1 - e^-alpha)

where x is how far its first rate would take it in the step, of the way there is. What is left of the way is u / alpha
(`still_behind`, `sim.cpp`). Near a balance that is e^-x. Far from one, where a reaction runs until something is used up, it is
1 - x and nought at the end, as before. Alpha is read from the rate half way there. One law, no reaction named.

- What the reactions before it put it behind by, in the same pass, is the lag's share, as Stage 178 has it.
- What the step's heat adds is taken after it, always, less its lag; what it had left stays left.
- The second pass goes over the reactions last first, so that salt sees the water the ice's second melting makes.

**Tried first, and left:** e^-x for every reaction. A burning asks the whole of its fuel: it has no balance to near, and was slowed. The
spirit lamp at steps of 1/30 s read 2.4 resolutions off (0.73 now), `alum.20` grew its crystals at another rate (it failed), alum's records moved
16.8 resolutions and magnesium_oxide's 86.

**Found by the full run** (`guided.22`): a reaction as fast half way as it began had alpha capped at 40, which leaves ln 2 / 40 of its fuel
at the end of a step that takes it all, 1.7 %. A crucible cooling in a trace of ethanol that burns as its mouth brings it read 0.8 C off in 220
steps (the test allows 0.2). Such a reaction now goes straight to its end: 0.14 C, in 338 steps.

**Found by the full run** (`freezing_lab.1`): a whole extent past 9e18 quanta was taken as none. A tube of cyclohexane's first crystals asked
1.5e20 quanta of their growth in a step of 0.2 s (1e18 in the step of 0.16 s it took before), took nothing, and the tube went on cooling to
-21.7 C, liquid. It is now the most a whole holds, which the cell's feasible extent cuts: frozen in 1,206 steps.

**Found on Stage 538's merge** (the demo's session): only a reaction its rate's own step would take past its balance (x of one or more)
takes the closed form; short of that it takes its rate's own step, as before. In the demo's last wait the flask's dried copper sulfate gives
its water up to air its mouth keeps carrying away: a balance something else keeps moving, never neared. Held back by the closed form step
after step (x from 0.4 to 1.1 at steps of 600 s) the crystals gave up too little water and the flask ended 20.71 C, where steps of 2 s or less
read 20.41 and main's record 20.44. Now 20.45. Keeping what each reaction left as its step ended, to take what came since as it came, was
tried first: the leftover was never under what the next step began behind by, and nothing changed. The ice bath gained: 0.08 of a resolution
from steps of 1/120 s (0.24 with every reaction past nine tenths of its affinity's fall).

## 3. Tests

`converge.5` (salt on the ice bath), read at 120, 121, 122, 124 and 150 s: 0.24 of a resolution from steps of 1/120 s (1.43 on Stage 441).
Its bound is 1 again (Stage 441 had it at 1.25 until this). Every `converge` case and every `chem_tests` case passes.

**Found by the train, on Stage 568's merge.** `lay.10` (Stage 568: `freezing_point` seen close, a fifth of the pixels or more go on as they
were) had 1,959 of 81,896. The lab was as on main to the gram, but a frozen tube's top took a hair of frost from its vapour, nanolitres a
stratum, and one such came and went from step to step (seven strata, then eight). Each stratum is a band of the sediment in the picture,
with a set of rows of its own; the bands past `SEDIMENT_SETS` are joined into the one over them, so the tube's every set was made anew and
every pixel through it coloured again. A band of a sediment whose top stands no higher than the one under it, to the 1024th its tops are
drawn to, is now not drawn (`sediment_lie`): it was seen nowhere. 29,780 pixels go on as they were (main, without Stage 567: 20,491).

## 4. The records against short steps

Three experiments have a reading that moved by more than its instrument's resolution. Each was played again with no step over 0.1 s (a
probe in the lab's step, not kept). At the same moment of the play:

| Experiment | Reading | Record | Now | Steps of 0.1 s |
|---|---|---|---|---|
| freezing_point | ice in the bath, step 13 | 54.369 g | 54.391 g | 54.407 g |
| freezing_ideal | the bath, step 8 | -26.4605 C | -26.4576 C | -26.4575 C |
| alum | ethanol in the crucible, step 18 | 4.2265 g | 4.2625 g | 4.2585 g |

Each is nearer the short steps than its record was (the user approved the three, 2026-12-17 and 2026-12-18). freezing_ideal's largest move,
0.05 g of ice at step 8 (4.9 resolutions), is away from them: the step ends as the tube passes -3 C, each run at its own moment, and the bath
melts 0.05 g in a fraction of a second then. A step later its ice is 62.3313 g where short steps have 62.3320 and the record 62.3208.

Under the first rule (every reaction past nine tenths of its affinity's fall) quota, heating_curve and magnesium_oxide moved too, magnesium's
crucible at step 12 from 1541.7 to 1544.4 C (short steps 1556.0); under this one each reads as its record, within its resolution.

## 5. What stays open

- **quota's drain depends on the step.** Its steps capped at 2, 1, 0.5, 0.2 and 0.05 s give the flask's water at step 14 5.73, 5.79, 5.79,
  5.73 and 5.66 g and the funnel 35.45 to 35.64 C: no limit as the steps shrink (its record 5.70 g and 35.36 C).
- magnesium_oxide's crucible is 14.3 C from the short steps at step 12, as it falls through 1,545 C, and 2.6 C at its flare's end, as before.
- What a wait ends at differs with the steps' length: in freezing_point's step 12 and alum's step 19 by 1.4 g and 1.9 g of the bath's ice, in the record as now.
