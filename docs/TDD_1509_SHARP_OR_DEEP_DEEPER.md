# Stage 1509: puzzle 52 at 1 M hydrochloric acid against 5 M vinegar (GAME_SPEC §13.7 Puzzles)

**Asked by:** Puzzle (the lead), from the walk-through's round 3 on 52, approved by the user in q1481.

## Behaviour
Puzzle 52's strong acid is five times stronger (0.2 M -> 1 M, 50 mmol) and its vinegar five times deeper (1 M -> 5 mol/kg,
250 mmol); each dish holds 4 g of chalk (was 2 g), the grains the same size (two million). The strong acid takes rust at
once and eats 2.5 g of the chalk (2.25 g after a 5 mL sample), then stops; the vinegar barely touches the rust and takes all
4 g. The goal (handed in, slot 1) asks 0.0396 mol of calcium dissolved and at most 0.01 g of chalk: the acid's cup can hold
0.025 mol at most, so only the vinegar, or the vinegar poured onto the acid's leftover, meets it.

## Why these numbers
With 2 g and 1 M acid both cups would take it all (2.5 g); 4 g leaves 1.5 g in the acid. The rust pinch in 5 mL of 5 mol/kg
vinegar: 0.4 mg (ideal) to 1.0 mg (Davies) of 20 mg dissolves (Fe(OH)3 + 3 H+, logK 3.19 from the species' thermo; acetic
acid pKa 4.767): "lies whole" is held as 85 % left, set before the run.

## What the engine does not do
The chalk's dissolution is at its balance where acid meets it (reactions.json, law "equilibrium"): the vinegar fizzes about
as fast as the acid, mixing-bound. A carbonate rate law (Plummer, Wigley and Parkhurst 1978) would be Chem's; the explain
text no longer says "gently".

## Tests
`test_puzzles_1509.cpp`: rust and chalk in each cup (A fails, B meets); the second portion (A first, then the fresh dish in B,
or B poured onto A). Stage 1308's and 1309's 52 cases removed (the bench they played changed).
Numbers from the run (6/6 with 1308's and 1309's other cases): A takes the rust (none of 0.02 g left, pH 0.09) and eats the
chalk down to 1.74 g in 5 min, 1.75 g at 30 min (0.90 g of calcium, pH 6.5); B leaves 0.0178 g of the rust (89 %, pH 2.03)
and takes all 4 g within 5 min (1.60 g of calcium, pH 4.1). A first, then 1.50 g stay; the fresh dish into B, or B poured
onto A's chalk, meets the goal. Nothing foamed over (each cup's water within 0.5 g). A's 1.75 g against the sums' 1.75 g.

## Records
No record moves (a puzzle bench only).
