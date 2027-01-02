# TDD 1954: the open cards' rows are named where a press takes them (GAME_SPEC §13.1; Stages 1773, 1812, 1880)

**Seen.** Since Stage 1880 the parts card of a vessel with a short list (7 rows, 13 before) opens below its title, over its own vessel
(on the layers bench, its first row at 861,788 over the beaker; before, above the title at 861,430 over empty bench). The gesture
`parts_card` (`lab_tests.gestures_2.1`) then failed on main: "its hand never did click parts-card; it did click item".
Watch found it on main 8e7a6f724; the remote `chem_tool gestures parts_card --say` shows each step.

**Why.** The hand of the gesture CLI (`HandPlayer::under`) names what a press goes down on by `Ui::name_at`. `name_at` asks
`names_now()`, which has neither the parts card's rows nor the second card's (they are in the screen's names of `ui_a11y.cpp` only), so
over the vessel it answered the vessel. The game's own press is not that path: `Ui::pointer` takes `slot_card_press` and
`parts_card_press` before any vessel (ui.cpp, Stage 1773).

**What a player meets.** Before the mend and after it: a click on a row of the open card opens that compound's page and does not take
the vessel under the card (the test below presses it, at a person's pace: a step a frame from the title to the row, six frames down, six
up). Only the gesture hand, and what is built on `name_at` (a tutorial's gesture, the recorder), named the vessel there.

**Now.** `name_through` (ui_names.cpp) names, before the bench's names, a point on the open parts card or the open second card:
`parts-card:<n>` / `slot-card:<n>` its row, `parts-card:card` / `slot-card:card` the rest of it; not where a panel covers the point,
and not for a drag's own end. The second card had the same gap and gets the same.

**Tests** (`native/tests/game/test_parts_card_1880.cpp`): "the card open over its own vessel names its rows where a press takes them,
not the vessel (Stage 1954)": on the layers bench the hand goes from the beaker's title to the first row, its name is
`parts-card:0`, the card stays open, a press on the row opens its page and the beaker has not moved. `lab_tests.gestures_1.1` to `4.1`
(the gestures' four shares) pass.

**Fail-first.** Run on main e39c5e859 (run/stage-1954-fail-first/f25a289d0): the new case fails at its one check of the name (`name_at` at the row is not `parts-card:0`); its checks of the press itself (the row's page opens, the beaker stays) pass there. That is what a player meets on main: the click on the card is the card's; the name alone was wrong.
