# Stage 1276: puzzles 21, 29 and 30, heat makes room and cold from salt

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3. The inbox's answer to q1199. Stacked on Stage 1266
(the catalogue it adds to). The first puzzle stage with its tests in a file of its own (the inbox, 22:24):
`native/tests/game/test_puzzles_1276.cpp`.

## What it does

- `data/puzzles/too_little_water.json`, puzzle 21 (R), in "Heat makes room" before 22: 20 g of saltpetre, 30 mL of
  water, a burner, no more water. The goal: all the saltpetre dissolved.
- `data/puzzles/no_cold_bath.json`, puzzle 29 (R): a tube of 10 mL of water, a bowl of crushed ice with a little
  meltwater, a jar of salt (R11 a22, D). The goal: the tube's water frozen.
- `data/puzzles/cold_without_ice.json`, puzzle 30 (R): 30 mL of water, 10 g of salt, 10 g of saltpetre, no ice (R11 a24).
  The goal: the water below 12 °C (the goal term `celsius`).
- The section "Cold from salt" after "Heat makes room"; its own entry in `data/sources.json`, with `"refs": []`.

**Left out:** 23 (filter it hot) and 24, 26, 27 (only written); 25 and 28 come next.

## Tests

`test_puzzles_1276.cpp`, both paths each:
- 21: stirred 15 minutes, 13.0 g stays, the cup at 13 °C (the walkthrough: 11 g); heated to 58 °C, all gone.
- 29: in the ice alone the tube stays at 1.6 °C, no ice (the walkthrough: 1.6 °C); salt stirred into the ice, the bowl
  at −22.9 °C and the tube 10 g of ice at −21 °C.
- 30: salt takes the water to 18.1 °C, saltpetre to 9.6 °C in two minutes (the walkthrough: 18 and 9.6).

## Records

No record moves.
