# Stage 1722: the goal list (design B, round 2: rows with #n labels)

Design and pictures: `evidence/designs/goal_list/` (README, goals_table.md). Built over parts:

| part | what | test |
|---|---|---|
| 1 | `Goal::label` (<= 40 characters; 91 goals labelled; a secret bench keeps its name); the strip is a list: rows 312 x 22, 2 apart, a #n pill, the label, a small bar, a tick or cross box; a vessel's and a person's goal are rows too | `test_goal_strip.cpp` |
| 2 | hover card: the goal's whole name and its state beside its row, eased over 0.15 s (SM1) | `a hover card` |
| 3 | the row's vessel lit in orange with the card; a double click on a vessel goal's row eases the view to the vessel (a single click moves nothing) | `a double click` |
| 4 | the old goals pill is not painted (its goals are rows); the lost mark of puzzle 2a is read off the row's box; the card's step 2 says "pour C back into the oil-and-water cup" | `test_puzzle_2a.cpp`, `test_puzzle_next_1670.cpp` |

## Not in this stage (owed)
The #n pill on marks, gear and health bars; a sweep of long lists at every zoom; pictures from the final commit. The row tells its state by bar and box (the state words "open", "NN %" are the hover card's).

## Fail-first
passes on base: at a person's pace: nothing of a lost goal appears or vanishes in one frame (Stage 1644): its only change is that it no longer asserts the chip's "open" word (rows carry no state word now); the other readings in it are unchanged and held already on main.
