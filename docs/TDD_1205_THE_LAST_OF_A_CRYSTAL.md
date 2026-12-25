# Stage 1205: the last of a crystal

Owed by Stage 1167 (the inbox, question 1126, 2026-12-24): in `separate`, once the mixture is poured off, the powder keeps 0.15 mL of its liquid, and the last 0.08 mg of blue crystals dissolves in it over 89 short
steps. The game can hold 35x there at the 100x step where it held 119x (instructions: 0.90 G against the record's 0.40 G).

## 1. Why

The guide lets an amount change by 2 % of itself a step (GAME_SPEC §3). A liquid that is a trace of its cell is measured by the cell (Stage 256), a gas too (Stage 342). A solid that grows by a surface law is measured
by itself however little there is, because its first grains are what its salt grows on. That reason holds for a crystal that grows. One that shrinks is on its way to none.

## 2. The rule

A solid with a surface law that **has shrunk in the step**, in a cell that holds a liquid (section 8), and is under a part of its cell's matter, is measured by that part; growing, by itself as before. One rule for every such solid.
The part is **1e-4**, what a gas's trace is (`GUIDE_GAS_TRACE`), not a liquid's 1e-2: a hundredth of a 40 mL beaker's matter would take in 5 g of copper sulfate, which a balance reads. At 1e-4 a crystal under about
0.05 g there may change by 1 mg a step, a tenth of a balance's 0.01 g; in the 0.15 mL left here, by 0.01 mg.

## 3. Limits, set before the rule is tried

1. `separate`, the sample after "Pour it through", at the 100x step: 100x or more, and its work within the old record's margin (0.50 G instructions). Its two records then stand as they were before 1167.
2. Every converge scenario within its instrument's resolution of its run at short steps, by the tests as they stand; none loosened.
3. A crystal dissolved to its last under the rule, against short steps: the solution's concentration within a balance's 0.01 g at every reading, and the time it is gone within one step of the 100x cap (1.67 s).
4. Growth unchanged: a seed in a supersaturated solution takes the same steps, to the digest.
5. Readings that move past their resolution are listed for the user, each with its cause.

If 1 is not met with 1e-4, the part is not widened to meet it: the inbox is told.

## 4. The first try held one of the guide's two measures (2026-12-24)

The guide has two places where grains are measured by themselves: an amount's change (`trace_floor`), and a rate's driver's change, weighed by how much of a species its step moved (Stage 479). With the rule in the first
alone, the sample 60 s into step 3 of `separate` went from 32 steps to 11 at the 100x step, and the one owed stayed at 141. Printed step by step there: the crystal only shrinks, 328 610 quanta to 34, and
every hold is the driver's: a grain's dissolving goes ever faster per area as it shrinks (0.07 to 0.91), and each step is cut to follow it. The rule is section 2's in both places; the part is still 1e-4.

## 5. Limit 1: the work met, the speed not shown (2026-12-24)

`separate`, the sample after "Pour it through", at the 100x step:

| | before 1167 | 1167 | the rule in both places |
|---|---|---|---|
| steps | 56 | 141 | 67 |
| its work, G instructions (limit 0.50) | 0.40 | 0.90 | 0.44 |
| the lesson's work | 2.09 | 2.89 | 1.96 |
| the speed held, three runs in turn with main's build, the Mac busy (load 27) | 101, 118, 100x | not run beside | 88, 95, 75x |

So it is not said to hold 100x. Main's own build was at the edge of it, on the same busy machine. What is left over main's 56 steps: 15 held by the crystal, whose 0.08 mg does dissolve there, and 6 by the copper oxide; 45 are the
funnel's water, as they were. The part stays 1e-4 (section 3).

## 6. Limit 3: the last of a crystal against short steps

`test_guided.cpp`, "the last of a crystal dissolving is measured by its cell":

- **A speck in a wet powder** (0.08 mg in 0.15 mL of `separate`'s solution): gone at 1.5 s, at short steps 1.55 (limit 1.67 s apart). It adds 7 steps to the dish's ten seconds (44 with it, 37 without).
- **A pinch in a beaker** (0.05 g in 40 mL), at 1, 3, 10, 30, 60 and 120 s: at most 0.005 mg from short steps. The limit of section 3, 0.01 g, could not have failed on the speck; the test holds the pinch to 0.002 g.
- **The steps' limit was made after a first run.** A guess of 40 for the whole ten seconds failed at 90; it became what the speck adds, under 45, half of what it held in the lesson. That failed too, at 72, in a dish of
  pure water: there the first copper in solution is followed as it grows from nothing, a dissolved species' own share, which this rule does not touch. In the lesson's own solution it is 7.

## 7. Limits 2, 4 and 5: the records

Made again under the rule as section 8 leaves it, against Stage 1167's:

- Every reading, 113,699 in 101 experiments, is within its resolution of what it was.
- These changed their digests, the rest are the same to the digit: alum ammine copper_cycle entropy heating_curve prepare quota separate solution_heat standard standardise yield. `seed`, whose crystal only grows, and `magnesium_oxide` are among the rest.
- Steps of the lessons played: `prepare` 309 to 281, `separate` 686 to 643, `solution_heat` 315 to 247, `standard` 632 to 587; all of them together 1,886,964 to 1,886,080.

## 8. A metal burning away is not a crystal dissolving (2026-12-24)

Under the rule as first built two readings moved past their resolution: `magnesium_oxide`'s crucible at its flare, 1200.0 to 1201.8 °C. Traced: the magnesium in `data/converge/magnesium_oxide.json`'s crucible, heated 120 s, the lid then off
for 40 s and on for 30, against steps of 1/960 s (1/480 s is within 0.8 °C of it):

| s after the lid is off | 1/960 s | off by, before the rule | first rule, any cell | by the liquid | as kept: its cell, where there is a liquid |
|---|---|---|---|---|---|
| 10 | 1456.5 °C | 0.5 | 2.4 | 0.5 | 0.5 |
| 15 | 1461.6 | 0.7 | **-5.4** | 0.7 | 0.7 |
| 20 | 1397.2 | 0.9 | 1.4 | 0.9 | 0.9 |
| 25 | 994.0 | -3.6 | -4.2 | -3.6 | -3.6 |
| `separate` at 100x: steps (its limit 79), work (0.50 G) | | 141, 0.90 | 67, 0.44 | **85, 0.55** | 67, 0.44 |

The last of a crystal in a solution moves nothing a reading holds; the last of a metal burning gives the crucible its heat. So the rule asks for a liquid to dissolve in. Measuring by that liquid alone was tried too: it misses limit 1. The
part is 1e-4 in every column.

The converge tests that name this flare (Stages 497, 507, 533) could not show it: they lift the lid at 40 s, and on main the metal then no longer catches (it needs over 80 s). Mishap has them.

## 9. Limit 1 is met in its work and steps, not in its speed

`separate`, the sample after "Pour it through", at the 100x step, six runs each by turns on one busy Mac (load 13 to 25 on 10 cores):

| | steps | work, G | held, x: least, middle two, most |
|---|---|---|---|
| main (Stage 692) | 56 | 0.40 | 89, 123 and 123, 165 |
| Stage 1167 | 141 | 0.90 | 31, 40 and 42, 44 |
| this stage | 67 | 0.44 | 66, 83 and 87, 96 |

The debt of 1167 is out of `data/pace.json`: both of its records there stand as they were. 100x or more was asked and is **not shown**. The part is not widened to get it.

## Landed on main by itself (2026-12-25)

Signed on Stage 1167, whose wet powder made the step dear, and held behind it. The rule uses no code of 1167's (`sim.hpp`, `sim.cpp`,
one test), so it is put on main alone; 1167 takes it from there, and its debt in `separate` with it. The sections above were measured
on 1167. Merged by hand with Stage 712: a liquid's trace is 712's, by its cell or its room; a shrinking crystal's is this stage's. Its
records are made again on main; what they move is said here.

Eighteen experiments' digests move. Of 113,967 readings, 34 pass their resolution, all of ammine's, and none is a report's:

- The ice bath under the suction flask, from "Dry on the suction" (index 21) on: 313.555 to 313.527 g of ice, then 290.568 to 290.461 g
  after "Back to the room's temperature", 10.7 of a balance's 0.01 g; its water the other way. 32 readings. The crystals drying there
  shrink, so those minutes are cut into other steps; the bath's melting follows the cut by 0.107 g in 290. Stage 1167 moved the same bath
  as much (290.477). The salt collected goes from 2.36586 to 2.36576 g.
- Two traces under 1e-10 g are gone (ethanol's vapour over the sample, hydroxide in the crucible).

On 1167 this rule moved no reading past its resolution (section 7).
