# Stage 1320: puzzles 71, 72, 73 and 75, gases that hurt

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "71. The base that leaves", "72. Ammonia keeps the
copper", "73. Blue water with no acid in it" and "75. Not that one", in the new section "Gases that hurt, and the hood".
70 is only written (no hood, health bars or gear in the lab yet); 74 runs only with magnesium in iron's place; 76 (three
metals in one water) is a stage of its own. The walkthroughs' hood and gear are left out of 71 and 72: the lab has none
yet. Amounts from R12's scripts (a7, a8). Stacked on 1316.

## What it does

- `data/puzzles/base_leaves.json` (R): 3 g of table salt and 1 g of sal ammoniac as one powder; water; caustic soda as
  much as the sal ammoniac; an ice bath; a funnel over a flask; a burner. One goal on the cup: at least 3.5 g of salt,
  at most 20 mg of sal ammoniac, at most 1 g of water.
- `data/puzzles/ammonia_keeps_copper.json` (R): 3 mmol each of copper and iron(III) nitrate in 50 g of water; 50 mmol
  of caustic soda; 100 mmol of ammonia; a funnel over a flask. Two goals: at least 0.3 g of rust on the paper with at
  most 5 mg each of the blue and of black copper oxide; at least 2.5 mmol of copper as its ammine in the flask.
- `data/puzzles/blue_no_acid.json` (R): 10 mmol of sulfuric acid in 60 g of water; 2 g of black copper oxide; caustic
  soda; a funnel over a flask; a burner. One goal on the flask: at least 9 mmol of copper, pH at least 3.3, no black.
- `data/puzzles/not_that_one.json` (R): two portions of 0.3 g each of magnesium and aluminium; 60 mmol of acid; 100
  mmol of caustic soda; a funnel over a flask; a burner. One goal on the paper: at least 0.28 g of magnesium, at most
  20 mg of aluminium.
- Their entries in `data/sources.json`, with `"refs": []`; their tests in `native/tests/game/test_puzzles_1320.cpp`.

## Tests

With no CHEM_ASSERT. Filtering is the liquid poured through, then the solids scraped after it (R12's).
- 71: boiled dry as it is: 2.94 g of salt and 0.80 g of sal ammoniac (R12 0.89), not met. The caustic soda first:
  3.93 g of salt (R12 3.95), none of the sal ammoniac. Met.
- 72: all of the caustic soda: 0.32 g of rust and 0.24 g of black on the paper, nothing in the flask, not met. The
  engine's blue flakes go black (copper oxide) within a quarter of an hour in that much base (at 20 to 30 mL of the
  soda they stay blue, 0.29 g); the walkthrough says blue. All of the ammonia: 0.32 g of rust alone on the paper, and
  0.39 g of copper's ammine (deep blue) in the flask. Met.
- 73: 0.8 g of black kept near 90 C eight minutes: 0.15 g left, the flask pH 2.0, not met. 2 g: 1.21 g left on the
  paper, 9.95 of 10 mmol of copper in the flask, pH 3.7 (R12's figures). Met.
- 75: acid: the magnesium gone, 0.30 g of aluminium on the paper, not met. Caustic soda brought to 80 C, a quarter of
  an hour: 0.30 g of magnesium and 14 mg of aluminium on the paper. Met.

## Records

No record moves.
