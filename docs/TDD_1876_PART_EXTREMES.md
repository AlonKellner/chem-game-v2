# TDD 1876: each part of a heat network is held to its own extremes

GAME_SPEC §6 (the heat step), T1. Ledger `reported:1798817287`, found by Stage 1822.

## What was seen

Puzzle 25's bench without its seed: the cup cooled 15 min and more, filtered, left about 25 min on the paper. Step 1351: "T1:
conduction leaves cell 2 at 293.249284 K, past its network's 277.034023 to 293.15 K as the heat began".

Cell 2 is the air of the flask under the funnel, 0.44 J/K, with 0.5 mmol of water as mist in it. It began at 292.400 K; its
walls stood at 292.69 to 292.82 K and the room at 293.15 K. No neighbour of it could warm it to 293.25 K.

## The cause

1. A cell whose phase changes hid some of its heat in the last step is foretold to hide it again (Stage 178), so the solve
   takes it with a larger capacity and gives it more heat than its own state, the mist not yet evaporated, can hold.
2. The solve then cuts its step so that each cell, by its own state, ends within the extremes of its network (Stages 100, 155).
3. Since Stage 692 the walls' vapour is links of that network too, so one network holds vessels that no edge joins. Its
   highest was 293.249269 K: a dew point of cell 18, the air of another vessel. Cell 2 ended there, and the solve's own
   slack (1.5e-5 K) over it.

Measured, each cut of the run printed: six in all, each this cell's, each foretold to hide 76 to 94 % of its heat. At the step
that failed the solve took it at 1.967 J/K (0.4428 J/K its own, 77 % to be hidden), to warm by 0.209 K with 0.411 J; by its own
state that heat is 0.93 K, so it was cut, at 293.249269 K.

T1 reads a network as what its edges join, with the dew points of its own cells' vapours. That is the right bound: the
check is unchanged.

## The mend

`Simulation::conduct_heat_once` (`sim.cpp`): the cut's extremes are found for each part its edges join (its cells as the step
began, with and without their sources; the reservoirs its edges meet; the dew points at its vapour links' ends; a cell with
its faces' own heat alone). No tolerance is moved. The slack stays half of T1's, so the cut acts anew only where a cell would have
ended past its part's extremes by more than half of T1's slack.

## Test

`test_paper_heat_1876.cpp`: the two reported cups (nothing put in; the table salt put in), every step checked, silent.
