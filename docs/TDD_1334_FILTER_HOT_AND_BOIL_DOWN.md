# Stage 1334: puzzles 23, 26 and 27, filter it hot, salt back by the fire, which ones hold salt

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "23. Filter it hot" (in "Heat makes room"), "26. Salt
back, by the fire" and "27. Which ones hold salt?" (in a new section, "Cold gives back, fire gives back"): the first of
the "only written" walkthroughs the inbox chose next (2026-12-25: 23, 24, 26, 27, 33, 41, 45, 48, needing no engine
change). Stacked on 1327.

24 (saltpetre back, by the cold) is held with 25 and 28: on its bench (40 g of water full of saltpetre at 20 C, a few
grains, stood in an ice bath of 1000 mL), the cup is at 0.3 C within 30 minutes, and the grains grow from 0.30 g to only
0.60 g in an hour, where the water has room for about 5.3 g and the walkthrough has 7 g come out. The same cause as 25's
(Chem's Stage 1294: no new crystals bred in the cup).

## What it does

- `data/puzzles/filter_hot.json` (R): 14 g of saltpetre and 2 g of sand mixed; 20 g of water; a funnel over a flask; a
  burner. One goal on the paper: at least 1.9 g of sand, at most 50 mg of saltpetre.
- `data/puzzles/salt_fire.json` (R): 40 g of water full of table salt at 20 C, a few grains; an ice bath; a funnel
  over a flask; a burner. One goal on the cup: at least 5 g of salt, solid.
- `data/puzzles/hold_salt.json` (R): six clear cups of 15 to 40 g, three of 1 M salt water; a dish; two jugs; a burner.
  Two goals: the jug of salt water (at least 80 g of water, 80 mmol of chloride) and of water (at least 65 g, no
  chloride).
- Their entries in `data/sources.json`, with `"refs": []`; their tests in `native/tests/game/test_puzzles_1334.cpp`.

## Tests

With no CHEM_ASSERT. Filtering: the liquid poured through, then the solids scraped after it.
- 23: stirred cold: 9.6 g of saltpetre undissolved (the cup at 12 C); filtered: 9.5 g of it on the paper with the
  sand, not met. Heated to 71 C: none undissolved; filtered at once: 2.0 g of sand alone. Met.
- 26: half an hour in the ice bath (0.4 C): 0.31 g of salt solid, as at first, not met. Boiled down to 10 g of water:
  9.06 g of salt solid (the walkthrough's 8). Met.
- 27: cup 1 boiled whole: 1.14 g of crust and the cup gone, the jug of salt water short, not met. 2 mL of each boiled
  dry in the dish: 0.117 g of crust from each salt cup, none from the others; each cup into its jug: 84 g and 69 g of
  water. Met.

## Records

No record moves.
