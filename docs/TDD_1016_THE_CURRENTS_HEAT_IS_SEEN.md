# TDD 1016: a current's heat is in the temperatures the heat solve begins from

## 1. The flaw

A cell's temperature is derived from its matter and energy, and kept for the step until something changes the cell. `transfer()`
and `transform()` say so (`thermal_valid_`). A circuit's step writes its cells through `World::conduct` alone, and said nothing. So
the heat solve that follows began from the temperatures of before the current's heat and matter, in every electrolysis and every
battery: the heat itself was kept (energy is conserved, T2 and E1 never broke), but it was conducted on a step late, and the
solve's bound (no cell past its network's extremes as the heat began) was held to the wrong start.

It is what T-CORE-18 was. The supply lab's potassium iodide split at 0.3 A broke T1 or J3 when a wall's conductance changed a little
(Stage 663, `docs/TDD_663_WALL_JUNCTIONS.md` §6; again by Stage 992's mend of the walls' sliver). Measured there, step 863: cell 17,
a speck of 2.3e-4 J/K, was solved as if at 298.345 K when it stood at 298.368 K. Its 3.5 µJ then left it at 298.38314 K, past
the 298.374977 K its network began with. The check was right.

## 2. The mend

`circuit.cpp`: each cell a circuit's step wrote is derived again. In debug builds `thermal()` asserts that what it hands out is of the
cell as it stands, so a path that forgets stops there. No limit moves.

| Phase | What | Test |
|---|---|---|
| 1 | The circuit's cells derived again | `test_electrolysis.cpp` (Stage 1016) |
| 2 | The assertion in debug builds | every debug run |
| 3 | The supply lab's split on Stage 992's walls | `test_supply_lab.cpp`, its 21st |
| 4 | The records | §4 |

## 3. The test

`test_electrolysis.cpp`: a beaker of copper sulfate and acid held to the room by an edge of 1e7 W/K, settled, then one step at 0.2 A
between copper rods. The current gives the liquid 1.5636 mJ. The step's conduction took none of it to the room before, and takes
1.563584 mJ now (within 1 %, the limit as first written). Tried first at 5 A: past copper's limit hydrogen comes, and 7 % of what is
given is no heat. The liquid's temperature after the step is not read, since its ions settle after the heat.

Found beside it, older, and left (roadmap T-CORE-20): with the rods and the liquid at two temperatures J4 breaks by 1.4e-5 J.

## 4. Records

The six experiments with a circuit (battery, electroplating, galvanic_cell, iodide_electrolysis, nernst, specific_heat) move their digests;
no reading moves beyond its instrument's resolution, the most by 0.036 of one (in electroplating). Their steps and instructions
stand as main's: battery's 3.3 times its record is main's own (reported 2026-12-23, Stage 909 mends it; 34.7 G here, 34.4 G without
this stage).
