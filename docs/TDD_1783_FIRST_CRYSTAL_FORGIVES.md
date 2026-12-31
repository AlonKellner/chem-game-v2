# Stage 1783: "Where a crystal starts" forgives, and a goal may read the whole level

**Why.** The user, 2026-12-29T19:06:02Z, of place 23 (22 when said; `first_crystal`): "without the details it's impossible to gauge the progress, and even when I
really try and monitor the mass directly - the most I get is 1.8g, I can't get the 2g to work. Ideally the puzzle should be way more
forgiving, so the player has way over 2g, to make sure it's not a puzzle about tuning the process. What I want for this puzzle is a loader
of the amount of solid saltpetre in the level, perhaps it should be the first goal [...] Then the second goal of having the isolated
saltpetre should be of the funnel, and it should measure the percentage of saltpetre and the mass at the same time."

## What was found
**On the screen a cup that stands in the ice bath could not be stirred at all**: the "stir" button was given to a vessel on the bench alone
(`Ui::Impl::stir_rect`), while the lab's command took it, so every scripted solution passed. The one way was to start the stirring on the bench
and then stand the cup in the bath. Played by hand, unstirred, ten minutes gave a third of the way. "Cooling for a change" and "Two ways back" ask for
the same. The button is now there for a vessel standing in another; the divider's is not.

## What changes
| | Before | Now |
|---|---|---|
| the cup | 8 g of saltpetre in 40 g of water, 50 mL beaker | 16 g in 80 g, 250 mL beaker |
| the bath | 100 g of ice, 15 g of water, 250 mL | 250 g of ice, 250 g of water, 1000 mL |
| the seed | 0.1 g, "a pinch" | 1 g, "a spoonful" |
| goal 1 | none | 3 g of solid saltpetre in the level, its percent rising from 0 (the spoonful's gram is there from the start) |
| goal 2 | 2 g in the funnel | 2 g in the funnel, and at least 40 % of all that lies there |

**A goal of the level** (GAME_SPEC §13.5): no `"slot"`, no `"item"`, its terms substances in grams. It sums every vessel, so the crystals count alike in the cup and on the
paper. Read by `Lab::Impl::reading` of the cells and by `measure` of the view. A substance read there in another measure (its purity, its moles) is refused as the bench opens; a goal with other terms beside it is as it was. Its label around the whole grid
(the user, 2026-12-31T13:01Z) is Stage 1781's next part, for every goal with no item and no slot.

**Why 40 %**: the paper and the crystals stay wet. Drained two minutes, saltpetre is 51 to 53 % of what lies there; before it drains, some 5 %.

## Measured (script)
| cooled, s | stirred, s | solid in the cup, g |
|---|---|---|
| 180 | 300 | 2.0 |
| 180 | 600 | 4.0 |
| 300 | 300 | 3.05 |
| 300 | 600 | 4.4 |
| 600 | 600 | 5.1 |
| 600 | 1200 | 5.9 |
| 600 | 3600 | 6.5 |
| 300 | 1800, not stirred | 3.6 |
| 600 | 900, no seed or the salt's pinch | 0.00 |
| 600 | 1800, no seed or the salt's pinch | 4.8, 4.7 (starts by itself after some twenty minutes: the explanation says so) |
| at once | 1200 (the spoonful dissolves) | 0.0; 5.1 after 1800 |

## Played by hand (`chem_tool play --hand`: the pointer, its buttons and waits)
| Way | Goal 1 while stirring, a minute apart | On the paper |
|---|---|---|
| hurried: cooled 3 min, stirred 5 | 0, 0, 8, 28, 56 % | goal 2 met with 2.2 g; goal 1 stands at 63 %: more stirring is asked, and the row says so |
| cooled 5, stirred 10, one long pour, the rest tipped | 12, 30, 55, 82 %, met | both met, 4.3 g |
| cooled 10, stirred 10, two pours, the rest tipped | 50 %, met | both met, 4.9 g |

"Pour it all" from the menu pours the liquid alone and puts the cup down; the crystals are tipped after (as in every puzzle: the user's own note of 12-31 on emptying a vessel).

## Tests
`native/tests/game/test_level_goal_1783.cpp`; the older cases of this puzzle (Stages 1353 and 1634) keep their claims, with the cup's new place and fifteen minutes where the
salt's pinch was stirred twenty. The table of every gram goal's margin is in the inbox's `evidence/gram_margins_1783.md`.

passes on base: puzzles: 25, the first crystal: cold and stirred with the salt's pinch the cup stays clear; with the saltpetre's pinch, grams come (Stage 1353): the claim is Stage 1353's and still holds; only the cup's place and the wait changed with the bench

## Records
No record of an experiment holds a puzzle's bench; no digest moves.
