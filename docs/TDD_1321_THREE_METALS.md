# Stage 1321: puzzle 76, three metals in one water; puzzle 67's acid past the white's thickest

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "76. Three metals in one water" (T), in the section
"Gases that hurt, and the hood"; and "67. The white that vanishes" (Stage 1316), its acid cup made larger at Puzzle's
ask (2026-12-25): with 30 mL the cup ran out before the white was thickest, so its lesson, stop where it is thickest,
never showed. Amounts from R12's script a16. Stacked on 1320. The walkthrough's hood and gear are not in the lab yet.

## What it does

- `data/puzzles/three_metals.json` (T): 3 mmol each of iron(III), copper and aluminium in 50 g of water; caustic soda;
  acid in two cups; ammonia; strong caustic soda; the first dye; two funnels over two flasks, a third flask. Three
  goals, handed in: the brown (at least 0.3 g of rust), the blue (at least 0.25 g of copper hydroxide) and the white (at
  least 0.19 g of aluminium hydroxide), each with at most 10 mg of either other.
- `data/puzzles/white_vanishes.json`: the acid 40 mmol in 60 g (was 20 mmol in 30 g); the goal at least 0.38 g (was
  0.4).
- Their entries in `data/sources.json`, with `"refs": []`; the tests in `native/tests/game/test_puzzles_1321.cpp`.

## Tests

With no CHEM_ASSERT. Filtering: the liquid through the paper 40 mL at a time, then the solids scraped after it.
- 67: all of the soda, then the acid 2 mL at a time: the white 0.03 g, growing to 0.496 g at 44 mL, 0.46 g at 46,
  0.33 at 50, none at 60. All of the acid: nothing on the paper, not met. Stopped at the first step that thins it:
  0.46 g on the paper. Met.
- 76: the caustic soda with care (25 mL): 0.32 g of brown and 0.22 g of white on the paper together (the brown falls first, then the white; the blue needs nearly all of the soda), handed in as the brown, not met.
  The way: all of the caustic soda: 0.32 g of rust and 0.29 g of blue on the paper, the white in the water. Acid 9 mL,
  then 1 mL at a time: 0.21 g of the white back (R12 0.234). Brown and blue off the paper into the small cup of acid;
  all of the ammonia: the brown falls (0.32 g on the second paper), the copper stays as its ammine, deep blue. Strong
  caustic soda into it: 0.29 g of blue at once. Handed in: all three met. R12's script boiled the ammonia off after;
  on the engine that turns the blue black (copper oxide), and the walkthrough has no boiling, so the bench has no burner.

## Records

No record moves.
