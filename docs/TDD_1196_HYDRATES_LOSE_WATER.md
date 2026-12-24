# TDD 1196: nickel sulfate's crystals lose their water when heated

Found by Wall in the user's Two layers play (2026-12-24, passed on by the inbox): nickel sulfate hexahydrate keeps all its water at 540 °C, while copper
sulfate pentahydrate dries in its three steps. Sources being searched; nothing built yet.

## 1. The law

There is one already, and it takes data alone: a first-order reaction whose steam holds it back (`pentahydrate_dehydration`, `alum_dehydration`). Each
salt needs its lower hydrates as species, each solid's heat of formation, entropy and heat capacity, and a measured rate a step, each held to its source at
the source's conditions. A salt with no measured rate is listed below, not guessed.

## 2. The same gap in the other hydrates (main, 2026-12-24)

Only copper sulfate's and alum's have a dehydration. The rest keep their water however hot:

- sulfates: magnesium (7, 6, 1 H2O), zinc (7, 6, 1), iron(II) (7, 4, 1), nickel (7, 6), cobalt (7, 6), manganese (5, 1), sodium (10), calcium (gypsum);
- chlorides: magnesium (6), calcium (6, 4, 2), barium (2), strontium (6, 2), cobalt (6), nickel (6), manganese (4);
- others: sodium carbonate (10), magnesium carbonate (3), sodium thiosulfate (5), sodium's phosphates (12, 7, 2; 2, 1), calcium's, magnesium's, zinc's and
  iron's phosphates, tetraamminecopper sulfate (1).

## 3. The order

1. Nickel sulfate: this stage, for the user met it.
2. Calcium chloride: puzzle 42 ("Clean up the spill") boils its solution to a dry white salt. No other hydrate is boiled dry or heated in the puzzles'
   walkthroughs (`origin/stage-677`, read 2026-12-24 by its "boil dry" and "evaporate" lines), and no bench, lesson or play names a hydrate but
   copper sulfate's and alum's.
3. What a free bench makes most readily by boiling a shelf solution down: magnesium, zinc, iron(II) and cobalt salts; then the rest.
