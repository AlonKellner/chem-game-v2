# TDD 1585: puzzle 55a, make these solids

**Spec:** `docs/roadmap/PUZZLE_WALKTHROUGHS.md` 55a (iteration 4, new, the user's round 3 on 56; approved, q1481). Number `"55a"`
(Stage 1470's form).

## What changes

- `data/puzzles/make_solids.json`: ten 50 mL beakers of 20 g of water in five side-by-side pairs:
  - washing soda water (4.4 mmol) and calcium water (4 mmol CaCl2);
  - baryta water (2 mmol, 56's 0.1 M) and thin sulfuric acid (2.4 mmol);
  - three caustic sodas (8.4 mmol each), each beside one of: blue water (4 mmol CuSO4), a pale brown water with iron in it (2.6 mmol
    Fe(NO3)3), and a clear water with zinc in it (4 mmol Zn(NO3)2, 2.1 hydroxides to a zinc as in 67's 13 mL);
  - five funnels with paper and two flasks.
- Five handed-in goals: chalk, barium white, blue flakes, rust and zinc white. Each is its solid at 80 % of what its pair makes (0.32,
  0.37, 0.31, 0.22 and 0.31 g) and each other solid ≤ 0.01 g and at most 1 g of water on the handed-in item (Stage 1606). The bench is not secret: the reaction's notice and sign name the solid,
  as the walk-through's "Then" asks.
- `data/puzzles.json`: 55a after 55 in `two_waters`, with its hints and explanation from the walk-through.
- `data/sources.json`: the bench's design row.
- No lab, screen or kernel code.

## Runs (`native/tests/game/test_puzzles_1585.cpp`)

| Way | On the paper | Goal |
|---|---|---|
| Each pair mixed, filtered, handed in under its name | the pair's solid and at most a gram of water (the runner's messages, Stage 1606) | all five met |
| The other way round (zinc into base, acid into baryta) | | met |
| Barium white handed in as chalk; chalk as zinc white | | not met |
| Blue pair and zinc pair into one 250 mL flask (Stage 1606: the first test poured 80 mL into a 50 mL beaker, part spilled; a flask has the room) | blue flakes and zinc white together | neither met (each handed in in turn) |
| The blue cup handed in whole, unfiltered | the solid with 40 g of water | not met: the solid is separated from its water (Puzzle: "the solid you separate"), by the paper or by pouring a settled cup off (0.1 g of pore water left); each goal holds at most 1 g of water, as puzzle 71's `base_leaves` does (Stage 1606, closes an exploit) |

No record moves: a puzzle's bench is not digested.
