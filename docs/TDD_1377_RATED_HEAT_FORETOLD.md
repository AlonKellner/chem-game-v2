# Stage 1377: the guide foretells a rated reaction's heat as it takes it

GAME_SPEC §5 (Stage 178's "A cell at a boil keeps its temperature as heat comes"). The inbox's q1393 B: the payer of
Stage 946's owed hydrate rows (664 steps where main's record is 250) and the work Stage 1348 found.

## The cause (Stage 1348)

hydrate's worst sample (step 7, "Until it is white") on 946's tree:
- It takes 664 steps, its reasons "dish hidden 485; dish copper_sulfate_monohydrate 179". On main it takes 250, its
  reasons the dish's hydrate shares.
- The dish's numbers, from a debug print of the hidden rule (sim.cpp, `guide_after`), 946's tree against main's:
  - heat in: 57 W against 87 (the wall ring takes its share);
  - its links' conductance: 0.65 W/K against 0.40;
  - its capacity: 1.08 J/K against 1.40;
  - the difference driving its heat: 88 K against 220.
- The dehydration lasts 78 lab seconds against 48.

The hidden rule holds a step to a share of capacity times that difference, and the dehydration's heat was all hidden
to it. `foretell_hidden` took a fast equilibrium's heat (a boil's) into the solve's capacity, but never a rated
reaction's. Its reason, from Stage 178: "taken a step on, by react(): foretold, it read worse". Since 178.3 the rated
reactions that stood at their balance are asked again after the heat (`react(true)`), so a dehydration takes the
step's heat in that step.

Tried first, on 946's tree (Stage 1348), neither the cause:
- The drive seen through a neighbour too small to hold heat over a step: none of the dish's qualifies at its 15 ms
  steps. 664 steps.
- The drive as each link's heat counted whole, not the net: 653 steps.

## The change

`foretell_hidden` (sim.cpp) counts every reaction's heat, a rated one's only as it takes heat. A rated reaction that
gives heat (magnesium's flare) goes at its own rate, not the heat's. Foretold, it held the flare (magnesium_oxide's
step 10) to 875 steps where the record is 555. That was the first trial's only dearer row; it is left out.

## Readings

| | before | after |
|---|---|---|
| hydrate on 946's tree, worst sample | 664 steps ("dish hidden 485") | 394 ("dish pinned 200; monohydrate 194") |
| hydrate on 946's tree, all steps | 3480 | 3210 |
| hydrate on main, worst sample | 250 | 250 (not held by hidden heat) |
| quota | 214 (main), 289 (946) | the same: held by the beaker's dissolved CO2, not hidden heat |

- `make pace-hold` on main with the change: 86 of 86 held, none dearer. magnesium_oxide's row is its known one, Wall's
  since Stage 591.
- On 946's tree, verify within resolution: hydrate, quota, demo, freezing_point, freezing_ideal and heating_curve.
  Stage 178's ice baths read as they did.
- The branch's gate compares every golden on GitHub's runners.

## What is left

On 946's tree hydrate's worst sample is now held by the Stage 471 pinned note (200) and the monohydrate's share (194):
394 against main's 250. The rest of 946's owed figure is the dehydration's own longer time (78 s against 48), 946's
physics. Measured again once 946 and this stage are both on main, and 946's owed rows lowered to it, a tightening.
Quota's owed 289 is not this stage's to pay: its worst sample is the beaker's dissolved CO2.
