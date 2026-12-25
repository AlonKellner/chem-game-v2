# Stage 1316: puzzles 65, 67, 68 and 69, bases bring metals out

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "65. The blue out of the water", "67. The white that
vanishes", "68. Too much, on purpose" and "69. The base that cannot go too far", in the new section "Bases bring metals
out, acids take them back". 66 is only written (its Run line), so left. Amounts from R12's scripts (a2, a7, a17).
Stacked on 1313.

## What it does

- `data/puzzles/blue_out.json` (R): 50 g of water with 5 mmol of copper sulfate; 12 mmol of caustic soda; 20 mmol of
  acid; an ice bath; a funnel with paper over a flask, a second flask. Two goals: at least 0.45 g of the blue on the
  paper; at least 60 g of water in the flask with at most 10 umol of copper.
- `data/puzzles/white_vanishes.json` (R): 50 g of water with 5 mmol of zinc nitrate; 40 mmol of caustic soda; 20 mmol
  of acid; a funnel over a flask. One goal: at least 0.4 g of zinc's white on the paper.
- `data/puzzles/too_much.json` (R): 4 mmol of zinc and 3 mmol of iron(III) nitrate in 50 g of water; 50 mmol of
  caustic soda; 60 mmol of nitric acid; bromothymol blue; two funnels over two flasks. Two goals: the rust alone (at
  least 0.3 g, at most 10 mg of white) on the first paper; the white alone (at least 0.33 g, at most 10 mg of rust) on
  the second.
- `data/puzzles/weak_base.json` (R): 4 mmol of aluminium chloride and 2 mmol of iron(III) nitrate in 50 g of water; 40
  mmol each of caustic soda and ammonia; a funnel over a flask. One goal: at least 0.25 g of aluminium's white on the
  paper.
- Their entries in `data/sources.json`, with `"refs": []`; their tests in `native/tests/game/test_puzzles_1316.cpp`.

## Tests

Filtering is by hand, a second at a time with the paper let drain between.
- 65: the blue water through the paper: 0.32 g of copper in the flask. The soda first: 0.49 g of flakes on the paper,
  no copper in the flask (pH 12.4). Met.
- 67: all of the soda: 0.03 g of the white (pH 13.2), not met. Then the acid 2 mL at a time while the white grows:
  0.40 g on the paper. Met. The cup's 30 mL runs out before the white stops growing, so on this bench "stop at the
  thickest" is "all of the acid".
- 68: the soda with care (20 mL): 0.32 g of rust and 0.38 g of white on the first paper together, not met. All of the
  soda: 0.32 g of rust alone on the first paper; 24 mL of acid then 1 mL at a time while the white grows: 0.36 g of
  white alone on the second. Met. The white is thickest at about 27 mL (0.40 g); 30 mL takes it to 0.25 g.
- 69: all of the caustic soda: pH 13.2, no white on the paper, not met. All of the ammonia: pH 9.6, 0.27 g of white
  (R12 a17's 0.272). Met.

## Records

No record moves.
