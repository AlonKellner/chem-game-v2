# TDD 1285: hints and walk-throughs for puzzles 6, 7, 8 and 10 to 14

Content only, session Puzzle's, as Stage 1267 was. This stage writes the empty `hints` and `explain` of the entries in
`data/puzzles.json` whose benches are on main, from `docs/roadmap/PUZZLE_WALKTHROUGHS.md` (iteration 3):

| Puzzle | Entry | Section |
|---|---|---|
| 6, wait before you pour | `wait_pour` | `wait` |
| 7, the cloud that never settles | `cloud` | `wait` |
| 8, the swap | `swap` | `wait` |
| 10, the wrong one kept | `wrong_kept` | `wait` |
| 11, too much salt | `too_much_salt` | `full` |
| 12, two solids, two small cups | `two_small_cups` | `full` |
| 13, the pink salt, washed | `pink_washed` | `full` |
| 14, save the pink salt | `pink_saved` | `full` |

and the longer explanations of the sections `wait` and `full`.

- Each puzzle has three hints, from a nudge to try, through the deduction, to the move itself; its walk-through follows the
  walkthrough's order: the tempting first try, what it shows, the solution, the line it teaches.
- The text follows the bench as built and the way Stages 1253 to 1262's tests solve it (`native/tests/game/test_puzzles.cpp`):
  the funnel and flask, the solids tipped onto the paper, the funnel moved for the second filtering.
- A test (8 and 14) has hints that point back to earlier lessons without numbering them, and a lesson line of its own.
- A number in the text is one in the bench, one the engine was run at (the walkthrough's "Run"), or a measured solubility
  (table salt at 20 °C). Left out as figures: the clay still up after a wait (puzzle 7), the saltpetre left in its own cup
  (puzzle 12: the walkthrough's 2.6 g, Stage 1259's test 3.47 g) and the pink salt recovered (puzzle 14: run with plain
  salt, its last filtering only written).

No behaviour of the lab changes and no record moves: the help layer reads what it is given.
