# TDD 1384: T2 reads a large cell as finely as its whole amounts stand

Flow found it (2026-12-25): the water tap opened 2 or 5 % over a dry 1000 mL beaker stops the lab at its first step, "T2: the world's entropy fell by 2.21e-9 J/K (tolerance 1.27e-9)". At 1, 10,
20, 50 and 100 % it passes. A lab that fails an invariant takes no more commands, so a small turn of the tap ended the game.

## The cause

The state is exact: whole quanta of matter and of energy. The check's entropy is read at the cell's temperature, and that comes from the cell's energy less its water's formation enthalpy. The tap's
main holds 5000 mol, whose formation enthalpy is 1.43e9 J. A rounding unit of that is 2.4e-7 J, over 293 K 8.1e-10 J/K. The falls told of are two to three such units. The entropies' own rounding
(3.5e5 J/K, a unit of 6e-11) is what the tolerance is made for, and it is a fourteenth of this. A trickle makes almost no entropy, so the sign of the rounding decided; a full stream's fall makes
enough to hide it. Stage 1164 met the same rounding and made its main smaller, from 360 L to 90 (its TDD, Design).

## The mend

`heat_unread` (thermo.cpp): the cell's energy less its enthalpy at the temperature read, summed in two doubles from the whole amounts, is the heat the rounding left out. Over T, it is added to the
entropy the check reads (`thermo_of`, and T1's look at a settled cell, which holds T2's measure). Nothing of the kernel's step reads it. A cell whose pressure its energy holds too (sealed, a
layer) is as before: its temperature is solved for, not divided out.

**The tolerance is not touched**: 1e-9 J/K + 4e-16 of the entropies. The check is finer, not looser. Not taken: a wider tolerance; a first-order change for small moves (a second rule beside the
first, and a bound to choose between them).

## Held by

| Test | Before | After |
|---|---|---|
| `invariants: T2 reads a cell of 5000 mol of water as finely as its whole amounts stand ...`: 200 moves of water between two cells at one temperature, which make no entropy; the limit, 5e-10 J/K, set before the first run | reads up to 1.5e-9 J/K | up to 1.4e-10 |
| the same, a microjoule taken from the main in each (3.4e-9 J/K) | seen, all 200 | seen, all 200 |
| `water tap: a trickle into a dry beaker breaks no law ...`: nine openings from 1 to 100 % | stops at 2 %, 2.21e-9 (Flow's figure) | all run |

A fall that is real and under T2's tolerance passes, as before.
