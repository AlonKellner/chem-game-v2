# Stage 1335: puzzles 33, 41, 45 and 48, spend the acid, four clear cups, one dye and a little base, green

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "33. Spend the acid on the first pile" (in "A base
undoes acid"), "41. Four clear cups" (in "A little of a cup tells about all of it"), "45. One dye, and a little base"
and "48. Green" (in "pH and the dye"): the rest of the "only written" walkthroughs the inbox chose (2026-12-25), none
needing an engine change. Stacked on 1334.

## What it does

- `data/puzzles/spend_the_acid.json` (R): two piles, each 3 g of table salt and 1 g of chalk; 30 mL of 0.6 M
  hydrochloric acid (0.9 g of chalk's worth); two empty cups. One goal on the second pile: at least 0.9 g of chalk, at
  most 10 mg of salt.
- `data/puzzles/four_clear_cups.json` (T): 1 M acid, 1 M caustic soda, 0.5 M salt water and water, at different
  heights; eight tubes; chalk crumbs; a dish; a burner; four named jugs. Four goals, each jug by its pH, chloride or
  sodium.
- `data/puzzles/one_dye_a_little_base.json` (R): two cups of 0.01 M acid and two of water; the first dye (bromothymol
  blue); a dropper of 0.1 M caustic soda; eight tubes; two jugs.
- `data/puzzles/green.json` (R): 50 mL of pH 4 acid with the first dye; 1 M caustic soda; a jug of water; a
  measuring glass; two cups. One goal on the cup: pH 6.0 to 7.6, the dye's green on its label.
- Their entries in `data/sources.json`, with `"refs": []`; their tests in `native/tests/game/test_puzzles_1335.cpp`.

## Tests

With no CHEM_ASSERT.
- 33: the acid straight on the second pile: 0.10 g of its chalk left, not met. Spent on the first pile (pH 6.06 after,
  0.10 g of its chalk left), poured off onto the second, stirred and poured off: 1.00 g of chalk, no salt. Met.
- 41: by height, not met. A crumb in a little of each: one fizzes (the acid); the acid found with a crumb in each of the
  others: one lies still (the caustic soda); 2 mL of one of the two left boiled dry: a crust (salt water). Met.
- 45: the dye alone: 0.5 % and 0.0003 % blue, all yellow; by order, not met. A drop (0.05 mL) of the soda in each
  dyed tube: the water tubes 99.98 % blue (pH 11.2), the acid ones yellow (pH 2.2). Met.
- 48: the smallest pour of the strong soda: pH 11.0, blue, not met. Thinned 10 000 times (1 mL into 99 mL, twice):
  green (pH 6.3) after 67 mL, and still green 30 mL later. The walkthrough reckoned 50 mL and 0.7 mL of room; the
  water in the game holds the air's carbon dioxide (pH 5.3, as in 44), which takes up such thin soda, so the band is
  wide. Told to Puzzle.

## Records

No record moves.
