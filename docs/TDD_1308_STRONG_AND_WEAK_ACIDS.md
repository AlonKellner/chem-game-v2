# Stage 1308: puzzles 51 and 52, strong acids and weak ones

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "51. Rust, whole and clean" and "52. Sharp, or deep?",
in the new section "Strong acids and weak ones". Puzzles 49 and 50 come before them and are left for now: both turn on
secret vessels (the pH hidden), and no puzzle bench is secret until the user's review of iteration 3. Stacked on 1305.

## What it does

- `data/puzzles/rust_clean.json` (T): 0.5 g of rust and 1 g of chalk as one powder; 30 mL each of 2 M hydrochloric acid,
  1 M vinegar and water; a funnel with paper over a flask. One goal on the funnel: at least 0.45 g of rust, at most
  0.01 g of chalk.
- `data/puzzles/sharp_or_deep.json` (R): 2 g of chalk; 50 mL of 0.2 M hydrochloric acid and 50 mL of 1 M vinegar; two
  pinches of rust; two tubes. Its goal is handed in (slot 1, no bench item), so it does not say which cup: all of the
  chalk dissolved in the cup handed in.
- Their entries in `data/sources.json`, with `"refs": []`; their tests in `native/tests/game/test_puzzles_1308.cpp`.

## Tests

With no CHEM_ASSERT:
- 51: stirred a quarter of an hour, then poured by hand through the paper for four seconds. The strong acid: no rust
  left. Water: 0.48 g of rust and 1.00 g of chalk on the paper. Vinegar (pH 4.8): 0.49 g of rust, no chalk. Met.
- 52: rust in 5 mL of the strong acid (pH 0.8) all dissolves, and the chalk in it stops at 1.55 g left. Rust in the
  vinegar (pH 2.4) lies whole, and all of the chalk goes. Handed in: met.

## Records

No record moves.
