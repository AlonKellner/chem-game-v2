# Stage 1305: puzzles 43 and 44, the dyes

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "43. Blue, yellow, blue" and "44. Two dyes, six cups",
in the new section "pH and the dye". Stacked on Stage 1301.

## What it does

- `data/puzzles/blue_yellow_blue.json` (I): a cup of water with bromothymol blue, 20 mL each of 1 M acid and 1 M caustic
  soda. A goal is a state, not a sequence (GAME_SPEC §13.5): the cup blue again with acid in it (the dye at least 90 % in
  its blue form, at least 1 mmol of chloride). Acid first and then soda meets it as well; the walkthrough's base, acid,
  base is the way the hints teach.
- `data/puzzles/two_dyes.json` (R): two cups each of 1 M acid, water and 1 M caustic soda; bromothymol blue; methyl red
  as the second dye (the engine has no methyl orange; its label gives only its colours); twelve test tubes; three jugs.
  Methyl red at 0.2 umol in its bottle: at 10 umol its own acid took water to pH 4.3, 76 % red, nearly as the acid.
- Their entries in `data/sources.json`, with `"refs": []`; their tests in `native/tests/game/test_puzzles_1305.cpp`.

## Tests

With no CHEM_ASSERT:
- 43: the cup at pH 5.5 (the air's carbon dioxide), 1 % blue; acid first, still yellow, not met; soda, pH 12.8 and
  blue; acid, pH 1.4 and yellow, not met; soda again, blue. Met.
- 44: the first dye: the bases 100 % blue, the acids and the waters 0 % and 0.9 %, four alike. Guessed among the four:
  not met. The second dye on the four: the acids 100 % red, the waters 23 % (pH 5.3). Each to its jug: met.

## Records

No record moves.
