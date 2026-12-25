# TDD 1302: hints and walk-throughs for puzzles 15, 21, 29 and 30

Content only, session Puzzle's, as Stage 1285 was. This stage writes the empty `hints` and `explain` of the entries in
`data/puzzles.json` from `docs/roadmap/PUZZLE_WALKTHROUGHS.md` (iteration 3):

| Puzzle | Entry | Section |
|---|---|---|
| 15, water three ways | `water_three_ways` | `ice` |
| 21, too little water | `too_little_water` | `heat` |
| 29, freeze it without the cold bath | `no_cold_bath` | `cold` |
| 30, cold without ice | `cold_without_ice` | `cold` |

and the longer explanations of the sections `ice` and `cold`.

- Each puzzle has three hints, from a nudge to try, through the deduction, to the move itself; its walk-through follows the
  walkthrough's order: the tempting first try, what it shows, the solution, the line it teaches.
- The text follows the bench as built and the way Stages 1265 and 1276's tests solve it (`test_puzzles.cpp`,
  `test_puzzles_1276.cpp`): the burner under the cup, the tube stood in the bath or bowl, the solids tipped and stirred.
- A number in the text is one in the bench, one the engine was run at, or a measured constant (the heats of melting and
  boiling water). The salted bowl is given as about -21 C, as the bench's note and the salt-ice eutectic have it, not the
  walkthrough's -23 C. Left out as figures: the seven minutes to boil the cup empty (puzzle 15: it depends on the burner's
  setting) and the cold bath's label of -22 C.

No behaviour of the lab changes and no record moves: the help layer reads what it is given.
