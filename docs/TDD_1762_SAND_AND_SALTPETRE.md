# Stage 1762: two puzzles: 9, clean sand, and 59, saltpetre from two other salts

**Why.** The third group of the approved walk-throughs that were not in the game (the user, 2026-12-29T18:03:44Z and 18:05:44Z; Stages 1760 and 1761
are the first two). 9 stands in the section of waiting and pouring before 10, 59 in "halves" between 58 and 60.

**What changes.** Data only: two benches (`small_jug`, `saltpetre_from_two`), their catalogue rows, design rows and steps.

## Where they differ from the walk-throughs

| Puzzle | Written | Built | Why |
|---|---|---|---|
| 9 | a water tap that never runs dry; a funnel, a flask; "from the tap" | a jug of 75 mL, a waste beaker; "from a small jug" | the tap left running over the dish leaves under a millionth of the salt in 20 s, over the brim: no riddle |
| 59 | 17 g and 15 g in 30 mL; 8 g asked; the cold bath | 26 g and 23 g in 52 mL; 7 g asked; no bath; 20 g of spare water | in 30 mL 1.8 g of solid table salt comes with the crystals, slow to rinse away; a beaker put into ice from the boil cracks; the water is for a cup boiled down too far |

## Goals against what the solution reaches (trial runs, `chem_tool`)

| Puzzle | Goal | Scripted solution | Other ways |
|---|---|---|---|
| 9 | 15 g of sand, at most 1 % of its salt | 20 g, 0.42 % in five parts | four parts 0.69 %, three 1.2 %, two 2.2 %, all at once 3.9 % |
| 59 | 7 g of saltpetre, at most 0.15 g of chloride | 15 g, 0.03 g after three rinses (0.08 g after two) | one rinse 0.22 g, none 1.8 g |

59 boiled 4 min past clear, with the spare water given back: 11.7 g. Boiled 7 min past clear and given it, 0.76 g of solid table salt is still there
after three rinses: too long boiled, the bench is started again.

## Tests

`native/tests/game/test_puzzles_1762.cpp`: 9 in five parts, in three, in halves and all at once; 59 by its solution, unrinsed, with one salt alone,
and boiled 4 min too long with the spare water given back. PZ1 plays each solution.

## Not covered

Nobody has played them by hand yet.
