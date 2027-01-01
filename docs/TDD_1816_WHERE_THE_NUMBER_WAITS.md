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

## Its cases on main without it (`make fail-first`, on main with Stage 1814)

Three fail there, as they should: puzzle 15 by two open cups, the four forgiving ways of "Where a crystal starts", and the figures of the goal's part
("at most 0.1 g").

passes on base: goal share: several measures: every one counts (Stage 1814: their geometric mean), and a term that has no way counts 0 or 100: A's water half way is held to 0 by the warmth asked beside it, never a hundred while one is open (Stage 1758): only its check of 100 % changed: it reads the start of the row now, whatever words follow
passes on base: goal share: every goal of every shipped puzzle: its row at the start never says 100 %, its card holds no phase mark, no doubled unit and no empty or broken line (Stage 1758): the same: its check of 100 % reads the start of the row
passes on base: puzzle Where a crystal starts: goal 1's percent rises from 0 as the saltpetre comes, never falls, and is still met once the crystals are on the paper (Stage 1783): read every second, not every 5 s, for the way is shorter with the lower goal; what it holds is as it was
passes on base: puzzle Where a crystal starts: the spoonful tipped straight on the paper meets neither goal (Stage 1816): a guard on the lowered goal: main's 1.4 g is over the spoonful too, a goal of 1 g would fail it
passes on base: puzzle Where a crystal starts: on the screen goal 1's row tells its percent and its card what the level holds now (Stage 1783): only its check changed: it reads the number, not "anything but 0 %"
passes on base: puzzle 2a: the top bar's first goal is the gear, and a goal of the person is a row with no slot to open (Stage 1713, Stage 1722): the same: it reads the start of the row
passes on base: puzzles: 15, where the number waits: a cup only warmed, its flame put out before it boils, and a cup the ice stays out of, are not met (Stage 1816): a guard: the wrong ways meet no goal, of the old bench either
