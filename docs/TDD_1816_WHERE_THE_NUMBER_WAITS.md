# TDD 1816: where the number waits, by two open cups

The user, 2026-12-29T18:09:04Z: "we might need 3 puzzles, one with open beakers, and the goal is to make each of them hold the temperature
for some duration, but it would be easy, because they have lots of water and they are open." This is the first of the three. The other two
(sealed tubes that pass both temperatures, then tubes held by the beakers) are Stage 1817, which waits for a test tube that survives its
flame going off (the error ledger, reported:1798009349, Mishap).

## The bench

It takes the place, the id (`water_three_ways`) and the title of Stage 1265's puzzle, so whoever solved that one stays solved. 170 g of water
in a beaker, for the burner; 50 g of water in another; 80 g of ice to tip into it. Goals: 98 to 102 °C for 5 min, and -1 to 1 °C for 5 min.

Run with `chem_tool` on the full flame (2027-01-01):

| water in the hot cup | at 100.2 to 100.3 °C | the glass cracks | dry |
|---|---|---|---|
| 150 g | from about 3 min | 19.5 min | 20.4 min |
| 170 g | from about 5 min | 22.3 min | 23.1 min |

170 g is taken: nothing happens to a player who leaves it for 20 min. The ice water stands at 0.0 to 0.1 °C for all 23 min.

## Tests

`test_puzzles.cpp`: both cups stand still from 6 to 20 min and both goals are met by 11; a cup only warmed for two minutes, and a cup the ice
stays out of, meet neither. The solution in `puzzle_solutions.json` is the same play.

Main's lines that change, all of the old bench: its case in `test_puzzles.cpp` (the cup boiled empty, the tube frozen), its solution, and its
row in `test_puzzle_solutions.cpp`'s `EXACT` list (the bench has no goal of grams any more). `test_bath_held.cpp` reads the bench still; its
count of held vessels asks for 6 or more.

## "Where a crystal starts" forgives five minutes and ten

With it, as the Judge asked (2027-01-01): Stage 1806 had lengthened the shortest way, 5 minutes cold and 10 stirred, to 15, because it gives 1.94 g
for a goal of 2 g. The goals are lowered instead: 1.4 g of solid in the level (it was 2 g) and 1.2 g on the paper (it was 1.4 g). 1.2 and not 1:
the spoonful on the bench is 1 g, and tipped straight on the paper it would meet a goal of 1 g. Nothing else of the puzzle changes; a cup with
no seed, or with the table salt, still gives under 0.01 g in 15 minutes (`test_level_goal_1783.cpp`).
