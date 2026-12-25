# Stage 1337: puzzle 77, copper all the way round

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "77. Copper all the way round" (S, the last of
"Gases that hurt, and the hood"): the last of the walkthroughs the inbox had probed (2026-12-25). Stacked on 1336.

Puzzle 16 stays held (inbox, 2026-12-25): the tube in crushed ice levels off 1.35 to 1.4 C above the bowl, stirred or
not (the tube stirred: 1.40 C at 35 min; the bowl stirred too: 1.395 C); Wall has the bench, to look for a source
before calling it a fault.

## What it does

- `data/puzzles/copper_round.json` (S): 1 g of copper dust in a dish; 20 mmol of sulfuric acid in 60 g of water; 45
  mmol of caustic soda in 40 g; 1.2 g of iron dust; two cups of hydrochloric acid; a burner; two funnels over two
  flasks, a third flask. One goal, handed in: at least 0.9 g of copper, at most 5 mg each of iron, black copper oxide
  and blue copper hydroxide.
- Its entry in `data/sources.json`, with `"refs": []`; its test in `native/tests/game/test_puzzles_1337.cpp`.

## Tests

With no CHEM_ASSERT, the walkthrough's road, each step as it reads:
- burnt black on the burner at full (the dish at 710 to 735 C): 0.19 g of copper left at 5 min, none at 15 (1.25 g of
  black);
- into the sulfuric acid, kept near 92 C: all of it blue, 15.7 mmol of copper, pH 1.9;
- the caustic soda: 1.53 g of blue flakes, no copper left in the water (pH 11.9); filtered 40 mL at a time;
- the flakes into hydrochloric acid: blue again, 15.7 mmol;
- the iron dust, an hour: 1.00 g of copper and 0.30 g of iron. Filtered and handed in so: not met.
- The second acid, kept at 85 C for 20 min: no iron left; filtered: 1.00 g of copper alone. Met (the walkthrough has
  0.92 g).

## Records

No record moves.
