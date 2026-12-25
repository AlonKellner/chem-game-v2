# Stage 1312: puzzles 57, 58, 60 and 61, a salt is two halves

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "57. Everything back" (the last of "Two clear waters
make a solid"), and "58. Four salts, four bottles", "60. Without a bubble" and "61. Blue, with no base" in the new section
"A salt is two halves". 59 (saltpetre from Chile saltpetre and potash salt) is left: it is crystals out of a cooled cup,
which waits on Chem's Stage 1294 as puzzles 25 and 28 do. Stacked on Stage 1309.

## What it does

- `data/puzzles/everything_back.json` (T): salt, chalk and rust as one powder; water, vinegar, strong acid, washing soda
  water; three funnels over three flasks; a burner. Three goals, handed in: the salt dry and alone, the chalk alone,
  the rust alone.
- `data/puzzles/four_salts.json` (R): 40 mL each of 1 M HCl, HNO3, NaOH and KOH; four cups labelled NaCl, KCl, NaNO3 and
  KNO3, each goal its two ions, none of the other two, and a pH from 4 to 10.
- `data/puzzles/without_a_bubble.json` (R): A of acid, B of washing soda water (a little more), C empty. Its goal reads
  A's bicarbonate, not its weight: a pour leaves 0.4 g of film in its beaker, near the 0.94 g a fizz loses, so the
  weight cannot tell them apart (the walkthrough's weights shown stay a picture, not the goal).
- `data/puzzles/blue_no_base.json` (R): vinegar with bromothymol blue; chalk, table salt, saltpetre, washing soda.
- Their entries in `data/sources.json`, with `"refs": []`; their tests in `native/tests/game/test_puzzles_1312.cpp`.
- Puzzle 56's flask reads pH 4.0, not 7 (Puzzle's question): the trace is the knife edge of a strong acid against a
  strong base, not a pour. 0.4 % more baryta reads pH 9.0 and leaves 11 umol of barium, over the goal's 10. Left as it is.

## Tests

With no CHEM_ASSERT:
- 57: the strong acid early, then the soda: 0.95 g of chalk and 0.50 g of rust together on the paper, not met. Water,
  poured off and boiled dry: 3.00 g of salt; vinegar, poured off: 0.50 g of rust left behind; the soda into the vinegar
  water, filtered: 1.00 g of chalk. All three handed in: met.
- 58: HNO3 and KOH in the NaCl cup: not met. Each cup its base and its acid, 20 mL each: pH 5.2 to 5.9, all met.
- 60: the soda poured into the acid: A loses 0.94 g, 0.021 mol of bicarbonate kept, not met. The acid out to C, the
  soda into A, the acid back a little at a time: 0.044 mol of bicarbonate, met.
- 61: vinegar at pH 2.4; table salt and saltpetre change nothing; chalk stops at pH 6.6 (63 % blue, green), 0.5 g of
  it lying; washing soda: pH 9.2, blue. Met.

## Records

No record moves.
