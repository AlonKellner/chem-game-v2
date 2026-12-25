# Stage 1255: puzzle 7, the cloud that never settles

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, the section "Wait, or stop it on the paper" (Stage
1253's, which left it out). The inbox's answer to q1199. Stacked on Stage 1253.

## What it does

- `data/puzzles/cloud.json` (R): 50 mL of water with 0.2 g of Stage 1166's fine clay (kaolinite, 1.5 um), an empty cup,
  a funnel with paper over a flask. The goal: 40 mL of clear water in the flask (at most 0.002 g of the clay).
- The bench opens cloudy: its `setup` (Stage 79) stirs the clay up for a minute as it is set out. A bench file puts a
  solid on the bottom, and Stage 1253's first try waited and poured an unstirred cup: nothing went over.
- In the catalogue after puzzle 6; its own entry in `data/sources.json`.

## Tests

`native/tests/game/test_puzzles.cpp`: poured by hand through the paper, 50.0 g of water and no clay in the flask, met.
Waited ten minutes and poured off by hand, 0.1998 g of the 0.2 g goes over (Chem measured 91 % to 99.9 % for 2 to 10 s
pours). A typed `"ml"` pour decants and carries no solid at all, by design; Chem raises that with the inbox.

## Records

No record moves.
