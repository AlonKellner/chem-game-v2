# Stage 1309: puzzles 54, 55 and 56, two clear waters make a solid

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "54. The chalk off the rust, with only a strong
acid" (last of "Strong acids and weak ones"), "55. Clean chalk out of dirty chalk" and "56. Pure water" (the new section
"Two clear waters make a solid"); and puzzle 52's second portion of chalk, after Puzzle's question (2026-12-25). Stacked
on Stage 1308.

## What it does

- `data/puzzles/sharp_or_deep.json`: a second 2 g of chalk (`chalk_2`), the walkthrough's "fresh portion" for the try
  after the strong acid.
- `data/puzzles/chalk_off_rust.json` (R): rust and chalk as one powder; 30 mL of strong hydrochloric acid, the only acid;
  table salt, saltpetre and sodium acetate; a funnel over a flask. One goal on the funnel: the rust with no chalk.
- `data/puzzles/clean_chalk.json` (R): 1 g of chalk with 1 g of sand (quartz, not the barium sulfate R13 stood in);
  thin acid; washing soda water; a burner, an ice bath, an empty beaker, a funnel over a flask. One goal on the funnel:
  at least 0.9 g of chalk, no sand.
- `data/puzzles/pure_water.json` (R): thin sulfuric acid twice; caustic soda and baryta water of its own amount; a funnel
  over a flask. One goal on the flask: at least 50 g of water with at most 10 umol each of sodium, sulfate and barium.
- Their entries in `data/sources.json`, with `"refs": []`; their tests in `native/tests/game/test_puzzles_1309.cpp`.

## Tests

With no CHEM_ASSERT:
- 52: the strong acid tried first leaves chalk lying; a fresh portion into the vinegar, handed in: met. The vinegar
  poured into the strong acid's cup instead: no chalk left, handed in: met as well.
- 54: the acid alone (pH −0.2), or with table salt (pH −0.6): no rust on the paper. With sodium acetate (pH 4.1): 0.50 g
  of rust, no chalk. Met.
- 55: the acid takes all of the chalk, the sand stays (poured off). The clear water boiled down: no chalk. The soda water
  into it: 0.92 g of chalk, filtered 0.93 g, no sand. Met.
- 56: caustic soda: the flask's water holds 0.23 g of sodium and 0.48 g of sulfate. Not met. Baryta water: 6 umol of
  sulfate and 0.2 umol of barium in 100 g of water. Met.

## Records

No record moves.
