# TDD 1333: hints and walk-throughs for thirteen more puzzles

Content only, session Puzzle's, as Stages 1285 and 1302 were. This stage writes the empty `hints` and `explain` of the
entries in `data/puzzles.json` from `docs/roadmap/PUZZLE_WALKTHROUGHS.md` (iteration 3):

| Puzzle | Entry | Section |
|---|---|---|
| 4, no room for water | `no_room` | `water_takes` |
| 32, the chalk out of the salt | `chalk_with_acid` | `base` |
| 37, acid or water? | `acid_or_water` | `a_little` |
| 38, acid, water or base | `acid_water_base` | `a_little` |
| 39, hot without a fire | `hot_without_fire` | `a_little` |
| 40, salt from two that bite | `salt_from_two` | `a_little` |
| 43, blue, yellow, blue | `blue_yellow_blue` | `dye` |
| 44, two dyes, six cups | `two_dyes` | `dye` |
| 51, rust, whole and clean | `rust_clean` | `strong_weak` |
| 52, sharp, or deep? | `sharp_or_deep` | `strong_weak` |
| 54, the chalk off the rust | `chalk_off_rust` | `strong_weak` |
| 55, clean chalk out of dirty chalk | `clean_chalk` | `two_waters` |
| 56, pure water | `pure_water` | `two_waters` |

and the longer explanations of the sections `base`, `a_little`, `dye`, `strong_weak` and `two_waters`.

- Each puzzle has three hints, from a nudge to try, through the deduction, to the move itself; its walk-through follows the
  walkthrough's order: the tempting first try, what it shows, the solution, the line it teaches.
- The text follows the bench as built. Puzzle 39 dissolves in the acid's cup, where its goal is. Puzzle 43's acid is "more
  than a drop", since its goal asks for at least 1 mmol of chloride in the cup. Puzzle 44's second dye is not named, and
  its water reads orange-yellow, as methyl red does. Puzzle 52 uses its second dish of chalk.
- A test (51) points back to earlier lessons without numbering them.
- A number in the text is one in the bench, one the engine was run at (the walkthrough's "Built and run"), or a measured
  constant (the heat of neutralisation, bromothymol blue's range). Left out as figures: the pH values of puzzle 43 after
  base and acid (they depend on how much is poured), the pH of puzzle 52's cups, and of puzzle 54's (the walkthrough's 4.1,
  the bench note's 4.6).

No behaviour of the lab changes and no record moves: the help layer reads what it is given.
