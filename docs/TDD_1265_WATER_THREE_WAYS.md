# Stage 1265: puzzle 15, water three ways

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, the section "Ice, water and steam". The inbox's answer
to q1199. Stacked on Stage 1262 (the catalogue it adds to).

## What it does

- `data/puzzles/water_three_ways.json`, puzzle 15 (I): 30 mL of water in a cup, 10 mL in a test tube, a burner, a cold
  bath (110 g of ice, 15 g of water, 40 g of salt, stirred a minute as the bench is set out; its label "ice and salt,
  −22 °C"), as R11 a22 ran it. The goals: the cup boiled empty, the tube's water frozen.
- The section "Ice, water and steam" after "A liquid gets full"; its own entry in `data/sources.json`.

**Left out:** puzzle 16 (two thermometers that wait): its walkthrough is only written, not run (q1199: Run: both first).

## Tests

`native/tests/game/test_puzzles.cpp`, read every 30 s: the cup boils at 100.2 °C from 25 g down to 4.6 g, empty by
about 8 minutes (R11: 415 s); the tube in the bath waits at 0.00 °C while its ice grows from 1.7 to 10 g, then falls to
−22 °C. Both goals met.

## Records

No record moves.
