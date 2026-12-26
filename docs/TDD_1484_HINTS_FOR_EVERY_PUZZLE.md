# Stage 1484: hints for every puzzle

**Why**: three puzzles of "Cold gives back, fire gives back" landed (Stage 1353) with empty `hints` and `explain` in
`data/puzzles.json`, so their help card offered nothing. Every other listed puzzle has three hints and a walk-through.

**Found missing** (all 63 listed puzzles read):

| Puzzle | Entry | Section |
|---|---|---|
| 24, saltpetre back, by the cold | `cold_back` | `back` |
| 25, the first crystal | `first_crystal` | `back` |
| 28, both of them, solid and alone | `both_alone` | `back` |

**The text**, from `docs/roadmap/PUZZLE_WALKTHROUGHS.md` (iteration 3), in Stage 1302's form: three hints, a nudge to
look, the deduction, the move; the walk-through the tempting first try, what it shows, the solution, the line it teaches.
- The numbers are the benches' and Stage 1353's runs (`test_puzzles_1353.cpp`), not iteration 2's: 24 about 7 g in
  twenty minutes stirred; 25 about 2.5 g in ten minutes on the saltpetre's pinch; 28 about 14 g of saltpetre, then about
  7 g of salt from the water boiled to about 7 mL (the walkthrough's 9.5 g and 6.9 g were iteration 2's).
- No hint names a puzzle by number; an earlier one is "before" or "you have made room in water before".
- None of the three is a which-is-which puzzle: no answer words to keep (`test_puzzle_mysteries.cpp`). 25's second hint
  points at the two dishes without saying which pinch; its third names the saltpetre's (the third gives the method).
- The section `back`'s summary now names the cold and the first crystal (the walkthrough's section summary), and its
  explanation says why a cold cup stays clear until a crystal of its kind goes in.

**Test** (`native/tests/game/test_puzzle_help.cpp`, failing first on the three): every puzzle in the list has at least as
many hints as puzzle 1 (three), none empty, and a walk-through.

**Records**: none moves; the help layer reads what it is given.
