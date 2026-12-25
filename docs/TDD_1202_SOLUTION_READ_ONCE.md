# Stage 1202: a cell's rated reactions read its solution worked out once (Stage 1053 on main)

Stage 1053 (signed by the inbox, request 946, 2026-12-23) was built on Stages 830 and 890, Chem's, which are not on main
yet (taken back on 2026-12-24 to make their records again); the train put it out on a conflict in their files. Its one
change, the kernel's, applies to main as it is: Watch's suggestion, taken. Landed first, it is in main when 830 and 890
are measured again, so the debts they bring (q879) are smaller. stage-1053 is not landed: withdrawn (the inbox, q1162,
after 1202 landed at 81209f886: `make land-out B=stage-1053`, Stage 1224, which ends its alarm of a branch out of the
queue).

## On main (2026-12-24, a853aaaf8; Mac instruction counts, `chem_tool pace`)

| | main | with this stage |
|---|---|---|
| divider, worst sample | 1.123 G | 1.084 G (-3.5 %) |
| divider, all samples | 2.650 G | 2.571 G (-3.0 %) |
| divider at 100x, worst / all | 965.3 M / 1.276 G | 927.7 M / 1.230 G |
| metal_unknown, worst sample | 656.3 M | 642.0 M (-2.2 %) |
| metal_unknown, all samples | 5.003 G | 4.973 G (-0.6 %) |
| metal_unknown at 100x, worst / all | 389.3 M / 1.121 G | 378.6 M / 1.107 G |

Main owes neither (their debts come with 830 and 890): no pace record changes here.

**Records**: the golden records of divider, metal_unknown, activity_series, galvanic_cell, rate, iodine_clock,
crystal_violet, peroxide and rates, recorded by main's build and by this one, are the same 18 files byte for byte.

Stage 1053's own account follows, measured on stage-890.

---

# Stage 1053: a cell's rated reactions read its solution worked out once

Speed's debt from the inbox's answer to question 879 (Stage 830 and Stage 890, the user's pace authority): Chem's
profile of Stage 890 found that each rated reaction in a cell works out the cell's solution again (its excess, Pitzer's,
at 25 °C and at its temperature), its five iron(II) oxidations twice a step. metal_unknown's worst sample went to 1.29 to
1.38 of its record, divider to 1.28: accepted as owed until this stage.

| Phase | What | Status |
|---|---|---|
| 1053.1 | Where the cost is (a profile of `chem_tool pace metal_unknown`, macOS `sample`) | Done |
| 1053.2 | `ExcessRest`: the solution at no extent kept by what it reads, to the bit; the rated reactions' probes share it | Done |
| 1053.3 | Digests the same; instructions measured; the owed lines taken out where they come back | Done |
| 1053.4 | Sign-off | Done (q946); landed as Stage 1202 |

## The change

- `AffinityProbe::at(0, a)` works out the cell's solution's excess (`excess::first`, then `excess::at_kelvin`) from: the
  particles it lists and their amounts, the gas, the liquid, the solvent, the liquids it holds and their amounts, the
  pairs among the particles, and the temperature. Given an `ExcessRest`, it keeps that (four a cell), keyed by every
  one of those values' bits and the table, and a probe that reads the same takes it as it was: the same inputs, the
  same arithmetic, the same bits.
- `Simulation::rests_` (a cell's own; cleared when the table changes, `retable`): passed by `react`'s rated probes and by
  `rate_driver`'s (the step's start and its end, `close_rates`).

## What it saves, and what it cannot

`react` transforms a cell after each rated reaction it takes, so the next reaction's probe reads another solution: those
are worked out each as before. What is shared is what was read again unchanged: each reaction's rate as the step began
(`rate_driver` on the step's starting state, the same for all of a cell's reactions), and as it ended (`close_rates`,
then the next step's first reaction).

| | before | after | record | margin (1.25) |
|---|---|---|---|---|
| metal_unknown, worst sample | 639.9 M | 609.2 M | 496.1 M | 620.2 M |
| metal_unknown, all samples | 9.081 G | 8.750 G | 7.340 G | 9.175 G |
| metal_unknown at 100x, worst | 149.3 M | 141.3 M | 108.2 M | 135.3 M |
| metal_unknown at 100x, all | 1.720 G | 1.648 G | 1.353 G | 1.691 G |
| divider, all samples | 5.545 G (830's) | 5.364 G | 4.347 G | 5.433 G |

(Mac instruction counts, `chem_tool pace`, on stage-890 before and with this stage.) `make pace-work ONLY="metal_unknown
divider"`: divider's `owed` out; metal_unknown's `owed` now 100x's cap alone, at 1.648 G and 141.1 M.

More would take the rated reactions of a cell reading their activity coefficients as the step began (each its own
amounts): a model's choice, which moves digests. Not taken here.

## Records

No digest moves: the golden records of metal_unknown, divider, rate, rates, iodine_clock, thermometer and
redox_titration, recorded by stage-890's build and by this one, are the same files byte for byte.
