# Stage 1634: the goals review, puzzle 25 (PZ1)

**Goal read:** at least 2 g of solid saltpetre on the funnel (`data/puzzles/first_crystal.json`, `crystals`): an amount term, no purity term.

**Exploit run on the old goal first** (Stage 1608's rule): the cold cup, stirred with no seed, an hour: 2.76 g of solid; the same, filtered: the goal is met. The probe by five minutes (runner, run 52101987807): 0 g at 5, 10, 15 min; 0.006 g at 20; 2.21 g at 25; 2.47 g at 30; 2.76 g at 60. The cold alone for an hour: 0.0006 g. The room, stirred an hour: 0 g.

**Ruling (the one for puzzle 7, the Inbox for the user's simulationist rule):** a stirred supersaturated cup starts by itself in the kernel's law (Chem's Stage 1294, landed, judged a stirred over-full cup's crash physical: the walk-through's 'On Chem's Stage 1294' paragraph; the unseeded start at 20 to 25 minutes is that law's). It is not an exploit of the goal but physics, and costs the player some 25 minutes of stirring after the cooling, against the seed's five to ten. The goal stays; the puzzle says it true.

**Changes:** the explanation's closing line (data/puzzles.json) says a crystal starts far sooner on one of its own kind and that an unseeded cup, stirred a long while, starts by itself after some twenty minutes; the walk-through's goals-review paragraph; `test_puzzle_goals_1634.cpp` holds the measured numbers (cold alone clear an hour; stirred 15 min clear; stirred 30 min above 2 g and the goal met; the room's stirred cup nothing). No kernel change, no record.

The salt's pinch, tipped in and stirred 30 minutes: 2.37 g of saltpetre solid (the pinch is no seed: the unseeded cup starts as it does; at 20 minutes it holds 0.0001 g). Held by the test (`> 2 g`).
