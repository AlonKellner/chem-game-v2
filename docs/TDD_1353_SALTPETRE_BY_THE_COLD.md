# TDD 1353: puzzles 24, 25 and 28: saltpetre by the cold

GAME_SPEC §13.7 Puzzles; `docs/roadmap/PUZZLE_WALKTHROUGHS.md` (iteration 3; Puzzle's wording, stage-677). Stacked on
Stage 1294 (saltpetre's own growth and breeding), which these benches need: before it, a seed in ice grew 0.18 g in
twenty minutes and stirring bred nothing.

## Benches

| puzzle | bench | asked |
|---|---|---|
| 24, saltpetre back, by the cold | `cold_back.json`: 40 g of water, 12.5 g of saltpetre (full at 20 C), 0.3 g of its grains; a 1000 mL ice bath; a funnel with paper over a flask; a burner | at least 5 g of saltpetre on the paper |
| 25, the first crystal | `first_crystal.json`: 40 g of water, 8 g of saltpetre, no grain; a 250 mL ice bath; a pinch of table salt, one of saltpetre (0.1 g in 1000 each); a funnel over a flask | at least 2 g on the paper |
| 28, both of them, solid and alone | `both_alone.json`: 22 g of saltpetre and 10 g of salt in one powder; 40 g of water; a 1000 mL ice bath; a pinch of saltpetre; two funnels over two flasks; a burner | 8 g of saltpetre with no salt (≤ 0.1 g), 5 g of salt with no saltpetre |

25's 8 g is a window (Flow's runs on 1294, chosen by Puzzle): stirred unseeded twenty minutes it stays clear, seeded
it gives 2.5 g; from 9 g a stirred cup crashes alone within 5 to 12 minutes. The edge comes from the first-speck law,
still the soluble salts' stand-in (Chem's open item in 1294): when saltpetre has its own, this test tells whether it moved.

## Tests (`native/tests/game/test_puzzles_1353.cpp`)

| puzzle | play | reads |
|---|---|---|
| 24 | filtered at once | 0.30 g on the paper: not met |
| 24 | still in the ice 20 min | 0.70 g |
| 24 | stirred in the ice 20 min, filtered | 7.25 g out, 7.12 g on the paper: met |
| 25 | 10 min cold | 0 g |
| 25 | the salt's pinch, stirred 20 min | 0.0002 g: not met |
| 25 | the saltpetre's pinch, stirred 20 min | 2.75 g out, 2.63 g on the paper: met |
| 28 | dissolved hot (67 C), into the ice, seeded and stirred 15 min | 14.6 g of saltpetre, no salt; 14.5 g on the first paper |
| 28 | what came through boiled to 7 g of water (120 C), filtered hot | 7.35 g of salt, no saltpetre; 7.39 g on the second paper: met |

Boiled to 10 g of water (the walkthrough's first figure) the flask held 6 g of its 10 g of salt at 128 C, beside the 7.5 g
of saltpetre still dissolved: 4.0 g out, below the goal. Puzzle's text now says about 7 mL.

No record moves.
