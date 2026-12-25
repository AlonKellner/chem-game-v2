# Stage 1336: puzzles 36 and 66, lighter with nothing poured away, make your own helper; 48's goal the green middle

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "36. Lighter, with nothing poured away" (in "A base
undoes acid") and "66. Make your own helper" (in "Bases bring metals out, acids take them back"): of the walkthroughs
the inbox had probed next (2026-12-25: 2, 16, 36, 42, 66, 70, 77). Stacked on 1335.

Not here: 2 is built (`one_cup_short`); 42 waits on Chem's Stage 1200; 70 on the safety systems; 16 on two findings,
asked of the inbox and told to Chem: a tube stood in crushed ice and its water levels off 1.35 C above it (5.7 C at 15
min, 1.4 C at 55, 1.35 C at 85, the bowl at 0.03 C with ice left), and the walkthrough's wrong road, the cold bath of
ice and salt, holds the tube at 0.00 C for 8 minutes while its water freezes, so it meets "0 C for five minutes".

## What it does

- `data/puzzles/lighter.json` (R): a balance; 50 mL of 2 M hydrochloric acid; a dish of 6 g of chalk; an empty cup.
  One goal on the acid's cup, by all it holds (its air too, about 0.3 g): at most 58.0 g (it starts at 54.0 g, 60.0 g
  with the chalk), with at least 45 mmol of calcium in it and 49 g of water.
- `data/puzzles/own_helper.json` (R): 50 mL of a brownish water, 5 mmol of copper and 0.5 mmol of iron(III) nitrate;
  0.2 M caustic soda; a jug of water; two funnels over two flasks; two cups. One goal on the second flask: at least 3.8
  mmol of dissolved copper, no iron, at most 10 umol of sodium.
- `data/puzzles/green.json` (puzzle 48): its goal now pH 6.8 to 7.4, the label's green middle (17 to 45 % blue in this
  nearly salt-free cup, the dye turning at pH 7.48), at Puzzle's word: reached with the soda thinned a hundred times.
  Its test in `test_puzzles_1335.cpp` follows, and its dye's blue share counts the dye once (dianion over dianion and
  ion: the sodium salt's name is not a form of its own; Chem, 2026-12-25).
- Their entries in `data/sources.json`, with `"refs": []`; their tests in `native/tests/game/test_puzzles_1336.cpp`.

## Tests

With no CHEM_ASSERT.
- 36: on the balance, poured cup to cup and back: 133.55 g, then 133.55 g, not met. The chalk tipped into the acid and
  stirred: 2.24 g less than acid and chalk, 1.0 g of chalk left, met.
- 48: the strong soda's smallest pour (0.05 mL): pH 11.0, not met. 1 mL of it in 99 mL of water, in 0.05 mL pours:
  pH 6.89 after 0.70 mL, met; past 7.4 after 0.25 mL more.
- 66: caustic soda straight in to pH 4.4 (7.5 mL): the iron out as rust, and 1.5 mmol of sodium left in the water,
  not met. 10 mL of the water with 12 mL of the soda: 0.097 g of blue flakes, 0.009 g of rust; filtered and rinsed
  twice (no sodium left); into the other 40 mL and stirred: the iron out within ten minutes (pH 5.2), the spare flakes
  stay; filtered: 4.6 mmol of copper, no iron, no sodium, met.

## Records

No record moves.
