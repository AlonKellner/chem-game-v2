# Stage 1858: a filter paper is a thing of its own

**Why:** the user, 2026-12-27: "after the paper filtered the solids we may collect it and interact with it like any other vessel, pour the sediments from it, or
pour liquids into it". The design is the Judge's answer to request 1830.

**What it does:** GAME_SPEC §13.36.

**How:** a placed paper makes its funnel the `filter_funnel` it always was, so no goal, hint or digest of today's benches moves. The paper itself waits, empty, in
`Place::Lining`; lifting it moves the solid and what wets it into its own cell. A funnel whose paper came with its bench gets one made for it, counted as
supplied. New glassware: `funnel`, `filter_paper`; new species, last in the table: `cellulose`.

**Simplified** (data/simplifications.json): `filter_paper_stands`, `papers_as_resistances`, `bare_funnel_grains`.

**Sand down the stem** (main's, the Judge's 2412): a bed seen through is read at its vessel's floor by a ray that meets the glass under it, as a beaker's base bends
it up. A funnel's floor is its cone's foot, so its whole stem was read as sand. Now only through a base (`BASE_MOST_CM`, 2 cm: bases are 1 cm at most, stems 7.5 at least).

**Main's tests changed:** the free lab has a paper among its supplies (`test_lab.cpp`'s `made_as`, `test_supplies.cpp`'s list); a paper set down is silent, every other
vessel is still heard (`test_sound.cpp`).

**Learned:** a drain made within a step that has moved something is refused its rate, and one without a rate lets all through: a seep begins at the next step.

**Left out:** the puzzles' own benches (an empty funnel and papers beside it: Puzzle's and Year1's, one by one; note 15's first).

**Tests:** `test_filter_paper.cpp`; gestures `take_paper`, `take_paper_button`, `set_paper`.
