# Stage 1802: a goal at each stage of "Copper, there and back"

The user, 2026-12-25 (`docs/roadmap/# Puzzles Feedback.md`, puzzle 77): "The goals could be intermediate, things like "1g of copper oxide", then
"1g of blue flakes", then "1g of red copper", each at a distinct stage. The general goal should not be "all the way round and back"".
The inbox's ruling: question 2170, option A.

## Why a kept goal

Goals are live: met while their terms hold, and a puzzle is solved when all hold at once. One piece of copper is never black, blue and red at
once. Three times the copper would let all three stand side by side, and would no longer be one chain. So a goal may say `"kept": true`
(GAME_SPEC §13.5 "A kept goal"). It is a field any bench may use, not a case for this puzzle.

## The bench

1.2 g of dust, and a fifth more of everything else but the hydrochloric acid cups' water, so they stay in their 50 mL cups.

| Goal | Asked | Read where | Made by the written solution |
|---|---|---|---|
| copper oxide, kept | 1 g | every vessel together | 1.50 g |
| blue flakes, kept | 1 g | every vessel together | 1.84 g |
| red copper, no other solid | 1 g; 99 % of the solids there (`solid_share`, new: any other solid counts, rust too; water does not) | the second funnel | 1.20 g |

## The ways round it

- Dust put on the second funnel as it is meets the third goal alone. Nothing is solved.
- Half the dust burnt makes 0.75 g of oxide at most: the first goal is not met.
- 1 g of oxide needs 0.80 g of the copper burnt, so at most 0.40 g can stay red, and at least 0.60 g of the last gram must come back by iron.
- Oxide is not counted as flakes, nor is dissolved copper.

- Iron before the soda (by script): goal 3 is met with 1.20 g, goal 2 stays at 0 %. The copper burnt again gives 1.84 g of flakes, and goal 3 is
  lost: the iron and both cups of acid are spent. A dead end; hint 2 says to begin again. Soda before the acid is one too.

## Played by hand

With the pointer, the sliders and the menus: as the hints say, all three goals are met, though the blue water was boiled down to 1.5 mL. Without
the last acid the metal tips with its spare iron, and goal 3 stays at 75 %.

## Saves

`kept` and `reached` are written only where true, and are in no digest: no record moves. An older game refuses a bench or save that says
`kept` ("not a key of a goal"), as with any key newer than it, and a bench that measures `solid_share` (its list of measures).

## Tests

`test_kept_goal_1802.cpp`, eight cases: kept against live, saved and loaded, gone back to, not lost by a burn, a wrong value refused; a share of the solids; the
puzzle's solution in order with its spare, and the two cheats. Changed in main's tests: `test_puzzle_solutions.cpp` (PZ2, the spare of a
goal) weighs a kept goal at the most its solution had of it, not at the end; `test_puzzles_1337.cpp` no longer hands the funnel in
(the goal is judged on it where it stands); `test_puzzle_next_1670.cpp` counts this puzzle's three rows, not one, and its
press that opens Storage is made on "copper_from_blue", which still hands in.
