# TDD 1588: puzzle 65a, blue into brown

**Spec:** `docs/roadmap/PUZZLE_WALKTHROUGHS.md` 65a (iteration 4, new, the user's round 3 on 66; approved, q1481). Number `"65a"`
(Stage 1470's form).

## What changes

- `data/puzzles/blue_into_brown.json`: 50 g of water with 2 mmol of iron(III) nitrate (brownish); 0.4 g of copper hydroxide (4.1 mmol)
  as blue flakes in a 50 mL beaker, which stands in for the walk-through's dish (there is no dish glassware); a funnel with paper
  over a flask.
- One goal, judged on the flask: water ≥ 40 g, iron(III) and its hydroxo ion each ≤ 1 µmol (66's limits).
- `data/puzzles.json`: 65a after 65 in `bases`, with its hints and explanation from the walk-through.
- `data/sources.json`: the bench's design row.
- No lab, screen or kernel code. The swap runs on reactions already in the tables (`hydroxide_dissolution`, `iron_iii_hydrolysis`,
  `iron_iii_hydroxide_precipitation`), as in 66 (Stage 1336).

## Runs (`native/tests/game/test_puzzles_1588.cpp`)

| Way | Flask | Goal |
|---|---|---|
| Flakes in, stirred 10 min, filtered | (fill in: pH, mmol copper, µmol iron) | met |
| The brown water through the paper alone | about 2000 µmol of iron | not met |
| Flakes in, unstirred 10 min, filtered | (told) | (told) |
| The water poured through the flakes laid on the paper | (told) | (told) |

The finish should be near pH 5, where the copper hydroxide's balance with copper ions holds iron(III) hydroxide's to about 1e-11 M.

No record moves: a puzzle's bench is not digested.
