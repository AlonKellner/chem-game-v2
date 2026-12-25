# TDD 1351: hints and walk-throughs for fifteen more puzzles

Content only, session Puzzle's, as Stages 1302 and 1333 were. This stage writes the empty `hints` and `explain` of the
entries in `data/puzzles.json` from `docs/roadmap/PUZZLE_WALKTHROUGHS.md` (iteration 3):

| Puzzle | Entry | Section |
|---|---|---|
| 18, heavier for its size | `heavier_for_size` | `room` |
| 23, filter it hot | `filter_hot` | `heat` |
| 26, salt back, by the fire | `salt_fire` | `back` |
| 27, which ones hold salt? | `hold_salt` | `back` |
| 33, spend the acid on the first pile | `spend_the_acid` | `base` |
| 34, count the acid | `count_the_acid` | `base` |
| 35, fill the balloon, keep it full | `balloon_full` | `base` |
| 36, lighter, with nothing poured away | `lighter` | `base` |
| 41, four clear cups | `four_clear_cups` | `a_little` |
| 45, one dye, and a little base | `one_dye_a_little_base` | `dye` |
| 48, green | `green` | `dye` |
| 57, everything back | `everything_back` | `two_waters` |
| 58, four salts, four bottles | `four_salts` | `halves` |
| 60, without a bubble | `without_a_bubble` | `halves` |
| 61, blue, with no base | `blue_no_base` | `halves` |

and the longer explanations of the sections `back`, `room` and `halves`.

- Each puzzle has three hints, from a nudge to try, through the deduction, to the move itself; its walk-through follows the
  walkthrough's order: the tempting first try, what it shows, the solution, the line it teaches.
- The text follows the bench as built, and the way the stages' tests solve it. Where it differs from the walkthrough:
  - 18: the heaviest lump is lead's 10 mL and the lightest aluminium's (the walkthrough: a big iron, a small lead), so the
    wrong sort by weight is told as a big iron outweighing a small lead.
  - 26: the goal reads the cup, so the salt stays in the cup (the walkthrough also filters it hot).
  - 33: the goal reads the right-hand pile (`pile_2`), so the hints spend the acid on the left one.
  - 36: the goal reads the acid's cup, so the chalk goes into that cup; the cup is weighed by the player (the bench does not
    start it on the balance).
  - 48: the goal is pH 6.8 to 7.4, narrower than the dye label's green (6 to 7.6), so the hint asks for a clear green.
  - 58: the bench has no measuring glasses; the measures are told as 20 mL.
- A test (41, 57) points back to earlier lessons without numbering them.
- A number in the text is one in the bench, one the engine was run at (the walkthrough's "Built and run"), or a measured
  constant (densities, salt's solubility). Nothing marked "Only written" is given as a figure.

No behaviour of the lab changes and no record moves: the help layer reads what it is given.
