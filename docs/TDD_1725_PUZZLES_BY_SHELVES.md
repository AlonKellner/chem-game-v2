# Stage 1725: puzzles laid out in shelves, and a check that holds the layout (the user's play note 5, 2026-12-27)

**Why:** the user, 2026-12-27 (play note 5): "Most levels arrange their vessels horizontally. I want to use the vertical space. Try to make all
puzzles fit their vessels on the smallest possible screen ratio rectangle on the grid."

**What the lab does with height (measured, Stage 1725)**
- A thing's square (`at`) is where it hangs: no gravity. A beaker put at row 7 stays at row 7 and is poured from and into as at row 23 (the
  floor is the grid's bottom row's plate; a footprint's bottom is at row 29 for a thing standing on it).
- A spill or an overflow above another vessel does not land in it: acid poured on a full cup at row 7 over cup B at row 22 sent 10 g over the rim
  and cup B held 0 mL: it goes to the floor's puddle (GAME_SPEC §6 "the floor's puddle").
- A burner heats what stands over it (what the player puts there); nothing is placed over one in the layouts.
- The game opens a puzzle at the whole grid (1x of the room's camera, 1x to 16x by the wheel): a smaller rectangle does not make the vessels bigger
  until the opening view is framed round it (a stage of its own, Judge's).

**The measure** (`tools/fit_measure.py`, `test_puzzle_fit_1725.cpp`): the area of the smallest rectangle of the bench's ratio (28:15) round
every thing on the bench, against the least area these sizes allow: the best of k = 1..5 shelves, a shelf as tall as the tallest stack (a funnel
over its flask) and a square between neighbours. The limit is **1.2**, set before any layout; today's puzzles stand at a median of 1.6 and 54 of 70
files over it. A puzzle not yet laid out stands by name in `UNMOVED`: the list may only get shorter (a name that passes is an error).

**Laid out** (positions only; no goal, amount or limit moves):
| puzzle | before (squares, ratio to the least) | after |
|---|---|---|
| four_clear_cups | 55 x 9, 2.9 | two shelves, 33 x 16, 1.0: the jugs and the ice bath and the burner on the upper shelf, each jug over its cup; the cups, tubes, chalk, dish, pans on the floor |
| filter_hot | 29 x 14, 1.23 | 18 x 14, 1.0: mix, cup, the funnel over its flask, the burner beside the flask |
| balloon_full | 25 x 8, 1.9 | 19 x 8, 1.1: acid, chalk, flask, burner, balloon in one row (one shelf is the least) |
| too_little_water | 35 x 7, 7.2 | 11 x 7, 1.0 |

`tools/relayout.py PUZZLE id=col,row ...` sets squares and nothing else.
