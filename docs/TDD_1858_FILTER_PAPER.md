# Stage 1858: a filter paper is a thing of its own

**Why:** the user, 2026-12-27: "after the paper filtered the solids we may collect it and interact with it like any other vessel, pour the sediments from it, or
pour liquids into it". The design is the Judge's answer to request 1830.

**What it does:** GAME_SPEC §13.36.

**How:** a placed paper makes its funnel the `filter_funnel` it always was, so no goal, hint or digest of today's benches moves. The paper itself waits, empty, in
`Place::Lining`; lifting it moves the solid and what wets it into its own cell. A funnel whose paper came with its bench gets one made for it, counted as
supplied. New glassware: `funnel`, `filter_paper`; new species, last in the table: `cellulose`.

**Simplified** (data/simplifications.json): `filter_paper_stands`, `papers_as_resistances`, `bare_funnel_grains`.

**Not mended here: sand down the stem.** Sand under a paper is still seen all the way down the funnel's stem, as on main before this stage: a bed seen through is read
at its vessel's floor by a ray that meets the glass under it, as through a beaker's base, and a funnel's whole stem is under its floor. A condition in the shader
ended it and was taken out again: a full redraw of the paper's bench went from 53.09 to 53.50 ms (ten turns, main's upper quartile 53.29). Stage 1956 mends it on
the scene's side, once a vessel.

**Warned where the player reads it:** the two warnings (no paper; a second paper) stood in the notices' list alone, which is shut in play. They go by the screen's
notice line too, as Stage 1713's do (`tell_person`).

**Main's tests changed:** the free lab has a paper among its supplies (`test_lab.cpp`'s `made_as`, `test_supplies.cpp`'s list); a paper set down is silent, every other
vessel is still heard (`test_sound.cpp`).

**Learned:** a drain made within a step that has moved something is refused its rate, and one without a rate lets all through: a seep begins at the next step.

**Left out:** the puzzles' own benches (an empty funnel and papers beside it: Puzzle's and Year1's, one by one; note 15's first).

**Tests:** `test_filter_paper.cpp`; gestures `take_paper`, `take_paper_button`, `set_paper`.

passes on base: sound: no placing is louder than 16 sone at its loudest (ISO 532-1), nor reaches the limiter at the volume the game starts with: every vessel of the palette, empty and full of water, on the bench, in a beaker, on a burner's stand (Stage 1810): main's own case; this stage only holds a paper silent in it, and main's palette has no paper
