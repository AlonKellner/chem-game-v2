# TDD 1352: hints and walk-throughs for fourteen more puzzles

Content only, as Stages 1285, 1302 and 1333 were. This stage writes the empty `hints` and `explain` of the entries in
`data/puzzles.json` from `docs/roadmap/PUZZLE_WALKTHROUGHS.md` (iteration 3):

| Puzzle | Entry | Section |
|---|---|---|
| 62, the copper out of a grey dust | `copper_from_dust` | `metals` |
| 64, red copper out of blue crystals | `copper_from_blue` | `metals` |
| 65, the blue out of the water | `blue_out` | `bases` |
| 66, make your own helper | `own_helper` | `bases` |
| 67, the white that vanishes | `white_vanishes` | `bases` |
| 68, too much, on purpose | `too_much` | `bases` |
| 69, the base that cannot go too far | `weak_base` | `bases` |
| 71, the base that leaves | `base_leaves` | `gases` |
| 72, ammonia keeps the copper | `ammonia_keeps_copper` | `gases` |
| 73, blue water with no acid in it | `blue_no_acid` | `gases` |
| 74, red out of black | `red_out_of_black` | `gases` |
| 75, not that one | `not_that_one` | `gases` |
| 76, three metals in one water | `three_metals` | `gases` |
| 77, copper all the way round | `copper_round` | `gases` |

and the longer explanations of the sections `metals`, `bases` and `gases`.

- Each puzzle has three hints, from a nudge to try, through the deduction, to the move itself; its walk-through follows the
  walkthrough's order. A test (74, 76) and the show-off (77) point back to earlier lessons without numbering them.
- The text follows the bench as built and the engine's measured figures where they differ from the design. Puzzle 67 stops
  the acid near 44 of the 60 mL. Puzzle 72 says the flakes turn black with all the caustic soda. Puzzle 76 says brown and
  blue are filtered off after all the soda, the white coming back from the clear water.
- Puzzle 76 has two funnels for three solids, so the text has each solid handed in as it is got. The dye as a signal there
  was only written, so the text goes by the white ceasing to thicken.
- No fume hood or protective gear exists in the lab, and the metal chart is not relied on: neither is named to the player.
- A number in the text is one in the bench, one the engine was run at (the walkthrough's "Built and run"), or a
  well-known constant.

No behaviour of the lab changes and no record moves: the help layer reads what it is given.
