# Stage 1556: the puzzles' titles by the user's rule

The user, 2026-12-26: a level's title does not explain the exact idea but mentions the central realization subtly; introductions (I) may be more explicit; 6 keeps "Wait before you pour"; 13, 24 and 26 take the user's own suggestions. Ids, numbers, hints and benches do not change; the tutorial's own title (`data/tutorials/pour_apart.json`) keeps its name.

| number | old | new |
|---|---|---|
| 1 | Three liquids, three cups | The top layer first |
| 3 | Two in one cup | One water, two solids |
| 12 | Two solids, two small cups | Full, but not for that |
| 13 | The pink salt, washed | Pink wash |
| 14 | Save the pink salt | Keep the pink |
| 15 | Water three ways | Where the number waits |
| 24 | Saltpetre back, by the cold | Cooling for a change |
| 25 | The first crystal | Where a crystal starts |
| 26 | Salt back, by the fire | Heating for a change |
| 27 | Which ones hold salt? | A little tells all |
| 28 | Both of them, solid and alone | Two ways back |
| 29 | Freeze it without the cold bath | Ice that melts to freeze |
| 30 | Cold without ice | Cold from what dissolves |
| 32 | The chalk out of the salt, with only acid | Acid for the chalk |
| 33 | Spend the acid on the first pile | Two piles, one acid |
| 39 | Hot without a fire | Heat when they meet |
| 41 | Five clear cups | Name five clear cups |
| 44 | Two dyes, six cups | Two questions, one answer |
| 54 | The chalk off the rust, with only a strong acid | The chalk off the rust, no vinegar |
| 58 | Four salts, four bottles | Halves of a salt |
| 66 | Make your own helper | No helper on the shelf |
| 68 | Too much, on purpose | Past the white |
| 76 | Three metals in one water | Three, and nothing lost |
| 77 | Copper all the way round | Copper, there and back |

**Test:** `test_puzzle_titles.cpp`: no title is empty or repeated, and the walkthroughs' heading `### N. title` of each puzzle carries it; `test_puzzles.cpp` and `test_puzzle_numbers.cpp` read puzzle 1's new title.
**Left alone:** 2, 4 and 6 and the other 38 titles (they state the goal or already guide); 16 to 23 and so on are the later stage's.
**Records:** none move.
