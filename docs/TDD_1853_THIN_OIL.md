# Stage 1853: a thin oil on boiling water (P1, X3)

Found by Year1 (2027-01-02) while Stage 1852 was made: 3 g of dodecane on 46 g of water in a beaker over a flame stops the lab within minutes. Of 36 runs
(1, 3, 6 or 15 g of oil; the flame at 0.1, 0.3 or 1; waits of 1 to 60 s) eight stopped, every one with 3 g: six on P1 at 90 to 125 s, two on X3 at 240
and 250 s. All in one cell, the one over the water: air, steam, the oil, and a trace of water.

## 1. P1: a trace of water, of too few quanta

The trace was 1.2e7 quanta of water (12 umol) in 3 g of oil, with 15 quanta of oxygen dissolved in it. The joint solve answers in fractions of a quantum and the answer is made
whole. Half a quantum of oxygen is 4e-8 of that water, so it moves the water's activity by as much, and its balance with its vapour by 3.4e-4 J/mol. P1 allows
what rounding leaves the gas: a quantum for each species, and one, of the steam and of the gas. With so much steam that is less.

Stage 830 had met this, and sent such a cell to the step's own settling, which finishes each reaction to its quantum. Its test was
for two liquids or more, and a fixed share, 1e-6 of the solvent, 25 times what this cell was off by. `speck_of` now asks the same of any cell with a solvent: whether what rounding takes from its
dissolved traces, over its solvent, is more than half of what P1 allows its vapour. Stage 830's own test stays for the cells it was made for.

## 2. X3: the oil counted as a solvent

The oil gone, the last of the mist: 23 quanta of water, one H+, one OH-, and one quantum of dodecane. 21 of the water left and the ionic strength went to 27.75, past the 20 the activity model
holds to. `within_range` should have stopped it. It allowed the ions for three quanta of liquid, 2 of water and 1 of dodecane: 55.5 <= 20 x 3. An ionic strength
is by the solvent alone, 55.5 / 2, and has been since Stage 99, when a liquid first came that dissolves nothing. The range was written before (Stage 85) and kept
counting every liquid.

So the range is by what the strength is by, `CellMixtures::solvent`: the liquids that dissolve, each by its weight against water's. In `range_steps` (so
`within_range`, `strengthens`, `liquid_freed`), the equilibrium solver's bound (`plan->range`, `range_apart`), a drain's `stays_a_solution`, `boiled_out` and
`project()`'s test that a cell is at the edge. For water alone every number is as it was, to the bit.

## 3. T1's head, read from the change

Stage 1852's `head_potential` was the difference of two totals. In a sealed vessel the pressure itself moves with the gas, so a gas that took no part gave a share.
It now takes the cell before and after, and sums each species' change times what the head adds to its potential at the state after.

No check's tolerance is changed, here or in P1 or X3.

## 4. Tests

- `test_thin_oil_1853.cpp`: four of the runs that stopped, two on each check, past where they stopped.
- `test_equilibrium.cpp`: the oil's cell with its trace of water, 24 amounts of it, eight steps each under P1; and the last water's cell and others like it, beside dodecane and beside ethanol: the most `within_range` lets go keeps the strength within 20,
  and one more would pass it.
- `test_head.cpp`: a sealed cell that tells the two forms of `head_potential` apart.

## 5. Measured

All eight runs that had stopped, 20 minutes each with every check on, by name (the flame, the wait): 0.3 by 1 s and 5 s; 1 by 5 s and 60 s; 0.1 by 1, 5, 15
and 60 s. None stopped. The step's own settling takes over, by the new test, in 7 to 15 % of their solves.

In lessons, 15 minutes at a full flame: "boiling" 0 of 2,808 solves; "boiling_point" 3,426 of 42,722 (8 %). With the new test turned off it has
42,723 solves, and its time is within what two runs of one build differ by (9.2 and 7.8 s with it, 10.1 and 8.3 s without).

## After the land: alum's 63 steps (traced 2027-01-02; `reported:1798881866`)

Alum's third part takes 4,108 steps at 100x with this stage, 4,045 before it. It is the dish drying whole. Before, a charged film of some 700 quanta of liquid stayed in the dish at 440 C, so the lab
held it for a wet vessel and its mouth gave no warm air but by diffusion (the rule of Stages 548 and 721). Now no liquid is left, and the hot dish's air turns over by buoyancy. The room's trace of
ethanol, 1e-5 of its air as before, then comes in some 70 times faster and burns there: 0.17 W at the median step, 0.0025 W before. What enters in a step is about a quarter of what the cell would hold at the
room's fraction, and that holds the step (Stage 515's measure, E1). In both plays that figure is the less of the measure's two, so a trial change of the other (a trace by a gas's own share)
moved no step: 4,108. Nothing is to be mended here. The mouth's flow was not printed; it is reckoned from the inflow, 3.2 of a cell a second against 0.045.
The burning has a rate in the model, Westbrook and Dryer's for flames (order 0.15 in ethanol): at 1e-5 of the air it takes 3 ms at 440 C and 0.13 s at 327 C, less than the mouth's 0.3 s, so all that comes in
burns. That law is of percents of fuel above 1000 K, and its low order hurries a trace (1 % would last 45 s at 327 C): the 0.17 W is the most it can be, and how much of it is real is not known.
