# Stage 1926: in two puzzles the player sets the paper

**Why:** the user, 2026-12-27: "When I place a funnel I need to place a paper cone in it (the player should have an infinite supply of papers...)". The Judge, request
2412: the benches where setting the paper belongs to the riddle, first.

**Which:** "Catch it on the way" (`cloud`): that something must catch the cloud is its point. "What nothing takes" (`nothing_takes`): the play note's.

**What changes:** data and texts alone. The funnel is the bare `funnel` of Stage 1858. One filter paper stands on the bench beside it, as no puzzle had anything in
Supplies before and a player may not look there; Supplies has as many more as are wanted. Through the bare funnel neither is won, and the game says why.

**Not changed:** goals, amounts, every other bench.

**Tests:** `test_paper_puzzles_1926.cpp` (bare at the start; won with a paper from the bench or from Supplies, not without); by hand at a person's pace in
`test_filter_paper.cpp`; gestures `set_paper`, `take_paper`.

**Main's tests changed:** the two puzzles' plays set the paper first (`puzzle_solutions.json`, `test_puzzles.cpp`, `test_puzzle_nothing_takes_1801.cpp`).

**The papers kept in Supplies** have a name and no label of their own (Stage 1921's rule, that a declared label is written whole at the opening view, reads the shut
drawer's too). One taken out has its name under it all the same, as a test holds.
