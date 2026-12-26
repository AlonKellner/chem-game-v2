# Stage 1301: puzzles 39 and 40, the heat and the salt of acid and base

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "39. Hot without a fire" and "40. Salt from two that
bite", in "A little of a cup tells about all of it" after 37 and 38. Stacked on Stage 1290.

## What it does

- `data/puzzles/hot_without_fire.json` (R): 25 mL of strong hydrochloric acid (0.25 mol in 20 g of water), 28 g of
  saltpetre, 25 mL of water, 25 mL of strong caustic soda (0.25 mol in 23 g of water), no burner. One goal: all of the
  saltpetre dissolved in the acid's cup. 28 g, not the walkthrough's 18: with 18 g the bench's water would take it all
  cold, and the heat would teach nothing.
- `data/puzzles/salt_from_two.json` (R): 40 mL each of 1 M acid and 1 M caustic soda, chalk, an empty dish, a burner. One
  goal: at least 2.2 g of table salt, dry, in the dish (the dish, so that either way of pouring one into the other is met).
- Their entries in `data/sources.json`, with `"refs": []`; their tests in `native/tests/game/test_puzzles_1301.cpp`.

## Tests

With no CHEM_ASSERT:
- 39: into the acid, 21.0 g lie; the water in, 13.3 g at 10.1 °C. Not met. The soda's own water, with no soda in it,
  still leaves 11.1 g. The caustic soda in: 48.3 °C and none left. Met.
- 40: the acid boiled alone half an hour goes whole, no salt (a syrup of 2 g until Stage 1364 gave it its gas); the soda alone stays 2 g of syrup. Both into the dish, boiled
  dry: 2.32 g of table salt. Met.

## Records

No record moves.
