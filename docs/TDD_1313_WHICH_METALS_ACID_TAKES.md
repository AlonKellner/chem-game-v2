# Stage 1313: puzzles 62 and 64, which metals acid takes

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "62. The copper out of a grey dust" and "64. Red
copper out of blue crystals", in the new section "Which metals acid takes". 63 (blue crystals from copper burnt black) is
left: its last step is crystals out of a cooled cup, which waits on Chem's Stage 1294 with 25, 28 and 59. Stacked on 1312.

## What it does

- `data/puzzles/copper_from_dust.json` (R): 0.5 g each of iron and copper dust, 30 um, mixed; water; 50 mL of 1 M
  hydrochloric acid; a burner; a funnel over a flask. One goal on the funnel: the copper, with at most 5 mg of iron.
- `data/puzzles/copper_from_blue.json` (R): 2.5 g of blue crystals with 2 g of sand; water; iron dust, a little less
  than the copper; a funnel over a flask, a second flask, an ice bath, a burner. One goal, handed in: at least 0.5 g of
  copper, no iron, no sand.
- Their entries in `data/sources.json`, with `"refs": []`; their tests in `native/tests/game/test_puzzles_1313.cpp`.

## Tests

With no CHEM_ASSERT:
- 62: water: both metals on the paper. Cold acid an hour: 0.47 g of iron left (the walkthrough's figure), on the paper
  with the copper. Hot acid (the burner two minutes, to 101 °C, then off): no iron, and 0.50 g of copper on the paper.
  Met. The engine's hot iron goes in two minutes, the walkthrough's ten.
- 64: the blue water boiled dry: no copper. The iron dust into it, stirred: 0.57 g of copper and no iron within half
  an hour (the walkthrough, and R13, three hours). Handed in: met.

## Records

No record moves.
