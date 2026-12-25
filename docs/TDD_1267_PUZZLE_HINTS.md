# TDD 1267: hints and walk-throughs for the puzzles Flow has built

Content only, session Puzzle's (puzzle system 8, the help layer of Stage 1171, on which this stage stands). Flow builds each
puzzle's bench and its catalogue entry (`data/puzzles.json`) with empty `hints` and `explain`; this stage writes them, from
`docs/roadmap/PUZZLE_WALKTHROUGHS.md` (iteration 3), for the puzzles on main when it was made:

| Puzzle | Entry | Section |
|---|---|---|
| 3, two in one cup | `two_in_one` | `water_takes` |
| 5, what nothing takes | `nothing_takes` | `water_takes` |
| 22, one burner, a little water | `one_burner` | `heat` |

and the longer explanations of the sections `water_takes` and `heat`.

- Each puzzle has three hints, from a nudge to try, through the deduction, to the move itself; its walk-through follows the
  walkthrough's order: the tempting first try, what it shows, the solution, the line it teaches.
- A number in the text is one the engine was run at (the walkthrough's "Run") or a measured solubility (saltpetre and salt at
  20 and 60 C, ICT's, as the model has them); two figures the walkthrough marks "only written" (puzzle 3's cold, puzzle 22's
  saltpetre left) are not given as numbers.
- Later puzzles' hints follow in later stages as Flow lands their benches.

No behaviour of the lab changes and no record moves: the help layer reads what it is given.
